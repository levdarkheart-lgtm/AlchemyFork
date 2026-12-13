/** Native G-buffer material markers select the light-map geometric normal.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#include "../almetalworld.h"
#include "../almetalpipeline.h"
#include "../almetalstagetiming.h"
#include <catch2/catch_test_macros.hpp>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <memory>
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

    explicit Fixture(bool high) : high_precision(high)
    {
        device = ALMetalDevice::create(&error); INFO(error); REQUIRE(device);
        frame_data = ALMetalWorldFrameData::create(*device, &error); REQUIRE(frame_data);
        frame_data->beginFrame(1);
        // Load the exact build-generated viewer asset explicitly. A missing
        // asset must fail this fixture, never select runtime source compilation.
        auto loaded = ALMetalShaderLibrary::loadFile(*device, AL_METAL_BUILTIN_LIBRARY_PATH, &error);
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
        shadows.constants.config[3] = 2; // Multi-tap PCF must consume receiver-plane derivatives.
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
    std::vector<Visibility> render(float blue, bool pbr, bool shadow,
        bool experiment = false, float projection_xy = 0.f, float blur_radius = 0.f,
        float projection_z = 0.f, bool compare = false)
    {
        auto upload = device->makeCommandBuffer("Light-map material-tagged normal payload", &error); REQUIRE(upload);
        auto* normal = const_cast<ALMetalTexture*>(gbuffer->colorTexture(2));
        // XY encode the sloped receiver's true shading normal. Legacy blue is
        // alpha/environment metadata; only a PBR marker permits packed geometry.
        if (high_precision)
        {
            std::vector<std::array<std::uint16_t, 4>> values(side * side,
                {21845, 32768, static_cast<std::uint16_t>(std::lround(blue * 65535)),
                 static_cast<std::uint16_t>(std::lround((pbr ? .67 : .34) * 65535))});
            REQUIRE(normal->upload(*upload, 0, 0, {}, values.data(), side * 8, &error));
        }
        else
        {
            const std::uint32_t packed = 341u | (512u << 10) |
                (static_cast<std::uint32_t>(std::lround(blue * 1023)) << 20) |
                (static_cast<std::uint32_t>(std::lround((pbr ? .67 : .34) * 3)) << 30);
            std::vector<std::uint32_t> values(side * side, packed);
            REQUIRE(normal->upload(*upload, 0, 0, {}, values.data(), side * 4, &error));
        }
        REQUIRE(upload->commitAndWait(&error));
        ALMetalWorldLightMapScene scene;
        scene.gbuffer = gbuffer.get(); scene.noise_texture = noise.get();
        scene.directional_shadows = shadow ? &shadows : nullptr;
        for (unsigned axis = 0; axis < 4; ++axis) scene.constants.inverse_projection[axis * 5] = 1.f;
        scene.constants.inverse_projection[14] = -2.f;
        scene.constants.inverse_projection[3] = projection_xy;
        scene.constants.inverse_projection[7] = -projection_xy;
        scene.constants.inverse_projection[11] = projection_z;
        scene.experimental_ssao_depth = experiment;
        scene.compare_ssao_depth = compare;
        scene.constants.light_direction[2] = 1.f;
        scene.constants.screen[0] = scene.constants.screen[1] = side;
        scene.constants.config[1] = shadow; scene.constants.config[2] = 1;
        scene.constants.config[3] = high_precision;
        scene.constants.ssao[0] = scene.constants.ssao[1] = 16.f;
        scene.constants.ssao[2] = 4.f; scene.constants.ssao[3] = .25f;
        scene.constants.blur_taps[0][0] = scene.constants.blur_taps[0][1] = 1.f;
        scene.constants.blur[0] = blur_radius;
        scene.constants.blur[1] = .1f; // Default zero radius preserves the raw SSAO oracle.
        if (blur_radius != 0.f)
        {
            for (unsigned tap = 1; tap < 4; ++tap)
            {
                scene.constants.blur_taps[tap][1] = 1.f / (tap + 1.f);
                scene.constants.blur_taps[tap][2] = static_cast<float>(tap);
            }
        }
        auto result = renderer->renderLightMap(scene, &error); INFO(error); REQUIRE(result);
        std::vector<Visibility> pixels(side * side);
        REQUIRE(result->colorTexture(0)->readback(*device, 0, 0, {}, pixels.data(), side * 2, &error));
        return pixels;
    }
};
}

TEST_CASE("Main light-map legacy metadata cannot rotate geometry normals or receiver derivatives",
          "[almetal][light-map-normal-contract]")
{
    for (bool high_precision : {false, true})
    for (bool shadow : {false, true})
    {
        CAPTURE(high_precision, shadow);
        Fixture f(high_precision);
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
    {
        CAPTURE(high_precision);
        Fixture f(high_precision);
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


TEST_CASE("Certified SSAO blur projection experiment selects its shader and preserves RG8",
          "[almetal][ssao-depth-experiment]")
{
    for (bool high : {false, true})
    {
        Fixture f(high);
        for (bool pbr : {false, true})
        for (float xy : {0.f, .03125f})
        for (float z : {0.f, -.5f, .5f})
        {
            CAPTURE(high, pbr, xy, z);
            const auto reference = f.render(.5f, pbr, false, false, xy, 2.1f, z);
            auto window = ALMetalStageTimingWindow::create(*f.device, 8, &f.error, true);
            REQUIRE(window);
            std::vector<Visibility> candidate;
            {
                ALMetalStageTimingScope scope(window.get(), 1, 1, -1);
                candidate = f.render(.5f, pbr, false, true, xy, 2.1f, z);
            }
            CHECK(candidate == reference);
            REQUIRE(window->seal(&f.error));
            std::vector<ALMetalStageTimingResult> results;
            REQUIRE(window->poll(results, &f.error));
            REQUIRE(window->isFinished());
            unsigned specialized = 0, generic = 0;
            for (const auto& pass : results)
            for (const auto& pipeline : pass.pipelines)
            {
                specialized += pipeline.fragment == "almetal_world_light_map_blur_perspective_fragment";
                generic += pipeline.fragment == "almetal_world_light_map_blur_fragment";
            }
            CHECK(specialized == (xy == 0.f ? 2 : 0));
            CHECK(generic == (xy == 0.f ? 0 : 2));
            CHECK(f.render(.5f, pbr, false, false, xy, 2.1f, z) == reference);
        }
        for (bool enabled : {false, true})
        {
            f.render(.5f, false, false, enabled, 0.f, 2.1f, .5f, true);
            ALMetalSSAODepthComparison result;
            REQUIRE(f.renderer->pollSSAODepthComparison(result, &f.error));
            CHECK(result.width == side);
            CHECK(result.height == side);
            CHECK(result.changed_pixels[0] == 0);
            CHECK(result.changed_pixels[1] == 0);
            CHECK(result.changed_components[0] == 0);
            CHECK(result.changed_components[1] == 0);
            CHECK(result.maximum_difference[0] == 0);
            CHECK(result.maximum_difference[1] == 0);
            REQUIRE(result.heatmap_rgba.size() == side * side * 4);
            for (std::size_t pixel = 0; pixel < side * side; ++pixel)
            {
                CHECK(result.heatmap_rgba[pixel * 4] == 0);
                CHECK(result.heatmap_rgba[pixel * 4 + 1] == 0);
                CHECK(result.heatmap_rgba[pixel * 4 + 3] == 255);
            }
            CHECK_FALSE(f.renderer->pollSSAODepthComparison(result, &f.error));
        }
    }
}
