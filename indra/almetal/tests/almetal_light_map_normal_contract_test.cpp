/** Native G-buffer material markers select the light-map geometric normal.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#include "../almetalworld.h"
#include "../almetalpipeline.h"
#include "../almetalstagetiming.h"
#include <catch2/catch_test_macros.hpp>
#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <memory>
#include <string>
#include <vector>

namespace
{
constexpr unsigned side = 32;
using Visibility = std::array<std::uint8_t, 2>;

struct Fixture
{
    std::string error;
    std::unique_ptr<ALMetalDevice> device;
    std::shared_ptr<ALMetalWorldFrameData> frame_data;
    std::unique_ptr<ALMetalWorldGBufferRenderer> renderer;
    std::unique_ptr<ALMetalBuffer> vertices, indices;
    std::unique_ptr<ALMetalTexture> diffuse, noise, cascades;
    std::unique_ptr<ALMetalRenderTarget> gbuffer;
    ALMetalWorldDirectionalShadows shadows;
    bool high_precision;
    bool depth_layers = false, reverse_depth = false;
    std::uint64_t frame = 1;

    explicit Fixture(bool high, bool disable_surface_guard = false) : high_precision(high)
    {
        device = ALMetalDevice::create(&error); INFO(error); REQUIRE(device);
        frame_data = ALMetalWorldFrameData::create(*device, &error); REQUIRE(frame_data);
        frame_data->beginFrame(1);
        // Load the exact build-generated viewer asset explicitly. A missing
        // asset must fail this fixture, never select runtime source compilation.
        std::unique_ptr<ALMetalShaderLibrary> loaded;
        if (disable_surface_guard)
        {
            // A negative control over the actual light-map producer, not a
            // second implementation of its shadow filter. Change exactly the
            // reconstructed-depth plane guard; keep every other entry point,
            // depth convention, comparison and numerical operation intact.
            const auto path = std::filesystem::path(__FILE__).parent_path().parent_path() /
                "shaders/almetal_builtin.metal";
            std::ifstream input(path); REQUIRE(input.good());
            std::string source{std::istreambuf_iterator<char>(input), {}};
            const auto begin = source.find("static float2 almetal_world_light_map_value(");
            REQUIRE(begin != std::string::npos);
            const auto end = source.find("\nfragment float2 almetal_world_light_map_fragment(", begin);
            REQUIRE(end != std::string::npos);
            const auto condition = source.find("if (along * along <", begin);
            REQUIRE(condition != std::string::npos); REQUIRE(condition < end);
            REQUIRE(source.find("if (along * along <", condition + 1) >= end);
            source.insert(condition + 4, "false && ");
            loaded = ALMetalShaderLibrary::compileSource(*device, source,
                "Test-only light-map surface guard disabled", &error);
        }
        else
        {
            loaded = ALMetalShaderLibrary::loadFile(*device, AL_METAL_BUILTIN_LIBRARY_PATH, &error);
        }
        INFO(error); REQUIRE(loaded);
        std::shared_ptr<const ALMetalShaderLibrary> library(std::move(loaded));
        renderer = ALMetalWorldGBufferRenderer::create(*device, 1, library, &error);
        INFO(error); REQUIRE(renderer);
        renderer->setFrameData(frame_data);
        struct Geometry
        {
            float positions[4][4]{{-1, -1, -2.5f, 1}, {1, -1, -1.5f, 1},
                                  {-1, 1, -2.5f, 1}, {1, 1, -1.5f, 1}};
            float normals[4][4]{};
            float texcoords[4][2]{};
            std::uint8_t colors[4][4]{};
        } geometry;
        for (unsigned vertex = 0; vertex < 4; ++vertex)
        {
            geometry.normals[vertex][0] = -std::sqrt(.2f);
            geometry.normals[vertex][2] = std::sqrt(.8f);
            std::fill_n(geometry.colors[vertex], 4, std::uint8_t{255});
        }
        const std::array<std::uint16_t, 6> triangle_indices{0, 1, 2, 2, 1, 3};
        ALMetalBufferDescriptor buffer;
        buffer.length = sizeof(geometry); buffer.storage = ALMetalStorageMode::shared;
        vertices = ALMetalBuffer::create(*device, buffer, &error); REQUIRE(vertices);
        REQUIRE(vertices->write(0, &geometry, sizeof(geometry), &error));
        buffer.length = sizeof(triangle_indices);
        indices = ALMetalBuffer::create(*device, buffer, &error); REQUIRE(indices);
        REQUIRE(indices->write(0, triangle_indices.data(), sizeof(triangle_indices), &error));
        ALMetalTextureDescriptor texture;
        texture.format = ALMetalPixelFormat::rgba8_unorm_srgb;
        texture.usage = ALMetalTextureUsage::shader_read;
        diffuse = ALMetalTexture::create(*device, texture, &error); REQUIRE(diffuse);
        texture.width = texture.height = 128; texture.format = ALMetalPixelFormat::rg16_float;
        noise = ALMetalTexture::create(*device, texture, &error); REQUIRE(noise);
        texture.type = ALMetalTextureType::texture_2d_array; texture.array_length = 4;
        texture.width = texture.height = side; texture.format = ALMetalPixelFormat::r32_float;
        cascades = ALMetalTexture::create(*device, texture, &error); REQUIRE(cascades);
        auto upload = device->makeCommandBuffer("Light-map normal-contract authored inputs", &error); REQUIRE(upload);
        const std::array<std::uint8_t, 4> white{255, 255, 255, 255};
        REQUIRE(diffuse->upload(*upload, 0, 0, {}, white.data(), 4, &error));
        std::vector<std::uint16_t> random(128 * 128 * 2);
        for (unsigned i = 0; i < 128 * 128; ++i) random[2 * i] = 0x3c00; // Unit X reflected noise.
        REQUIRE(noise->upload(*upload, 0, 0, {}, random.data(), 128 * 4, &error));
        std::array<float, side * side> shadow_depth;
        for (unsigned y = 0; y < side; ++y) for (unsigned x = 0; x < side; ++x)
            shadow_depth[y * side + x] = .25f + .5f * (float(x) + .5f) / side + .0001f;
        for (unsigned slice = 0; slice < 4; ++slice)
            REQUIRE(cascades->upload(*upload, 0, slice, {}, shadow_depth.data(), side * 4, &error));
        REQUIRE(upload->commitAndWait(&error));

        ALMetalWorldSimpleBatch batch;
        batch.vertices = vertices.get(); batch.indices = indices.get();
        batch.vertex_count = 4; batch.index_count = 6;
        batch.normal_offset = offsetof(Geometry, normals);
        batch.texcoord_offset = offsetof(Geometry, texcoords);
        batch.color_offset = offsetof(Geometry, colors);
        batch.texture_count = 1; batch.diffuse_textures[0] = diffuse.get();
        for (unsigned axis = 0; axis < 4; ++axis)
            batch.modelview_projection[axis * 5] = batch.modelview[axis * 5] = 1.f;
        batch.modelview_projection[14] = 2.f;
        for (unsigned axis = 0; axis < 3; ++axis) batch.normal_matrix[axis][axis] = 1.f;
        ALMetalWorldGBufferScene world;
        world.width = world.height = side; world.hdr = true; world.normal_hdr = high;
        world.batches = &batch; world.batch_count = 1;
        gbuffer = renderer->render(world, &error); INFO(error); REQUIRE(gbuffer);
        REQUIRE(gbuffer->descriptor().colors[2].format == (high
            ? ALMetalPixelFormat::rgba16_unorm : ALMetalPixelFormat::rgb10a2_unorm));

        shadows.depth_texture = cascades.get();
        for (auto& matrix : shadows.constants.shadow_matrix)
        {
            matrix[0] = matrix[5] = matrix[10] = .5f;
            matrix[12] = matrix[13] = .5f; matrix[14] = 1.5f; matrix[15] = 1.f;
        }
        const float clips[4]{4, 8, 12, 16};
        std::copy_n(clips, 4, shadows.constants.shadow_clip);
        std::fill_n(shadows.constants.resolution, 4, float(side));
        shadows.constants.parameters[2] = 200.f;
        // This is the receiving render target's height for Metal-to-GL
        // fragment-coordinate inversion, independent of cascade clip distances.
        shadows.constants.parameters[3] = float(side);
        shadows.constants.config[0] = 4; shadows.constants.config[1] = 0xe;
        shadows.constants.config[3] = 2; // Accepted High normal/metadata coverage; Ultra is separate below.
    }
    ~Fixture() { if (device) device->waitUntilIdle(); }

    float packedGeometricNormal(float oct_x, float oct_y) const
    {
        const unsigned levels = high_precision ? 255 : 31;
        const unsigned range = high_precision ? 65535 : 1023;
        const auto x = static_cast<unsigned>(std::lround(oct_x * levels));
        const auto y = static_cast<unsigned>(std::lround(oct_y * levels));
        return float(x * (levels + 1) + y) / range;
    }

    void makeDepthLayers(bool reverse, bool sky)
    {
        device->waitUntilIdle();
        frame_data->beginFrame(++frame);
        depth_layers = true; reverse_depth = reverse;
        // The seam lies between pixels16 and17, inside a derivative quad.
        // Both actual triangles have z=-distance+.2*x and normal(-.2,0,1).
        // The right layer is farther from the eye, or absent in the sky cell.
        constexpr float seam = 1.f / 16.f;
        struct Geometry
        {
            float positions[8][4]{};
            float normals[8][4]{};
            float texcoords[8][2]{};
            std::uint8_t colors[8][4]{};
        } geometry;
        const float inverse_length = 1.f / std::sqrt(1.04f);
        for (unsigned layer = 0; layer < 2; ++layer)
        {
            const float left = layer == 0 ? -1.f : seam;
            const float right = layer == 0 ? seam : 1.f;
            const float distance = layer == 0 ? 1.6f : 2.4f;
            for (unsigned corner = 0; corner < 4; ++corner)
            {
                const unsigned vertex = 4 * layer + corner;
                const float x = corner & 1u ? right : left;
                geometry.positions[vertex][0] = x;
                geometry.positions[vertex][1] = corner & 2u ? 1.f : -1.f;
                geometry.positions[vertex][2] = -distance + .2f * x;
                geometry.positions[vertex][3] = 1.f;
                geometry.normals[vertex][0] = -.2f * inverse_length;
                geometry.normals[vertex][2] = inverse_length;
                std::fill_n(geometry.colors[vertex], 4, std::uint8_t{255});
            }
        }
        const std::array<std::uint16_t, 12> triangle_indices{0,1,2,2,1,3,4,5,6,6,5,7};
        ALMetalBufferDescriptor buffer;
        buffer.length = sizeof(geometry); buffer.storage = ALMetalStorageMode::shared;
        vertices = ALMetalBuffer::create(*device, buffer, &error); REQUIRE(vertices);
        REQUIRE(vertices->write(0, &geometry, sizeof(geometry), &error));
        buffer.length = sizeof(triangle_indices);
        indices = ALMetalBuffer::create(*device, buffer, &error); REQUIRE(indices);
        REQUIRE(indices->write(0, triangle_indices.data(), sizeof(triangle_indices), &error));
        ALMetalWorldSimpleBatch batch;
        batch.vertices = vertices.get(); batch.indices = indices.get();
        batch.vertex_count = sky ? 4 : 8; batch.index_count = sky ? 6 : 12;
        batch.normal_offset = offsetof(Geometry, normals);
        batch.texcoord_offset = offsetof(Geometry, texcoords);
        batch.color_offset = offsetof(Geometry, colors);
        batch.texture_count = 1; batch.diffuse_textures[0] = diffuse.get();
        for (unsigned axis = 0; axis < 4; ++axis)
            batch.modelview_projection[axis * 5] = batch.modelview[axis * 5] = 1.f;
        // Physical orthographic eye depth: near=-1/far=-3. Forward clip
        // depth is[-1,1]; reverse is already[1,0] for the native producer.
        batch.modelview_projection[10] = reverse ? .5f : -1.f;
        batch.modelview_projection[14] = reverse ? 1.5f : -2.f;
        for (unsigned axis = 0; axis < 3; ++axis) batch.normal_matrix[axis][axis] = 1.f;
        ALMetalWorldGBufferScene world;
        world.width = world.height = side; world.hdr = true; world.normal_hdr = high_precision;
        world.reverse_z = reverse; world.batches = &batch; world.batch_count = 1;
        gbuffer = renderer->render(world, &error); INFO(error); REQUIRE(gbuffer);

        std::array<float, side * side> depth{};
        REQUIRE(gbuffer->depthStencilTexture()->readback(*device, 0, 0, {}, depth.data(), side * 4, &error));
        for (unsigned y = 0; y < side; ++y) for (unsigned x = 0; x < side; ++x)
        {
            const float eye_x = (float(x) + .5f) * 2.f / side - 1.f;
            const float eye_z = -(x < 17 ? 1.6f : 2.4f) + .2f * eye_x;
            const float expected = sky && x >= 17 ? (reverse ? 0.f : 1.f)
                : reverse ? .5f * eye_z + 1.5f : -.5f * eye_z - .5f;
            CAPTURE(x, y, reverse, sky);
            REQUIRE(std::abs(depth[y * side + x] - expected) < 1e-5f);
        }
        for (auto& matrix : shadows.constants.shadow_matrix)
        {
            std::fill_n(matrix, 16, 0.f);
            matrix[0] = matrix[5] = .5f; matrix[12] = matrix[13] = .5f; matrix[15] = 1.f;
            // Light-depth slope cancels the near receiver's true .2*x
            // geometry slope. Its depth is.5 everywhere; the farther layer
            // is.7 forward/.3 reverse. A cross-layer derivative is false.
            matrix[2] = reverse ? -.05f : .05f;
            matrix[10] = reverse ? .25f : -.25f;
            matrix[14] = reverse ? .9f : .1f;
        }
        shadows.constants.parameters[0] = reverse ? .0005f : -.0005f;
        shadows.constants.parameters[1] = 0.f;
        shadows.constants.config[2] = reverse;
        shadows.constants.config[3] = 3u; // Ultra exercises the corrected unclamped RPDB path.
    }

    void setDepthLayerShadow(bool occluded)
    {
        // These authored raw maps isolate the receiver guard. They represent
        // a known plane at the near receiver, or a blocker .006 toward light.
        // They do not purport to test shadow-camera fitting/caster generation.
        std::array<float, side * side> depths{};
        const float forward = occluded ? .494f : .5002f;
        depths.fill(reverse_depth ? 1.f - forward : forward);
        auto upload = device->makeCommandBuffer("Ultra depth-edge authored shadow input", &error); REQUIRE(upload);
        for (unsigned slice = 0; slice < 4; ++slice)
            REQUIRE(cascades->upload(*upload, 0, slice, {}, depths.data(), side * 4, &error));
        REQUIRE(upload->commitAndWait(&error));
    }

    std::vector<Visibility> render(float blue, bool pbr, bool shadow,
                                   bool ordinary_main_view = false, float blur_scale = 0.f)
    {
        auto upload = device->makeCommandBuffer("Light-map material-tagged normal payload", &error); REQUIRE(upload);
        auto* normal = const_cast<ALMetalTexture*>(gbuffer->colorTexture(2));
        // XY encode the sloped receiver's true shading normal. Legacy blue is
        // alpha/environment metadata; only a PBR marker permits packed geometry.
        if (high_precision)
        {
            std::vector<std::array<std::uint16_t, 4>> values(side * side,
                {static_cast<std::uint16_t>(depth_layers ? 27306 : 21845), 32768,
                 static_cast<std::uint16_t>(std::lround(blue * 65535)),
                 static_cast<std::uint16_t>(std::lround((pbr ? .67 : .34) * 65535))});
            REQUIRE(normal->upload(*upload, 0, 0, {}, values.data(), side * 8, &error));
        }
        else
        {
            const std::uint32_t packed = (depth_layers ? 426u : 341u) | (512u << 10) |
                (static_cast<std::uint32_t>(std::lround(blue * 1023)) << 20) |
                (static_cast<std::uint32_t>(std::lround((pbr ? .67 : .34) * 3)) << 30);
            std::vector<std::uint32_t> values(side * side, packed);
            REQUIRE(normal->upload(*upload, 0, 0, {}, values.data(), side * 4, &error));
        }
        REQUIRE(upload->commitAndWait(&error));
        ALMetalWorldLightMapScene scene;
        scene.allow_bounded_ao_blur = ordinary_main_view;
        scene.gbuffer = gbuffer.get(); scene.noise_texture = noise.get();
        scene.directional_shadows = shadow ? &shadows : nullptr;
        for (unsigned axis = 0; axis < 4; ++axis) scene.constants.inverse_projection[axis * 5] = 1.f;
        scene.constants.inverse_projection[14] = -2.f;
        if (depth_layers)
        {
            scene.constants.inverse_projection[10] = reverse_depth ? 2.f : -1.f;
            scene.constants.inverse_projection[14] = reverse_depth ? -3.f : -2.f;
            scene.constants.config[0] = reverse_depth;
        }
        scene.constants.light_direction[2] = 1.f;
        scene.constants.screen[0] = scene.constants.screen[1] = side;
        scene.constants.config[1] = shadow; scene.constants.config[2] = depth_layers ? 0 : 1;
        scene.constants.config[3] = high_precision;
        scene.constants.ssao[0] = scene.constants.ssao[1] = 16.f;
        scene.constants.ssao[2] = 4.f; scene.constants.ssao[3] = .25f;
        scene.constants.blur_taps[0][0] = scene.constants.blur_taps[0][1] = 1.f;
        scene.constants.blur[1] = .1f; // Zero blur radius preserves the raw SSAO oracle.
        if (blur_scale > 0.f)
        {
            scene.constants.blur[0] = blur_scale;
            for (unsigned tap = 0; tap < 4; ++tap)
            {
                scene.constants.blur_taps[tap][1] = .4f - .1f * tap;
                scene.constants.blur_taps[tap][2] = float(tap);
            }
        }
        auto result = renderer->renderLightMap(scene, &error);
        INFO(error); REQUIRE(result);
        REQUIRE(result->descriptor().width == side);
        REQUIRE(result->descriptor().height == side);
        std::vector<Visibility> pixels(side * side);
        REQUIRE(result->colorTexture(0)->readback(*device, 0, 0, {}, pixels.data(), side * 2, &error));
        return pixels;
    }
};
}

TEST_CASE("Qualified AO blur is selected automatically and unsafe footprints retain reference",
          "[almetal][light-map-normal-contract][ao-blur-selection]")
{
    for (bool high_precision : {false, true})
    {
        CAPTURE(high_precision);
        Fixture f(high_precision);
        auto window = ALMetalStageTimingWindow::create(*f.device, 32, &f.error, true);
        INFO(f.error); REQUIRE(window);
        auto render = [&](unsigned frame, bool main_view, float radius)
        {
            ALMetalStageTimingScope scope(window.get(), frame, 1, -1);
            return f.render(.5f, false, true, main_view, radius);
        };
        const auto reference = render(1, false, 2.1f);
        CHECK(render(2, true, 2.1f) == reference);
        const auto wide_reference = render(3, false, 64.f);
        CHECK(render(4, true, 64.f) == wide_reference);
        REQUIRE(window->seal(&f.error));
        f.device->waitUntilIdle();
        std::vector<ALMetalStageTimingResult> reports;
        REQUIRE(window->poll(reports, &f.error)); REQUIRE(window->isFinished());
        std::array<unsigned, 4> blur_passes{};
        for (const auto& report : reports)
        {
            CHECK(report.status == ALMetalStageTimingStatus::complete);
            for (const auto& pipeline : report.pipelines)
            {
                if (pipeline.fragment != "almetal_world_light_map_blur_fragment" &&
                    pipeline.fragment != "almetal_world_light_map_blur_branchless_fragment") continue;
                REQUIRE(report.tag.frame >= 1); REQUIRE(report.tag.frame <= 4);
                ++blur_passes[report.tag.frame - 1];
                CHECK(pipeline.fragment == (report.tag.frame == 2
                    ? "almetal_world_light_map_blur_branchless_fragment"
                    : "almetal_world_light_map_blur_fragment"));
            }
        }
        for (auto count : blur_passes) CHECK(count == 2); // Both physical axes.
    }
}

TEST_CASE("Main light-map legacy metadata cannot rotate geometry normals or receiver derivatives",
          "[almetal][light-map-normal-contract]")
{
    for (bool high_precision : {false, true})
    for (bool shadow : {false, true})
    for (unsigned quality : {0u,1u,2u,3u})
    {
        CAPTURE(high_precision, shadow, quality);
        Fixture f(high_precision);
        f.shadows.constants.config[3] = quality;
        const auto baseline = f.render(0.f, false, shadow);
        for (float metadata : {.25f, .5f, .75f, 1.f})
        {
            CAPTURE(metadata);
            const auto actual = f.render(metadata, false, shadow);
            unsigned legacy_directional_differences_all_pixels = 0;
            unsigned legacy_ao_differences_all_pixels = 0;
            for (std::size_t pixel = 0; pixel < baseline.size(); ++pixel)
            {
                legacy_directional_differences_all_pixels += actual[pixel][0] != baseline[pixel][0];
                legacy_ao_differences_all_pixels += actual[pixel][1] != baseline[pixel][1];
            }
            CAPTURE(legacy_directional_differences_all_pixels, legacy_ao_differences_all_pixels);
            CHECK(bool(actual == baseline));
        }
        // No occluder intersects the authored planar receiver. Correct legacy
        // geometric normals cannot invent SSAO on its flat interior.
        for (unsigned y = 8; y < side - 8; ++y) for (unsigned x = 8; x < side - 8; ++x)
            CHECK(unsigned(baseline[y * side + x][1]) >= 254u);
    }
}

TEST_CASE("Main light-map PBR geometry payload still controls SSAO and shadow receiver derivatives",
          "[almetal][light-map-normal-contract]")
{
    for (bool high_precision : {false, true})
    for (unsigned quality : {0u,1u,2u,3u})
    {
        CAPTURE(high_precision, quality);
        Fixture f(high_precision);
        f.shadows.constants.config[3] = quality;
        if (quality < 2u)
        {
            // The original High fixture samples exactly at texel centres.
            // For a two-wide kernel, its half-texel block offset and lit-side
            // slope cancel, so both normals produce the same comparisons.
            // Stagger the authored plane by a quarter texel and put one depth
            // between the original plane references: z-.0025 (valid RPDB)
            // and z (guard-rejected RPDB), with the texel at z-.001.
            for (auto& matrix : f.shadows.constants.shadow_matrix)
                matrix[12] += .25f / side;
            std::array<float, side * side> depths{};
            for (unsigned y = 0; y < side; ++y) for (unsigned x = 0; x < side; ++x)
                depths[y * side + x] = .25f + .5f * (float(x) + .5f) / side - .001f;
            auto upload = f.device->makeCommandBuffer("PBR original-filter derivative-sensitive phase", &f.error);
            REQUIRE(upload);
            for (unsigned slice = 0; slice < 4; ++slice)
                REQUIRE(f.cascades->upload(*upload, 0, slice, {}, depths.data(), side * 4, &f.error));
            REQUIRE(upload->commitAndWait(&f.error));
        }
        const auto aligned = f.render(f.packedGeometricNormal(1.f / 3.f, .5f), true, true);
        const auto perpendicular = f.render(f.packedGeometricNormal(.5f, 1.f), true, true);
        unsigned ao_changes = 0, shadow_changes = 0;
        for (unsigned y = 8; y < side - 8; ++y) for (unsigned x = 8; x < side - 8; ++x)
        {
            const auto index = y * side + x;
            CHECK(unsigned(aligned[index][1]) >= 254u);
            ao_changes += aligned[index][1] != perpendicular[index][1];
            shadow_changes += aligned[index][0] != perpendicular[index][0];
        }
        CAPTURE(ao_changes, shadow_changes);
        CHECK(ao_changes > 16);
        CHECK(shadow_changes > 16);
    }
}

namespace
{
void checkUltraDepthStrips(const std::vector<Visibility>& pixels, bool sky, bool occluded)
{
    REQUIRE(pixels.size() == side * side);
    for (unsigned y = 8; y < 24; ++y)
    {
        // A fixed edge strip and a separate continuous-surface control.
        // Never omit an adverse edge pixel or select an ROI from the output.
        for (unsigned x : {8u, 9u, 10u, 16u})
        {
            CAPTURE(x, y, sky, occluded);
            const auto& value = pixels[y * side + x];
            if (occluded) CHECK(unsigned(value[0]) <= 1u);
            else CHECK(unsigned(value[0]) >= 254u);
            CHECK(unsigned(value[1]) == 255u); // SSAO disabled in this isolation.
        }
        // The farther opaque layer lies behind the authored plane and is
        // shadowed; an absent layer retains the raw light-map's lit clear.
        for (unsigned x : {17u, 18u, 24u})
        {
            CAPTURE(x, y, sky, occluded);
            const auto& value = pixels[y * side + x];
            if (sky) CHECK(unsigned(value[0]) == 255u);
            else CHECK(unsigned(value[0]) <= 1u);
            CHECK(unsigned(value[1]) == 255u);
        }
    }
}
}

TEST_CASE("Main light-map Ultra rejects cross-surface reconstructed-depth slopes",
          "[almetal][light-map-normal-contract][ultra-depth-discontinuity]")
{
    for (bool high_precision : {false, true})
    {
        Fixture guarded(high_precision), unguarded(high_precision, true);
        for (bool reverse : {false, true})
        {
            CAPTURE(high_precision, reverse);
            guarded.makeDepthLayers(reverse, false);
            unguarded.makeDepthLayers(reverse, false);
            const float blue = guarded.packedGeometricNormal(5.f / 12.f, .5f);
            for (bool occluded : {false, true})
            {
                CAPTURE(occluded);
                guarded.setDepthLayerShadow(occluded);
                unguarded.setDepthLayerShadow(occluded);
                const auto correct = guarded.render(blue, true, true);
                checkUltraDepthStrips(correct, false, occluded);
                const auto negative = unguarded.render(blue, true, true);
                unsigned wrong_edge = 0;
                for (unsigned y = 8; y < 24; ++y)
                {
                    const unsigned value = negative[y * side + 16][0];
                    wrong_edge += occluded ? value > 1u : value < 254u;
                    // The negative control must still render the continuous
                    // foreground correctly; failure is attributed to the seam.
                    const unsigned interior = negative[y * side + 9][0];
                    if (occluded) CHECK(interior <= 1u);
                    else CHECK(interior >= 254u);
                }
                CAPTURE(wrong_edge);
                // At least four of the sixteen predeclared edge pixels must
                // violate the same visibility bounds without the guard.
                CHECK(wrong_edge >= 4);
            }
        }
    }
}

TEST_CASE("Main light-map Ultra preserves lit and shadowed receivers beside cleared sky depth",
          "[almetal][light-map-normal-contract][ultra-sky-discontinuity]")
{
    for (bool high_precision : {false, true})
    {
        Fixture f(high_precision);
        for (bool reverse : {false, true})
        {
            CAPTURE(high_precision, reverse);
            f.makeDepthLayers(reverse, true);
            const float blue = f.packedGeometricNormal(5.f / 12.f, .5f);
            for (bool occluded : {false, true})
            {
                CAPTURE(occluded);
                f.setDepthLayerShadow(occluded);
                checkUltraDepthStrips(f.render(blue, true, true), true, occluded);
            }
        }
    }
    // This observes the actual deferred entry point at a cleared-sky boundary.
    // Guard-disabled sensitivity is separately asserted on the opaque/opaque
    // boundary, isolating the guard from a change of background-depth class.
}

namespace
{
using ProjectorPixel = std::array<float, 4>;
constexpr unsigned cone_side = 256;
constexpr float cone_focal = 1.5f, cone_x = .25f, cone_y = .125f;
constexpr float cone_near = .1f, cone_far = 6.f, contact_gap = .08f;

std::array<float, 16> projectorConeMatrix(bool reverse)
{
    // A real perspective cone, translated off the eye's axis. Its homogeneous
    // w=-z varies across the sloped receiver, unlike the old constant-map tests.
    const float a = cone_far / (cone_far - cone_near);
    const float b = cone_far * cone_near / (cone_far - cone_near);
    std::array<float, 16> m{};
    m[0] = m[5] = .5f * cone_focal;
    m[8] = m[9] = -.5f;
    m[12] = -.5f * cone_focal * cone_x;
    m[13] = -.5f * cone_focal * cone_y;
    m[10] = reverse ? a - 1.f : -a;
    m[14] = reverse ? b : -b;
    m[11] = -1.f;
    return m;
}

void uploadProjectorPBR(Fixture& f, bool perturbed)
{
    auto upload = f.device->makeCommandBuffer("Projector authored PBR normal separation", &f.error);
    REQUIRE(upload);
    // XY is the shading normal. The blue geometric payload remains the actual
    // rasterized plane normal(-.2,0,1) under both shading-normal variants.
    const float oct_x = perturbed ? .5f + .5f * .75f / 1.55f : 5.f / 12.f;
    const float oct_y = perturbed ? .5f + .5f * .2f / 1.55f : .5f;
    const float blue = f.packedGeometricNormal(5.f / 12.f, .5f);
    auto* normal = const_cast<ALMetalTexture*>(f.gbuffer->colorTexture(2));
    if (f.high_precision)
    {
        const std::array<std::uint16_t, 4> value{
            static_cast<std::uint16_t>(std::lround(oct_x * 65535)),
            static_cast<std::uint16_t>(std::lround(oct_y * 65535)),
            static_cast<std::uint16_t>(std::lround(blue * 65535)),
            static_cast<std::uint16_t>(std::lround(.67f * 65535))};
        std::vector<std::array<std::uint16_t, 4>> pixels(side * side, value);
        REQUIRE(normal->upload(*upload, 0, 0, {}, pixels.data(), side * 8, &f.error));
    }
    else
    {
        const std::uint32_t value = static_cast<std::uint32_t>(std::lround(oct_x * 1023)) |
            (static_cast<std::uint32_t>(std::lround(oct_y * 1023)) << 10) |
            (static_cast<std::uint32_t>(std::lround(blue * 1023)) << 20) | (2u << 30);
        std::vector<std::uint32_t> pixels(side * side, value);
        REQUIRE(normal->upload(*upload, 0, 0, {}, pixels.data(), side * 4, &f.error));
    }
    // A finite nonmetallic PBR material, without ambient projector light.
    // Geometry/depth came from the actual world renderer; these two material
    // attachments are authored to isolate its deferred consumer contract.
    std::vector<std::array<std::uint8_t, 4>> orm(side * side, {255, 180, 0, 0});
    auto* specular = const_cast<ALMetalTexture*>(f.gbuffer->colorTexture(1));
    REQUIRE(specular->upload(*upload, 0, 0, {}, orm.data(), side * 4, &f.error));
    REQUIRE(upload->commitAndWait(&f.error));
}

std::vector<ProjectorPixel> projectorPixels(Fixture& f, const ALMetalWorldProjectorLightingScene& scene)
{
    // The existing mega-suite's zero-base/in-place production API, without a
    // second shader or any copied lighting math in the oracle.
    ALMetalRenderTargetDescriptor descriptor;
    descriptor.width = descriptor.height = side;
    descriptor.colors[0].format = ALMetalPixelFormat::rgba16_float;
    auto target = ALMetalRenderTarget::create(*f.device, descriptor, &f.error); REQUIRE(target);
    ALMetalRenderPassConfig clear;
    clear.colors[0].load = ALMetalLoadAction::clear;
    clear.colors[0].store = ALMetalStoreAction::store;
    clear.colors[0].clear = {0, 0, 0, 0};
    auto pass = target->makeRenderPass(clear, &f.error); REQUIRE(pass);
    auto command = f.device->makeCommandBuffer("Projector zero contribution base", &f.error); REQUIRE(command);
    auto encoder = ALMetalRenderEncoder::begin(*command, *pass, "Clear projector base", &f.error);
    REQUIRE(encoder); REQUIRE(encoder->end(&f.error)); REQUIRE(command->commitAndWait(&f.error));
    REQUIRE(f.renderer->accumulateProjectorLights(*target, scene, &f.error));
    INFO(f.error);
    std::vector<std::array<std::uint16_t, 4>> raw(side * side);
    REQUIRE(target->colorTexture(0)->readback(*f.device, 0, 0, {}, raw.data(), side * 8, &f.error));
    std::vector<ProjectorPixel> result(raw.size());
    for (std::size_t pixel = 0; pixel < raw.size(); ++pixel)
        for (unsigned channel = 0; channel < 4; ++channel)
        {
            result[pixel][channel] = static_cast<float>(std::bit_cast<_Float16>(raw[pixel][channel]));
            REQUIRE(std::isfinite(result[pixel][channel]));
        }
    return result;
}
}

TEST_CASE("Deferred perspective projector preserves PBR geometric lit and contact masks",
          "[almetal][light-map-normal-contract][projector-cone-quality]")
{
    for (bool high_precision : {false, true})
    {
        Fixture f(high_precision);
        ALMetalTextureDescriptor texture;
        texture.format = ALMetalPixelFormat::rgba8_unorm_srgb;
        texture.usage = ALMetalTextureUsage::shader_read;
        auto cookie = ALMetalTexture::create(*f.device, texture, &f.error); REQUIRE(cookie);
        texture.type = ALMetalTextureType::texture_2d_array;
        texture.format = ALMetalPixelFormat::r32_float;
        texture.width = texture.height = cone_side; texture.array_length = 2;
        auto maps = ALMetalTexture::create(*f.device, texture, &f.error); REQUIRE(maps);
        auto cookie_upload = f.device->makeCommandBuffer("Projector white cookie", &f.error); REQUIRE(cookie_upload);
        const std::array<std::uint8_t, 4> white{255,255,255,255};
        REQUIRE(cookie->upload(*cookie_upload, 0, 0, {}, white.data(), 4, &f.error));
        REQUIRE(cookie_upload->commitAndWait(&f.error));
        for (bool reverse : {false, true})
        {
            CAPTURE(high_precision, reverse);
            f.makeDepthLayers(reverse, false);
            std::vector<float> depths(cone_side * cone_side);
            const float a = cone_far / (cone_far - cone_near);
            const float b = cone_far * cone_near / (cone_far - cone_near);
            for (unsigned y = 0; y < cone_side; ++y) for (unsigned x = 0; x < cone_side; ++x)
            {
                const float u = (float(x) + .5f) / cone_side, v = (float(y) + .5f) / cone_side;
                const bool blocker = u > .25f && u < .5f && v > .3f && v < .7f;
                // Independent ray/plane intersection from the off-axis light.
                // The blocker is parallel and .08m along the true normal:
                // larger than the retained .04m offset plus fixed-kernel reach.
                const float plane_distance = 1.6f - (blocker ? contact_gap * std::sqrt(1.04f) : 0.f);
                const float ray_x = (2.f * u - 1.f) / cone_focal;
                const float distance = (plane_distance - .2f * cone_x) / (1.f + .2f * ray_x);
                const float forward = a - b / distance;
                REQUIRE(forward > 0.f); REQUIRE(forward < 1.f);
                depths[y * cone_side + x] = reverse ? 1.f - forward : forward;
            }
            auto upload = f.device->makeCommandBuffer("Projector analytic plane and contact blocker", &f.error);
            REQUIRE(upload);
            for (unsigned slice = 0; slice < 2; ++slice)
                REQUIRE(maps->upload(*upload, 0, slice, {}, depths.data(), cone_side * 4, &f.error));
            REQUIRE(upload->commitAndWait(&f.error));

            ALMetalWorldDirectionalShadows shadows;
            shadows.depth_texture = maps.get();
            const auto matrix = projectorConeMatrix(reverse), cookie_matrix = projectorConeMatrix(false);
            for (unsigned slice = 0; slice < 2; ++slice)
                std::copy(matrix.begin(), matrix.end(), shadows.constants.shadow_matrix[slice]);
            shadows.constants.shadow_clip[2] = 10.f; shadows.constants.shadow_clip[3] = 20.f;
            shadows.constants.resolution[0] = shadows.constants.resolution[1] = cone_side;
            shadows.constants.resolution[2] = shadows.constants.resolution[3] = side;
            // Actual unchanged projector defaults. Sign the bias exactly once.
            shadows.constants.parameters[0] = reverse ? .0002f : -.0002f;
            shadows.constants.parameters[1] = .04f;
            shadows.constants.parameters[2] = 200.f; shadows.constants.parameters[3] = side;
            shadows.constants.config[0] = 2; shadows.constants.config[2] = reverse;
            ALMetalWorldProjectorLight light;
            light.cookie_texture = cookie.get();
            light.position_radius[0] = light.projector_origin[0] = cone_x;
            light.position_radius[1] = light.projector_origin[1] = cone_y;
            light.position_radius[3] = cone_far;
            light.color_falloff[0] = light.color_falloff[1] = light.color_falloff[2] = 1.f;
            std::copy(cookie_matrix.begin(), cookie_matrix.end(), light.projector_matrix);
            light.projector_normal[2] = -1.f; light.projector_normal[3] = cone_far - cone_near;
            light.projector_origin[3] = 2.f; light.sampling[0] = 1.f;
            ALMetalWorldProjectorLightingScene scene;
            scene.gbuffer = f.gbuffer.get(); scene.lights = &light; scene.light_count = 1;
            scene.projector_shadows = &shadows; scene.hdr = true; scene.normal_hdr = high_precision;
            scene.reverse_z = reverse;
            for (unsigned axis = 0; axis < 4; ++axis) scene.inverse_projection[axis * 5] = 1.f;
            scene.inverse_projection[10] = reverse ? 2.f : -1.f;
            scene.inverse_projection[14] = reverse ? -3.f : -2.f;
            std::vector<ProjectorPixel> flat_reference;
            for (bool perturbed : {false, true})
            {
                CAPTURE(perturbed);
                uploadProjectorPBR(f, perturbed);
                light.shadow_channel = -1;
                const auto reference = projectorPixels(f, scene);
                if (!perturbed) flat_reference = reference;
                else
                {
                    unsigned changed = 0;
                    for (unsigned y = 4; y < 28; ++y) for (unsigned x = 0; x < 16; ++x)
                        changed += std::abs(reference[y * side + x][0] - flat_reference[y * side + x][0]) > .001f;
                    CHECK(changed >= 16); // The actual PBR consumer sees the shading perturbation.
                }
                light.shadow_channel = 0;
                for (unsigned quality : {2u,3u})
                {
                    CAPTURE(quality);
                    shadows.constants.config[3] = quality;
                    const auto actual = projectorPixels(f, scene);
                    unsigned lit = 0, contact = 0;
                    for (unsigned y = 4; y < 28; ++y) for (unsigned x = 0; x < 16; ++x)
                    {
                        const float eye_x = (float(x) + .5f) * 2.f / side - 1.f;
                        const float eye_y = (float(y) + .5f) * 2.f / side - 1.f;
                        const float distance = 1.6f - .2f * eye_x;
                        const float u = .5f + .5f * cone_focal * (eye_x - cone_x) / distance;
                        const float v = .5f + .5f * cone_focal * (eye_y - cone_y) / distance;
                        if (!(u > .12f && u < .88f && v > .12f && v < .88f)) continue;
                        const bool known_contact = u > .31f && u < .44f && v > .36f && v < .64f;
                        const bool known_lit = u < .19f || u > .56f || v < .24f || v > .76f;
                        if (!known_contact && !known_lit) continue;
                        lit += known_lit; contact += known_contact;
                        CAPTURE(x, y, known_lit, known_contact);
                        for (unsigned channel = 0; channel < 3; ++channel)
                        {
                            const float energy = reference[y * side + x][channel];
                            REQUIRE(energy > 1e-4f); // Positive real lighting, never an empty/fallback pass.
                            const float value = actual[y * side + x][channel];
                            if (known_contact) CHECK(value <= .01f * energy);
                            else CHECK(std::abs(value - energy) <= .01f * energy);
                        }
                    }
                    CHECK(lit >= 32); CHECK(contact >= 24);
                }
            }
        }
    }
}
