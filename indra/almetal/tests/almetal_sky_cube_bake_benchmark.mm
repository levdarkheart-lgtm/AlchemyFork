/**
 * @file almetal_sky_cube_bake_benchmark.mm
 * @brief Opt-in complete production sky-cube bake cost and output receipt.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#include "almetal_sky_modernization_fixture.h"
#include <CommonCrypto/CommonDigest.h>
#include <chrono>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>

namespace
{
using Clock = std::chrono::steady_clock;
using Pixel = std::array<std::uint8_t, 4>;
using CubePixels = std::array<std::vector<Pixel>, 42>;
constexpr unsigned warmup_count = 4;
constexpr unsigned sample_count = 24;

bool enabled(const char* name)
{
    const char* value = std::getenv(name);
    return value && *value && std::strcmp(value, "0") != 0;
}

double milliseconds(Clock::time_point first, Clock::time_point last)
{
    return std::chrono::duration<double, std::milli>(last - first).count();
}

std::string sha256(const void* data, std::size_t size)
{
    REQUIRE(size <= std::numeric_limits<CC_LONG>::max());
    std::array<unsigned char, CC_SHA256_DIGEST_LENGTH> digest{};
    REQUIRE(CC_SHA256(data, static_cast<CC_LONG>(size), digest.data()));
    std::ostringstream result;
    result << std::hex << std::setfill('0');
    for (const auto byte : digest) result << std::setw(2) << unsigned(byte);
    return result.str();
}

CubePixels readCube(sky_test::Fixture& fixture, const ALMetalTexture& cube)
{
    REQUIRE(cube.descriptor().type == ALMetalTextureType::texture_cube);
    REQUIRE(cube.descriptor().format == ALMetalPixelFormat::rgba8_unorm);
    REQUIRE(cube.width() == 64);
    REQUIRE(cube.height() == 64);
    REQUIRE(cube.descriptor().mipmap_level_count == 7);
    CubePixels result;
    for (unsigned face = 0; face < 6; ++face)
        for (unsigned mip = 0; mip < 7; ++mip)
            result[face * 7 + mip] = fixture.read<Pixel>(cube, mip, face);
    return result;
}

void writeCube(const std::filesystem::path& directory, const char* phase,
               const CubePixels& pixels, std::ostream& manifest)
{
    for (unsigned face = 0; face < 6; ++face)
        for (unsigned mip = 0; mip < 7; ++mip)
        {
            const auto& image = pixels[face * 7 + mip];
            const auto bytes = image.size() * sizeof(Pixel);
            const auto name = std::string(phase) + "-face-" + std::to_string(face) +
                "-mip-" + std::to_string(mip) + ".rgba8";
            std::ofstream output(directory / name, std::ios::binary);
            REQUIRE(output.good());
            output.write(reinterpret_cast<const char*>(image.data()), static_cast<std::streamsize>(bytes));
            output.close();
            REQUIRE(output.good());
            manifest << phase << ',' << face << ',' << mip << ',' << (64u >> mip) << ','
                     << bytes << ',' << sha256(image.data(), bytes) << ',' << name << '\n';
        }
}

struct Sample
{
    double encode_submit_wall_ms = 0;
    double counter_snapshot_gap_wall_ms = 0;
    double completion_barrier_wall_ms = 0;
    double call_through_completion_wall_ms = 0;
    std::uint64_t committed_commands_before_wait = 0;
    std::uint64_t backing_creations_before_wait = 0;
};
}

TEST_CASE("Native complete sky-cube bake records encoding and completion costs",
          "[.][almetal][modern-sky-cube-bake-cost]")
{
    @autoreleasepool
    {
        if (!enabled("ALCHEMY_METAL_SKY_BAKE_COST"))
            SKIP("Set ALCHEMY_METAL_SKY_BAKE_COST=1 for the isolated cost fixture");
#ifndef NDEBUG
        SKIP("Sky-cube bake timing requires an optimized build");
#endif
        REQUIRE_FALSE(enabled("MTL_DEBUG_LAYER"));
        REQUIRE_FALSE(enabled("MTL_SHADER_VALIDATION"));
        REQUIRE_FALSE(enabled("MTL_CAPTURE_ENABLED"));
        REQUIRE_FALSE(enabled("MTL_HUD_ENABLED"));
        REQUIRE_FALSE(ALMetalDevice::commandTimingEnabled());

        const char* destination = std::getenv("ALCHEMY_METAL_SKY_BAKE_COST_OUTPUT");
        REQUIRE(destination);
        const std::filesystem::path root(destination);
        REQUIRE(root.is_absolute());
        std::filesystem::create_directories(root);
        REQUIRE(std::filesystem::is_empty(root));

        CubePixels default_output;
        for (const auto mode : {ALMetalResourcePlanMode::disabled, ALMetalResourcePlanMode::enabled})
        {
            const char* mode_name = mode == ALMetalResourcePlanMode::disabled ? "disabled" : "enabled";
            const auto directory = root / mode_name;
            REQUIRE(std::filesystem::create_directory(directory));
            // Disabled is the normal viewer fallback. Enabled is a separate backing-census
            // cell whose accounting/ownership overhead must not be called normal viewer cost.
            sky_test::Fixture fixture(mode);
            const auto scene = fixture.scene();
            std::array<Sample, sample_count> samples{};
            std::unique_ptr<ALMetalTexture> first_cube, last_cube;

            for (unsigned warm = 0; warm < warmup_count; ++warm)
            {
                @autoreleasepool
                {
                    auto cube = fixture.renderer->bakeModernSkyCube(scene, &fixture.error);
                    INFO(fixture.error); REQUIRE(cube);
                    REQUIRE(fixture.device->waitUntilIdle(&fixture.error));
                }
            }

            for (unsigned index = 0; index < sample_count; ++index)
            {
                @autoreleasepool
                {
                    auto& sample = samples[index];
                    const auto commands_before = ALMetalDevice::committedCommandBufferCount();
                    const auto resources_before = fixture.device->uniqueResourceStats();
                    const auto start = Clock::now();
                    auto cube = fixture.renderer->bakeModernSkyCube(scene, &fixture.error);
                    const auto encoded = Clock::now();
                    // Snapshot before the idle-barrier command or any readback commands.
                    const auto commands_after = ALMetalDevice::committedCommandBufferCount();
                    const auto resources_after = fixture.device->uniqueResourceStats();
                    INFO(fixture.error); REQUIRE(cube);
                    const auto wait_start = Clock::now();
                    const bool completed = fixture.device->waitUntilIdle(&fixture.error);
                    const auto finish = Clock::now();
                    INFO(fixture.error); REQUIRE(completed);
                    sample.encode_submit_wall_ms = milliseconds(start, encoded);
                    sample.counter_snapshot_gap_wall_ms = milliseconds(encoded, wait_start);
                    sample.completion_barrier_wall_ms = milliseconds(wait_start, finish);
                    sample.call_through_completion_wall_ms = milliseconds(start, finish);
                    sample.committed_commands_before_wait = commands_after - commands_before;
                    sample.backing_creations_before_wait =
                        resources_after.backing_creations - resources_before.backing_creations;
                    if (index == 0) first_cube = std::move(cube);
                    if (index + 1 == sample_count) last_cube = std::move(cube);
                }
            }

            // Readbacks, hashes, filesystem I/O and output destruction are outside all samples.
            // Existing [modern-sky-cube-bake] and [modern-sky-cube] cases are the independent
            // ray/face/mip and neutral-bootstrap oracles; this check detects repeat drift.
            const auto first = readCube(fixture, *first_cube);
            const auto last = readCube(fixture, *last_cube);
            std::ofstream manifest(directory / "cube-manifest.csv");
            REQUIRE(manifest.good());
            manifest << "phase,face,mip,side,bytes,sha256,file\n";
            writeCube(directory, "first", first, manifest);
            writeCube(directory, "last", last, manifest);
            manifest.close(); REQUIRE(manifest.good());

            std::ofstream csv(directory / "measurements.csv");
            REQUIRE(csv.good());
            csv << std::setprecision(12)
                << "sample,encode_submit_wall_ms,counter_snapshot_gap_wall_ms,completion_barrier_wall_ms,"
                   "call_through_completion_wall_ms,committed_commands_before_wait,backing_creations_before_wait\n";
            for (unsigned index = 0; index < sample_count; ++index)
            {
                const auto& sample = samples[index];
                csv << index << ',' << sample.encode_submit_wall_ms << ','
                    << sample.counter_snapshot_gap_wall_ms << ',' << sample.completion_barrier_wall_ms << ','
                    << sample.call_through_completion_wall_ms << ',' << sample.committed_commands_before_wait
                    << ',' << sample.backing_creations_before_wait << '\n';
            }
            csv.close(); REQUIRE(csv.good());

            std::ofstream metadata(directory / "scope.txt");
            REQUIRE(metadata.good());
            metadata << "supplied_source_label="
                     << (std::getenv("ALCHEMY_BENCHMARK_SOURCE") ? std::getenv("ALCHEMY_BENCHMARK_SOURCE") : "unspecified")
                     << "\nresource_planning=" << mode_name << "\nwarmups=" << warmup_count << "\nsamples=" << sample_count
                     << "\ninputs=unchanged_synthetic_production_ray_dome\n"
                        "encode_submit_wall_ms=actual_bake_call_including_allocation_validation_encoding_commit\n"
                        "completion_barrier_wall_ms=idle_barrier_creation_commit_and_queue_completion_wait\n"
                        "call_through_completion_wall_ms=encode_submit_plus_counter_snapshot_gap_plus_completion_barrier\n"
                        "counters=process_wide_wrapper_commits_and_device_registry_backing_creations_before_wait_or_readback\n"
                        "excludes=renderer_PSO_setup_readback_hash_file_IO_result_destruction_autorelease_pool_drain\n"
                        "GPU_ms=not_measured\nviewer_FPS_or_bake_frequency=not_measured\n";
            metadata << "backing_creations_available=" << (mode == ALMetalResourcePlanMode::enabled ? "true" : "false")
                     << "\nnormal_default_cost=" << (mode == ALMetalResourcePlanMode::disabled ? "true" : "false") << '\n';
            metadata.close(); REQUIRE(metadata.good());
            std::cout << "MODERN_SKY_CUBE_BAKE_COST samples=" << sample_count
                      << " resource_planning=" << mode_name << " GPU_ms=not_measured output=" << directory << '\n';
            // Preserve full failed outputs and cost rows before evaluating exact parity.
            for (unsigned subresource = 0; subresource < first.size(); ++subresource)
            {
                CAPTURE(subresource);
                REQUIRE(bool(first[subresource] == last[subresource]));
            }
            if (mode == ALMetalResourcePlanMode::disabled) default_output = first;
            else REQUIRE(bool(first == default_output));
        }
    }
}
