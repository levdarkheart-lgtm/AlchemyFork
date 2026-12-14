/**
 * @file almetal_temporal_sharpening_test.mm
 * @brief Physical MetalFX output sharpening, reference and history contracts.
 * SPDX-License-Identifier: LGPL-2.1-only
 */
#include "../almetalworld.h"
#include "../../alrender/alrenderresourceinputs.h"
#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <memory>
#include <limits>
#include <vector>

namespace
{
using Pixel = std::array<float, 4>;
using Pixels = std::vector<Pixel>;
constexpr unsigned IW = 96, IH = 72, OW = 128, OH = 96;
constexpr float Headroom = 4.f;

struct Settlement { unsigned committed = 0, abandoned = 0; bool history = false; };
struct Stream
{
    std::unique_ptr<ALMetalTemporalScaler> scaler;
    std::unique_ptr<ALMetalRenderTarget> raw, resolved;
};
struct Output
{
    std::unique_ptr<ALMetalRenderTarget> display, control_display;
    std::unique_ptr<ALMetalRenderTarget> reference, final, reference_final, control_final;
    std::array<std::shared_ptr<Settlement>, 2> settlements;
    const ALMetalRenderTarget& selected() const { return *display; }
};
struct RestoreRenderInfo
{
    bool enabled = ALMetalDevice::renderInfo().enabled;
    RestoreRenderInfo() { ALMetalDevice::beginRenderInfoFrame(true); }
    ~RestoreRenderInfo() { ALMetalDevice::beginRenderInfoFrame(enabled); }
};

struct Fixture
{
    RestoreRenderInfo render_info;
    std::string error;
    std::unique_ptr<ALMetalDevice> device;
    std::unique_ptr<ALMetalWorldGBufferRenderer> world;
    std::shared_ptr<ALMetalWorldFrameData> frame_data;
    std::unique_ptr<ALMetalRenderTarget> source, motion;
    ALMetalTemporalScalerDescriptor descriptor;
    const bool reverse_z;
    std::array<Stream, 2> streams; // Sharpened display stream and always-bypassed control.

    explicit Fixture(unsigned width = IW, unsigned height = IH, bool reversed = true)
        : descriptor{width, height, OW, OH}, reverse_z(reversed)
    {
        device = ALMetalDevice::create(&error, ALMetalResourcePlanMode::enabled);
        INFO(error); REQUIRE(device);
        const auto support = ALMetalTemporalScaler::support(*device);
        REQUIRE(support.supported); REQUIRE(support.reactive_mask);
        world = ALMetalWorldGBufferRenderer::create(*device, 1, &error);
        INFO(error); REQUIRE(world);
        frame_data = ALMetalWorldFrameData::create(*device, &error); REQUIRE(frame_data);
        frame_data->beginFrame(1); world->setFrameData(frame_data);
        source = target(width, height, ALMetalPixelFormat::rgba16_float);
        motion = world->prepareTemporalMotionTarget(width, height, &error);
        INFO(error); REQUIRE(motion);
        for (auto& stream : streams)
        {
            stream.scaler = ALMetalTemporalScaler::create(*device, &error);
            INFO(error); REQUIRE(stream.scaler);
            ALMetalTemporalScalerRequirements requirements;
            REQUIRE(stream.scaler->prepare(descriptor, requirements, &error)); INFO(error);
            stream.raw = world->prepareTemporalTarget(OW, OH,
                alMetalHasUsage(requirements.output_usage, ALMetalTextureUsage::shader_write), &error);
            stream.resolved = world->prepareTemporalTarget(OW, OH, false, &error);
            INFO(error); REQUIRE(stream.raw); REQUIRE(stream.resolved);
        }
        auto command = device->makeCommandBuffer("Temporal sharpening authored HDR inputs", &error);
        REQUIRE(command);
        std::vector<std::array<__fp16, 4>> pixels(width * height);
        std::vector<std::array<__fp16, 2>> vectors(width * height, {0, 0});
        std::vector<float> depths(width * height);
        std::vector<std::uint8_t> reactive(width * height, 0);
        for (unsigned y = 0; y < height; ++y) for (unsigned x = 0; x < width; ++x)
        {
            const float detail = .55f + .3f * std::sin(x * 1.07f) * std::cos(y * .83f);
            const float bright = x > width * 2 / 3 && y > height / 2 ? 3.f : 0.f;
            const Pixel value{detail + bright, detail * .7f + bright * .6f,
                .15f + detail * .45f + bright * .25f, .125f + .75f * float(y % 8) / 7.f};
            for (unsigned c = 0; c < 4; ++c) pixels[y * width + x][c] = value[c];
            const float depth = .25f + .5f * float(x) / float(width - 1);
            depths[y * width + x] = reverse_z ? depth : 1.f - depth;
        }
        REQUIRE(const_cast<ALMetalTexture*>(source->colorTexture(0))->upload(
            *command, 0, 0, {}, pixels.data(), width * 8, &error));
        REQUIRE(const_cast<ALMetalTexture*>(motion->colorTexture(0))->upload(
            *command, 0, 0, {}, vectors.data(), width * 4, &error));
        REQUIRE(const_cast<ALMetalTexture*>(motion->colorTexture(1))->upload(
            *command, 0, 0, {}, reactive.data(), width, &error));
        REQUIRE(const_cast<ALMetalTexture*>(motion->colorTexture(2))->upload(
            *command, 0, 0, {}, depths.data(), width * 4, &error));
        REQUIRE(command->commitAndWait(&error)); INFO(error);
    }
    ~Fixture()
    {
        // Callbacks must settle before their reconstructors are destroyed.
        if (world) world->cancelCommandBatch();
        if (device) device->waitUntilIdle();
    }
    std::unique_ptr<ALMetalRenderTarget> target(unsigned width, unsigned height,
        ALMetalPixelFormat format)
    {
        ALMetalRenderTargetDescriptor config;
        config.width = width; config.height = height; config.colors[0].format = format;
        auto result = ALMetalRenderTarget::create(*device, config, &error);
        INFO(error); REQUIRE(result); return result;
    }
    std::vector<std::uint8_t> bytes(const ALMetalTexture& texture)
    {
        const auto stride = texture.width() * texture.bytesPerBlock();
        std::vector<std::uint8_t> result(stride * texture.height());
        REQUIRE(texture.readback(*device, 0, 0, {}, result.data(), stride, &error));
        INFO(error); return result;
    }
    Pixels read(const ALMetalRenderTarget& target)
    {
        const auto& texture = *target.colorTexture(0);
        const auto raw = bytes(texture);
        Pixels result(texture.width() * texture.height());
        for (unsigned p = 0; p < result.size(); ++p)
        {
            if (texture.descriptor().format == ALMetalPixelFormat::rgba16_float)
            {
                std::array<__fp16, 4> half;
                std::memcpy(half.data(), raw.data() + p * 8, 8);
                for (unsigned c = 0; c < 4; ++c) result[p][c] = half[c];
            }
            else if (texture.descriptor().format == ALMetalPixelFormat::rgb10a2_unorm)
            {
                std::uint32_t packed;
                std::memcpy(&packed, raw.data() + p * 4, 4);
                result[p] = {float(packed & 1023u) / 1023.f,
                    float((packed >> 10) & 1023u) / 1023.f,
                    float((packed >> 20) & 1023u) / 1023.f, float(packed >> 30) / 3.f};
            }
            else
            {
                REQUIRE(texture.descriptor().format == ALMetalPixelFormat::bgra8_unorm);
                result[p] = {raw[p * 4 + 2] / 255.f, raw[p * 4 + 1] / 255.f,
                    raw[p * 4] / 255.f, raw[p * 4 + 3] / 255.f};
            }
        }
        return result;
    }
    ALMetalWorldTemporalPostTargets post(bool edr, bool reference)
    {
        ALMetalWorldTemporalPostConfig config;
        config.width = config.presentation_width = OW;
        config.height = config.presentation_height = OH;
        config.edr_output = edr;
        config.reference_capture = reference;
        auto result = world->prepareTemporalPostTargets(config, &error);
        INFO(error); REQUIRE(result); return std::move(*result);
    }
    Output encode(unsigned frame_id, float strength, bool edr)
    {
        frame_data->beginFrame(frame_id);
        REQUIRE(world->beginMainFrameBatch(frame_id, "Temporal display sharpening transaction", &error));
        auto output_targets = post(edr, true);
        auto control_targets = post(edr, false);
        auto reference_targets = post(edr, false);
        auto exposure = world->prepareTemporalExposure(.5f, nullptr, &error);
        INFO(error); REQUIRE(exposure);
        Output result;
        for (unsigned index = 0; index < streams.size(); ++index)
        {
            auto& stream = streams[index];
            ALMetalTemporalScalerFrame frame;
            frame.depth_reversed = reverse_z;
            frame.jitter_x = frame_id % 2 ? -.25f : .25f;
            frame.jitter_y = frame_id % 2 ? .125f : -.125f;
            ALMetalTemporalScaler::Ticket ticket = 0;
            REQUIRE(world->encodeTemporalUpscale(*stream.scaler, descriptor,
                *source->colorTexture(0), *motion, *stream.raw, frame, ticket, &error,
                exposure->colorTexture(0))); INFO(error); REQUIRE(ticket);
            auto settled = result.settlements[index] = std::make_shared<Settlement>();
            auto* scaler = stream.scaler.get();
            REQUIRE(world->observeCommandBatchSettlement([scaler, ticket, settled](bool committed)
            {
                if (committed) { ++settled->committed; settled->history = scaler->submitted(ticket); }
                else { ++settled->abandoned; scaler->abandon(ticket); }
            }, &error));
        }
        // Observe both tickets before a potentially rejected resolve. A failed
        // current world must abandon both histories without native submission.
        for (unsigned index = 0; index < streams.size(); ++index)
        {
            auto& stream = streams[index];
            const std::array<float, 2> jitter{frame_id % 2 ? -.25f : .25f, frame_id % 2 ? .125f : -.125f};
            const auto before_pool = world->renderTargetPoolStats();
            const auto before_draws = ALMetalDevice::renderInfo().draw_calls;
            const bool valid_strength = std::isfinite(strength) && strength >= 0.f && strength <= 1.f;
            const bool resolved = world->resolveTemporalColor(*source, *stream.raw, *stream.resolved,
                &error, jitter.data(), index == 0 ? strength : 0.f);
            const auto after_pool = world->renderTargetPoolStats();
            const auto after_info = ALMetalDevice::renderInfo();
            CHECK(after_pool.acquisitions - before_pool.acquisitions == 0);
            CHECK(after_pool.reuses - before_pool.reuses == 0);
            CHECK(after_info.draw_calls_known);
            CHECK(after_info.draw_calls - before_draws == (valid_strength ? 1 : 0));
            if (!valid_strength)
            {
                CHECK_FALSE(resolved);
                CHECK(error == "Temporal output sharpening strength must be finite and in [0,1]");
                return result;
            }
            INFO(error); REQUIRE(resolved);
        }
        const auto display = [&](unsigned index, std::unique_ptr<ALMetalRenderTarget> prepared)
        {
            ALMetalWorldDisplayPostScene scene;
            scene.source = streams[index].resolved.get(); scene.hdr = true;
            scene.static_exposure = .5f; scene.edr_output = edr; scene.edr_headroom = Headroom;
            auto target = world->renderDisplayPost(scene, &error, std::move(prepared));
            INFO(error); REQUIRE(target); return target;
        };
        result.display = display(0, std::move(output_targets.display));
        result.control_display = display(1, std::move(control_targets.display));
        result.reference = world->capturePresentationReference(result.selected(), &error,
            std::move(output_targets.reference)); INFO(error); REQUIRE(result.reference);
        const auto present = [&](const ALMetalRenderTarget& source,
            std::unique_ptr<ALMetalRenderTarget> prepared, bool reference)
        {
            ALMetalWorldPresentationScene scene;
            scene.source = &source; scene.edr_output = edr; scene.edr_headroom = Headroom;
            scene.output_width = OW; scene.output_height = OH;
            if (reference)
            {
                scene.reference_texture = result.reference->colorTexture(0);
                scene.reference_mode = 1; scene.reference_position = .5f;
            }
            auto target = world->renderPresentationPost(scene, &error, std::move(prepared));
            INFO(error); REQUIRE(target); return target;
        };
        result.final = present(result.selected(), std::move(output_targets.presentation), false);
        result.reference_final = present(result.selected(), std::move(reference_targets.presentation), true);
        result.control_final = present(*result.control_display, std::move(control_targets.presentation), false);
        return result;
    }
    void commit(const Output& output)
    {
        const auto commits = ALMetalDevice::committedCommandBufferCount();
        REQUIRE(world->commitCommandBatch(&error)); INFO(error);
        CHECK(ALMetalDevice::committedCommandBufferCount() == commits + 1);
        // The idle wait submits its own barrier; it is not a frame submission.
        REQUIRE(device->waitUntilIdle(&error)); INFO(error);
        for (const auto& settled : output.settlements)
        { CHECK(settled->committed == 1); CHECK(settled->abandoned == 0); CHECK(settled->history); }
    }
    void checkUnfilteredHistory(float strength)
    {
        const auto raw = read(*streams[0].raw), control = read(*streams[1].raw);
        unsigned different_rgb = 0;
        // MetalFX alpha is unspecified; resolve restores the authored world alpha.
        for (unsigned p = 0; p < raw.size(); ++p) for (unsigned c = 0; c < 3; ++c)
        { REQUIRE(std::isfinite(raw[p][c])); different_rgb += raw[p][c] != control[p][c]; }
        CHECK(different_rgb == 0);
        const auto filtered = bytes(*streams[0].resolved->colorTexture(0));
        const auto bypassed = bytes(*streams[1].resolved->colorTexture(0));
        unsigned alpha_mismatches = 0;
        for (unsigned p = 0; p < OW * OH; ++p)
            alpha_mismatches += std::memcmp(filtered.data() + p * 8 + 6, bypassed.data() + p * 8 + 6, 2) != 0;
        CHECK(alpha_mismatches == 0);
        if (strength == 0.f) CHECK(filtered == bypassed);
    }
    void checkReferenceOutput(const Output& output, bool edr)
    {
        const auto direct_bytes = bytes(*output.final->colorTexture(0));
        const auto reference_bytes = bytes(*output.reference_final->colorTexture(0));
        const auto stride = output.final->colorTexture(0)->bytesPerBlock();
        REQUIRE(direct_bytes.size() == reference_bytes.size());
        const auto input = read(output.selected()), reference = read(*output.reference_final);
        unsigned outside_mismatches = 0, seam_mismatches = 0, alpha_mismatches = 0;
        for (unsigned y = 0; y < OH; ++y) for (unsigned x = 0; x < OW; ++x)
        {
            const auto p = y * OW + x;
            const auto alpha_bytes = edr ? 2u : 1u;
            alpha_mismatches += std::memcmp(direct_bytes.data() + (p + 1) * stride - alpha_bytes,
                reference_bytes.data() + (p + 1) * stride - alpha_bytes, alpha_bytes) != 0;
            if (x != OW / 2 - 1 && x != OW / 2)
                outside_mismatches += std::memcmp(direct_bytes.data() + p * stride,
                    reference_bytes.data() + p * stride, stride) != 0;
            else for (unsigned c = 0; c < 3; ++c)
            {
                // Mode1 intentionally draws a one-pixel smoothstep wipe. At
                // this even extent its two center columns each mix 37.5% white
                // in the authored encoded display space before the final store.
                float encoded = input[p][c];
                if (edr) encoded = encoded <= .0031308f ? encoded * 12.92f
                    : 1.055f * std::pow(encoded, 1.f / 2.4f) - .055f;
                float expected = encoded * .625f + .375f;
                if (edr) expected = expected <= .04045f ? expected / 12.92f
                    : std::pow((expected + .055f) / 1.055f, 2.4f);
                int exponent = 0;
                std::frexp(std::max(std::abs(expected), 0x1p-14f), &exponent);
                const float store_tolerance = edr ? std::ldexp(1.f, exponent - 11) + 2.e-5f : 1.f / 255.f;
                seam_mismatches += std::abs(reference[p][c] - expected) > store_tolerance;
            }
        }
        CHECK(outside_mismatches == 0); CHECK(seam_mismatches == 0); CHECK(alpha_mismatches == 0);
    }
};

// EDR step metrics use a declared fixed-headroom visualization: linear RGB / 4,
// then sRGB transfer, then 255 steps. These are reproducible comparison units,
// not measured monitor luminance, JNDs or a particular display's EOTF.
float displaySteps(float value, bool edr)
{
    if (edr)
    {
        value = std::clamp(value / Headroom, 0.f, 1.f);
        value = value <= .0031308f ? value * 12.92f : 1.055f * std::pow(value, 1.f / 2.4f) - .055f;
    }
    return value * 255.f;
}
struct Difference
{
    double mean = 0., raw_mean = 0.;
    float p999 = 0.f, maximum = 0.f, raw_p999 = 0.f, raw_maximum = 0.f;
    unsigned changed = 0;
};
Difference reportDifference(const Pixels& before, const Pixels& after, bool edr, unsigned frame,
    float strength, const ALMetalTemporalScalerDescriptor& descriptor, bool reverse_z,
    const char* stage, bool scene_hdr = false)
{
    REQUIRE(before.size() == after.size());
    std::vector<float> errors, raw_errors, heat(before.size(), 0.f);
    Difference result;
    unsigned alpha_mismatches = 0;
    float peak = 0.f;
    for (unsigned p = 0; p < before.size(); ++p)
    {
        bool changed = false;
        alpha_mismatches += before[p][3] != after[p][3];
        for (unsigned c = 0; c < 4; ++c)
        { REQUIRE(std::isfinite(before[p][c])); REQUIRE(std::isfinite(after[p][c])); }
        for (unsigned c = 0; c < 3; ++c)
        {
            REQUIRE(after[p][c] >= 0.f); REQUIRE(after[p][c] <= (scene_hdr ? 65504.f : edr ? Headroom : 1.f));
            peak = std::max(peak, after[p][c]);
            changed |= before[p][c] != after[p][c];
            const float raw_error = std::abs(before[p][c] - after[p][c]);
            raw_errors.push_back(raw_error); result.raw_mean += raw_error;
            const float error = scene_hdr ? raw_error
                : std::abs(displaySteps(before[p][c], edr) - displaySteps(after[p][c], edr));
            errors.push_back(error); result.mean += error; heat[p] = std::max(heat[p], error);
        }
        result.changed += changed;
    }
    CHECK(alpha_mismatches == 0);
    if (edr && !scene_hdr) CHECK(peak > 1.f);
    std::sort(errors.begin(), errors.end());
    std::sort(raw_errors.begin(), raw_errors.end());
    result.mean /= errors.size(); result.maximum = errors.back();
    result.raw_mean /= raw_errors.size(); result.raw_maximum = raw_errors.back();
    const auto p999 = std::size_t(std::ceil(errors.size() * .999)) - 1;
    result.p999 = errors[p999]; result.raw_p999 = raw_errors[p999];
    std::cout << "Temporal fused CAS stage=" << stage << " input=" << descriptor.input_width << 'x' << descriptor.input_height
        << " output=" << descriptor.output_width << 'x' << descriptor.output_height << " reverse_z=" << reverse_z
        << ' ' << (scene_hdr ? "HDR(raw=linear_scene_radiance,comparison=linear_scene_radiance)"
            : edr ? "EDR(raw=linear_SDR_white,comparison=headroom4_relative_sRGB_255)"
            : "SDR(raw=encoded_0_to_1,comparison=encoded_255)")
        << " frame=" << frame << " strength=" << strength << " mean_comparison=" << result.mean
        << " p99.9_comparison=" << result.p999 << " max_comparison=" << result.maximum
        << " mean_raw=" << result.raw_mean << " p99.9_raw=" << result.raw_p999 << " max_raw=" << result.raw_maximum
        << " changed_pixels=" << result.changed << '/' << before.size()
        << " alpha_mismatches=" << alpha_mismatches << '\n';
    if (const char* path = std::getenv("ALCHEMY_TEMPORAL_SHARPENING_OUTPUT"); path && *path)
    {
        const auto directory = std::filesystem::path(path);
        std::filesystem::create_directories(directory);
        const auto name = std::string(stage) + (edr ? "-edr" : "-sdr")
            + "-input-" + std::to_string(descriptor.input_width)
            + 'x' + std::to_string(descriptor.input_height) + (reverse_z ? "-reverse-z" : "-forward-z")
            + "-frame-" + std::to_string(frame);
        std::ofstream metrics(directory / (name + ".csv")); REQUIRE(metrics.good());
        metrics << "stage,strength,input_width,input_height,reverse_z,raw_units,comparison_units,mean_raw,p99_9_raw,max_raw,mean_comparison,p99_9_comparison,max_comparison,changed_pixels,total_pixels,alpha_mismatches\n"
            << stage << ',' << strength << ',' << descriptor.input_width << ',' << descriptor.input_height << ',' << reverse_z
            << (scene_hdr ? ",linear_scene_radiance,linear_scene_radiance,"
                : edr ? ",linear_SDR_white,headroom4_relative_sRGB_255," : ",encoded_0_to_1,encoded_255,")
            << result.raw_mean << ',' << result.raw_p999 << ',' << result.raw_maximum
            << ',' << result.mean << ',' << result.p999 << ',' << result.maximum
            << ',' << result.changed << ',' << before.size() << ',' << alpha_mismatches << '\n';
        std::ofstream image(directory / (name + "-absolute-difference-x16.ppm"), std::ios::binary);
        REQUIRE(image.good()); image << "P6\n" << OW << ' ' << OH << "\n255\n";
        for (float error : heat)
        {
            const std::array<std::uint8_t, 3> color{std::uint8_t(std::lround(std::min(error * 16.f, 255.f))), 0, 0};
            image.write(reinterpret_cast<const char*>(color.data()), color.size());
        }
        REQUIRE(metrics.good()); REQUIRE(image.good());
    }
    return result;
}
}

TEST_CASE("Temporal 50 67 and 75% sharpening preserves exact alpha references and history in both depth directions",
          "[almetal][temporal-sharpening]")
{
    const bool edr = GENERATE(false, true);
    const bool reverse_z = GENERATE(false, true);
    using Mode = ALRenderResourceInputs::MainResolutionMode;
    const auto mode = GENERATE(Mode::Temporal50, Mode::Temporal67, Mode::Temporal75);
    ALRenderResourceInputs inputs;
    inputs.mWidth = OW; inputs.mHeight = OH; inputs.mMainResolutionMode = mode;
    const auto size = inputs.mainViewDimensions();
    CAPTURE(edr, reverse_z, static_cast<int>(mode), size.mSceneWidth, size.mSceneHeight);
    Fixture f(size.mSceneWidth, size.mSceneHeight, reverse_z);
    const auto source = f.bytes(*f.source->colorTexture(0));
    const std::array motion{f.bytes(*f.motion->colorTexture(0)), f.bytes(*f.motion->colorTexture(1)),
        f.bytes(*f.motion->colorTexture(2))};
    constexpr std::array strengths{0.f, .35f, 1.f, 0.f};
    for (unsigned frame = 1; frame <= strengths.size(); ++frame)
    {
        const float strength = strengths[frame - 1]; CAPTURE(frame, strength);
        const auto commits = ALMetalDevice::committedCommandBufferCount();
        auto output = f.encode(frame, strength, edr);
        CHECK(ALMetalDevice::committedCommandBufferCount() == commits);
        f.commit(output);
        CHECK(output.display->descriptor().colors[0].format == (edr
            ? ALMetalPixelFormat::rgba16_float : ALMetalPixelFormat::rgb10a2_unorm));
        CHECK(output.final->descriptor().colors[0].format == (edr
            ? ALMetalPixelFormat::rgba16_float : ALMetalPixelFormat::bgra8_unorm));
        f.checkUnfilteredHistory(strength);
        CHECK(f.bytes(*f.source->colorTexture(0)) == source);
        for (unsigned c = 0; c < motion.size(); ++c)
            CHECK(f.bytes(*f.motion->colorTexture(c)) == motion[c]);
        CHECK(f.bytes(*output.reference->colorTexture(0)) == f.bytes(*output.selected().colorTexture(0)));
        f.checkReferenceOutput(output, edr);
        const auto hdr = reportDifference(f.read(*f.streams[1].resolved), f.read(*f.streams[0].resolved),
            edr, frame, strength, f.descriptor, reverse_z, "resolved-hdr", true);
        const auto before = f.read(*output.control_display), after = f.read(*output.display);
        CHECK(std::any_of(after.begin(), after.end(), [](const Pixel& p) { return p[3] > 0.f && p[3] < 1.f; }));
        const auto display = reportDifference(before, after, edr, frame, strength, f.descriptor, reverse_z,
            edr ? "display-edr" : "display-sdr");
        const auto presentation = reportDifference(f.read(*output.control_final), f.read(*output.final),
            edr, frame, strength, f.descriptor, reverse_z, edr ? "presentation-edr" : "presentation-sdr");
        if (strength == 0.f)
        {
            CHECK(hdr.changed == 0); CHECK(display.changed == 0); CHECK(presentation.changed == 0);
            CHECK(f.bytes(*output.display->colorTexture(0)) == f.bytes(*output.control_display->colorTexture(0)));
            CHECK(f.bytes(*output.final->colorTexture(0)) == f.bytes(*output.control_final->colorTexture(0)));
        }
        else
        {
            CHECK(hdr.changed > 0); CHECK(display.changed > 0); CHECK(presentation.changed > 0);
        }
        for (const auto& stream : f.streams)
        {
            const auto stats = stream.scaler->stats();
            CHECK(stats.submitted_calls == frame); CHECK(stats.reset_calls == 1);
            CHECK(stats.creation_successes == 1); CHECK(stats.abandoned_calls == 0);
            CHECK(stats.gpu_failures == 0); CHECK(stats.history_valid);
        }
    }
}

TEST_CASE("Fused temporal sharpening retains one resolve draw and reuses the unchanged post target plan",
          "[almetal][temporal-sharpening][resource-plan]")
{
    const bool edr = GENERATE(false, true);
    Fixture f;
    std::uint64_t reference_acquisitions = 0, reference_draws = 0;
    constexpr std::array strengths{0.f, .5f, 1.f, 0.f};
    for (unsigned frame = 1; frame <= strengths.size(); ++frame)
    {
        CAPTURE(edr, frame);
        const auto before = f.world->renderTargetPoolStats();
        const auto draws = ALMetalDevice::renderInfo().draw_calls;
        { auto output = f.encode(frame, strengths[frame - 1], edr); f.commit(output); }
        const auto after = f.world->renderTargetPoolStats();
        const auto acquisitions = after.acquisitions - before.acquisitions;
        const auto frame_draws = ALMetalDevice::renderInfo().draw_calls - draws;
        if (frame == 1) { reference_acquisitions = acquisitions; reference_draws = frame_draws; }
        CHECK(acquisitions == reference_acquisitions); CHECK(frame_draws == reference_draws);
        if (frame > 1) CHECK(acquisitions == after.reuses - before.reuses);
    }
}

TEST_CASE("Invalid fused temporal strengths abandon history without changing retained output",
          "[almetal][temporal-sharpening][transaction]")
{
    const bool edr = GENERATE(false, true);
    const float strength = GENERATE(-.01f, 1.01f, std::numeric_limits<float>::quiet_NaN());
    CAPTURE(edr, strength);
    Fixture f;
    auto accepted = f.encode(1, .35f, edr); f.commit(accepted);
    const auto retained = f.bytes(*accepted.final->colorTexture(0));
    const auto source = f.bytes(*f.source->colorTexture(0));
    const auto depth = f.bytes(*f.motion->colorTexture(2));
    const auto commits = ALMetalDevice::committedCommandBufferCount();
    auto rejected = f.encode(2, strength, edr);
    auto completion = f.world->commandBatchCompletion(); REQUIRE(completion);
    CHECK_FALSE(f.world->commitCommandBatch(&f.error));
    CHECK(ALMetalDevice::committedCommandBufferCount() == commits);
    CHECK_FALSE(f.world->commandBatchActive()); CHECK(completion->isComplete());
    for (unsigned index = 0; index < f.streams.size(); ++index)
    {
        CHECK(rejected.settlements[index]->committed == 0);
        CHECK(rejected.settlements[index]->abandoned == 1);
        const auto stats = f.streams[index].scaler->stats();
        CHECK(stats.encoded_calls == 2); CHECK(stats.submitted_calls == 1);
        CHECK(stats.abandoned_calls == 1); CHECK_FALSE(stats.history_valid);
    }
    CHECK(f.bytes(*accepted.final->colorTexture(0)) == retained);
    CHECK(f.bytes(*f.source->colorTexture(0)) == source);
    CHECK(f.bytes(*f.motion->colorTexture(2)) == depth);
    auto recovered = f.encode(3, .5f, edr); f.commit(recovered);
    f.checkUnfilteredHistory(.5f);
    for (const auto& stream : f.streams)
    {
        CHECK(stream.scaler->stats().reset_calls == 2); // Rejection, not strength, invalidates history.
        CHECK(stream.scaler->stats().submitted_calls == 2); CHECK(stream.scaler->stats().gpu_failures == 0);
    }
    CHECK(f.bytes(*accepted.final->colorTexture(0)) == retained);
}

TEST_CASE("Fused temporal HDR sharpening bounds signed nonfinite and extreme samples",
          "[almetal][temporal-sharpening][hdr]")
{
    const unsigned pattern = GENERATE(0u, 1u, 2u, 3u);
    const float strength = GENERATE(.01f, .35f, 1.f);
    CAPTURE(pattern, strength);
    Fixture f;
    constexpr unsigned size = 5, count = size * size;
    constexpr float scale = 1024.f, ceiling = 65504.f;
    auto raw = f.target(size, size, ALMetalPixelFormat::rgba16_float);
    auto original = f.target(size, size, ALMetalPixelFormat::rgba16_float);
    auto scaled = f.target(size, size, ALMetalPixelFormat::rgba16_float);
    auto bypassed = f.target(size, size, ALMetalPixelFormat::rgba16_float);
    auto filtered = f.target(size, size, ALMetalPixelFormat::rgba16_float);
    std::array<std::array<__fp16, 4>, count> input{}, glow{}, normalized{};
    for (unsigned p = 0; p < count; ++p)
    {
        Pixel value{};
        if (pattern == 1) value = {2.f, 4.f, 8.f, 0.f};
        if (pattern == 2) value = {ceiling, 32768.f, 2048.f, 0.f};
        if (pattern == 3)
        {
            value = {16.f + float(p) * 8.f, 4.f + float(p) * 4.f, 64.f, 0.f};
            if (p == 0) value[0] = std::numeric_limits<float>::quiet_NaN();
            if (p == 6) value[1] = -std::numeric_limits<float>::infinity();
            if (p == 12) value[2] = std::numeric_limits<float>::infinity();
            if (p == 13) value = {-.25f, -.5f, -2.f, 0.f};
            if (p == 24) value = {ceiling, 32768.f, 2048.f, 0.f};
        }
        for (unsigned c = 0; c < 4; ++c)
        {
            input[p][c] = value[c];
            const float stored = input[p][c];
            normalized[p][c] = std::isfinite(stored) ? std::clamp(stored, 0.f, ceiling) / scale : 0.f;
            glow[p][c] = c == 3 ? (p % 2 ? .75f : .25f) : 0.f;
        }
    }
    auto upload = f.device->makeCommandBuffer("Authored HDR sharpening edge cases", &f.error);
    REQUIRE(upload);
    for (auto [target, pixels] : std::array{
        std::pair{raw.get(), input.data()}, std::pair{original.get(), glow.data()},
        std::pair{scaled.get(), normalized.data()}})
        REQUIRE(const_cast<ALMetalTexture*>(target->colorTexture(0))->upload(
            *upload, 0, 0, {}, pixels, size * 8, &f.error));
    REQUIRE(upload->commitAndWait(&f.error));
    const auto untouched = f.bytes(*raw->colorTexture(0));

    // Independent existing display-CAS control: power-of-two normalization
    // retains the HDR values while satisfying its explicit <=64 headroom API.
    auto oracle = f.world->renderCAS(*scaled, strength, &f.error, ceiling / scale);
    INFO(f.error); REQUIRE(oracle);
    const auto expected = f.read(*oracle);
    f.frame_data->beginFrame(2);
    REQUIRE(f.world->beginMainFrameBatch(2, "Fused HDR sharpening edge cases", &f.error));
    const auto before_pool = f.world->renderTargetPoolStats();
    REQUIRE(f.world->resolveTemporalColor(*original, *raw, *bypassed, &f.error));
    REQUIRE(f.world->resolveTemporalColor(*original, *raw, *filtered, &f.error, nullptr, strength));
    CHECK(f.world->renderTargetPoolStats().acquisitions == before_pool.acquisitions);
    REQUIRE(f.world->commitCommandBatch(&f.error));
    REQUIRE(f.device->waitUntilIdle(&f.error));
    const auto off = f.read(*bypassed), on = f.read(*filtered);
    unsigned nonfinite_off = 0;
    for (unsigned p = 0; p < count; ++p)
    {
        CHECK(off[p][3] == float(glow[p][3]));
        CHECK(on[p][3] == off[p][3]);
        for (unsigned c = 0; c < 3; ++c)
        {
            nonfinite_off += !std::isfinite(off[p][c]);
            if (pattern != 3) CHECK(off[p][c] == float(input[p][c]));
            REQUIRE(std::isfinite(on[p][c]));
            CHECK(on[p][c] >= 0.f); CHECK(on[p][c] <= ceiling);
            const float reference = expected[p][c] * scale;
            int exponent = 0;
            std::frexp(std::max(reference, 0x1p-14f), &exponent);
            // Both controls store binary16. Allow two representational ULPs
            // plus normalized-control subnormal rounding, not a visual budget.
            const float tolerance = 2.f * std::ldexp(1.f, exponent - 11) + .0002f;
            CHECK(std::abs(on[p][c] - reference) <= tolerance);
        }
    }
    if (pattern == 3)
    {
        CHECK(nonfinite_off > 0);
        CHECK(off[13][0] < 0.f); // Off does not sanitize the original RGB expression.
    }
    CHECK(f.bytes(*raw->colorTexture(0)) == untouched);
}
