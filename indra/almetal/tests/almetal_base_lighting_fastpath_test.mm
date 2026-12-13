/**
 * @file almetal_base_lighting_fastpath_test.mm
 * @brief Deferred fullbright early-out and its material/depth boundaries.
 *
 * $LicenseInfo:firstyear=2026&license=viewerlgpl$
 * Alchemy Viewer Source Code
 * Copyright (C) 2026, Alchemy Viewer Project
 * $/LicenseInfo$
 */

#include "../almetaldevice.h"
#include "../almetalpipeline.h"
#include "../almetalresource.h"
#include "../almetalworld.h"

#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace
{
    constexpr std::uint32_t size = 4;
    constexpr std::size_t pixel_count = size * size;
    constexpr std::array<std::uint8_t, 3> encoded_albedo{{255, 128, 64}};
    constexpr std::array<std::uint8_t, 4> environment_color{{32, 192, 64, 255}};

    float linear(float value)
    {
        return value <= 0.04045f ? value / 12.92f
            : std::pow((value + 0.055f) / 1.055f, 2.4f);
    }

    float halfValue(std::uint16_t bits)
    {
        const unsigned exponent = (bits >> 10) & 31u;
        const float magnitude = exponent == 0
            ? std::ldexp(static_cast<float>(bits & 1023u), -24)
            : std::ldexp(1.f + static_cast<float>(bits & 1023u) / 1024.f,
                         static_cast<int>(exponent) - 15);
        return (bits & 0x8000u) != 0 ? -magnitude : magnitude;
    }
}

TEST_CASE("almetal: base fullbright preserves linear output and exact material guards",
          "[almetal][base-light-fastpath][emissive-toggle]")
{
    for (const bool hdr : {false, true})
    @autoreleasepool
    {
        std::string error;
        auto device = ALMetalDevice::create(&error);
        INFO(error);
        REQUIRE(device);
        auto renderer = ALMetalWorldGBufferRenderer::create(*device, &error);
        INFO(error);
        REQUIRE(renderer);

        ALMetalRenderTargetDescriptor descriptor;
        descriptor.width = size;
        descriptor.height = size;
        descriptor.color_attachment_count = 4;
        descriptor.colors[0].format = ALMetalPixelFormat::rgba8_unorm_srgb;
        descriptor.colors[1].format = ALMetalPixelFormat::rgba8_unorm;
        descriptor.colors[2].format = ALMetalPixelFormat::rgba16_unorm;
        descriptor.colors[3].format = hdr ? ALMetalPixelFormat::rg11b10_float
                                        : ALMetalPixelFormat::rgba8_unorm;
        descriptor.depth_stencil_format = ALMetalPixelFormat::depth32_float_stencil8;
        descriptor.depth_stencil_shader_read = true;
        descriptor.label = "Fullbright boundary G-buffer";
        std::array<std::unique_ptr<ALMetalTexture>, 4> colors;
        for (std::size_t slot = 0; slot < colors.size(); ++slot)
        {
            ALMetalTextureDescriptor color;
            color.width = size;
            color.height = size;
            color.format = descriptor.colors[slot].format;
            color.usage = ALMetalTextureUsage::shader_read |
                ALMetalTextureUsage::render_target;
            colors[slot] = ALMetalTexture::create(*device, color, &error);
            REQUIRE(colors[slot]);
            descriptor.colors[slot].texture = colors[slot].get();
        }
        auto gbuffer = ALMetalRenderTarget::create(*device, descriptor, &error);
        INFO(error);
        REQUIRE(gbuffer);

        ALMetalTextureDescriptor environment_descriptor;
        environment_descriptor.type = ALMetalTextureType::texture_cube;
        environment_descriptor.format = ALMetalPixelFormat::rgba8_unorm;
        environment_descriptor.storage = ALMetalStorageMode::private_gpu;
        environment_descriptor.usage = ALMetalTextureUsage::shader_read;
        environment_descriptor.label = "Fullbright boundary legacy environment";
        auto environment = ALMetalTexture::create(*device, environment_descriptor, &error);
        REQUIRE(environment);
        ALMetalTextureDescriptor light_descriptor;
        light_descriptor.width = size;
        light_descriptor.height = size;
        light_descriptor.format = ALMetalPixelFormat::rg8_unorm;
        light_descriptor.storage = ALMetalStorageMode::private_gpu;
        light_descriptor.usage = ALMetalTextureUsage::shader_read;
        light_descriptor.label = "Fullbright boundary light map";
        auto light_map = ALMetalTexture::create(*device, light_descriptor, &error);
        REQUIRE(light_map);
        auto upload = device->makeCommandBuffer("Fullbright fixed inputs", &error);
        REQUIRE(upload);
        for (std::uint32_t face = 0; face < 6; ++face)
        {
            REQUIRE(environment->upload(*upload, 0, face, {},
                environment_color.data(), sizeof(environment_color), &error));
        }
        std::array<std::uint8_t, pixel_count * 2> light{};
        light.fill(255);
        REQUIRE(light_map->upload(*upload, 0, 0, {}, light.data(), size * 2, &error));
        REQUIRE(upload->commitAndWait(&error));

        ALMetalWorldBaseLightingScene scene;
        scene.gbuffer = gbuffer.get();
        scene.light_map = light_map.get();
        scene.legacy_environment = environment.get();
        scene.hdr = hdr;
        scene.constants.environment_config[0] = 1;
        scene.constants.light_direction[2] = 1.f;
        // With no ambient/sun and no gloss, the original legacy expression
        // is mix(0, decoded_albedo, alpha), followed by its environment mix.
        // PBR has zero material AO, so its IBL is dark and its independent
        // emissive channel supplies an analytic classification check.
        for (std::size_t axis = 0; axis < 4; ++axis)
            scene.constants.inverse_projection[axis * 4 + axis] = 1.f;

        struct Case
        {
            const char* name;
            std::uint8_t alpha;
            std::uint16_t environment;
            bool pbr;
            bool clear_depth;
        };
        const std::array<Case, 5> cases{{
            {"fully fullbright", 255, 0, false, false},
            {"alpha 254 is still shaded", 254, 0, false, false},
            {"positive environment survives fullbright", 255, 32768, false, false},
            {"PBR alpha one is material coverage", 255, 0, true, false},
            {"clear depth remains outside geometry", 255, 0, false, true},
        }};
        for (const bool reverse_z : {false, true})
        {
            for (const bool suppress_emissive : {false, true})
            for (const bool classic : {false, true})
            {
                for (const Case& sample : cases)
                {
                    CAPTURE(sample.name, hdr, reverse_z, classic, suppress_emissive);
                    ALMetalRenderPassConfig clear;
                    clear.clear_depth = sample.clear_depth
                        ? (reverse_z ? 0.0 : 1.0)
                        : (reverse_z ? 0.75 : 0.25);
                    clear.depth_store = ALMetalStoreAction::store;
                    clear.stencil_store = ALMetalStoreAction::store;
                    clear.colors[3].clear = {0.25, 0.5, 1.0, 0.0};
                    auto pass = gbuffer->makeRenderPass(clear, &error);
                    auto command = device->makeCommandBuffer("Fullbright boundary inputs", &error);
                    REQUIRE(pass);
                    REQUIRE(command);
                    auto encoder = ALMetalRenderEncoder::begin(*command, *pass,
                        "Fullbright boundary G-buffer clear", &error);
                    REQUIRE(encoder);
                    REQUIRE(encoder->end(&error));

                    std::array<std::uint8_t, pixel_count * 4> albedo{};
                    std::array<std::uint8_t, pixel_count * 4> specular{};
                    std::array<std::uint16_t, pixel_count * 4> normal{};
                    for (std::size_t pixel = 0; pixel < pixel_count; ++pixel)
                    {
                        for (std::size_t channel = 0; channel < 3; ++channel)
                            albedo[pixel * 4 + channel] = encoded_albedo[channel];
                        albedo[pixel * 4 + 3] = sample.alpha;
                        specular[pixel * 4 + 1] = sample.pbr ? 255 : 0;
                        normal[pixel * 4] = 32768;
                        normal[pixel * 4 + 1] = 32768;
                        normal[pixel * 4 + 2] = sample.environment;
                        normal[pixel * 4 + 3] = sample.pbr ? 43908 : 0;
                    }
                    REQUIRE(colors[0]->upload(*command, 0, 0, {},
                        albedo.data(), size * 4, &error));
                    REQUIRE(colors[1]->upload(*command, 0, 0, {},
                        specular.data(), size * 4, &error));
                    REQUIRE(colors[2]->upload(*command, 0, 0, {},
                        normal.data(), size * 8, &error));
                    REQUIRE(command->commitAndWait(&error));
                    scene.constants.config[0] = reverse_z ? 1 : 0;
                    scene.constants.config[1] = classic ? 1 : 0;
                    scene.constants.environment_config[1] = suppress_emissive ? 1u : 0u;
                    auto output = renderer->renderBaseLighting(scene, &error);
                    INFO(error);
                    REQUIRE(output);
                    std::array<std::uint16_t, pixel_count * 4> pixels{};
                    REQUIRE(output->colorTexture(0)->readback(*device, 0, 0, {},
                        pixels.data(), size * 8, &error));
                    CHECK(output->descriptor().colors[0].format ==
                          ALMetalPixelFormat::rgba16_float);
                    for (std::size_t pixel = 0; pixel < pixel_count; ++pixel)
                    {
                        for (std::size_t channel = 0; channel < 3; ++channel)
                        {
                            float expected = linear(encoded_albedo[channel] / 255.f) *
                                (sample.alpha / 255.f);
                            if (sample.environment != 0)
                            {
                                const float weight = sample.environment / 65535.f;
                                const float encoded = encoded_albedo[channel] / 255.f;
                                expected = linear(encoded * (1.f - weight) +
                                    environment_color[channel] / 255.f * 2.f * weight);
                            }
                            if (sample.pbr)
                            {
                                expected = suppress_emissive ? 0.f
                                    : std::array<float, 3>{{0.25f, 0.5f, 1.f}}[channel];
                                // The G-buffer emissive storage still follows
                                // HDR. Its UNORM8 input quantizes before the
                                // now-float Screen; do not clamp that Screen.
                                if (!hdr) expected = std::round(expected * 255.f) / 255.f;
                            }
                            expected *= classic ? 1.1f : 1.f;
                            if (sample.clear_depth) expected = 0.f;
                            const float actual = halfValue(pixels[pixel * 4 + channel]);
                            CHECK(std::abs(actual - expected) < 0.001f);
                        }
                        CHECK(pixels[pixel * 4 + 3] == 0);
                    }
                }
            }
        }
    }
}

namespace
{
    // Authored G-buffer values isolate AO's contribution in the actual BASE
    // fragment: white legacy/PBR albedo, ambient only, no emission/sun and a
    // black environment. PBR keeps valid material AO and finite roughness.
    // Depth is produced by public clear/copy owners, never interleaved CPU
    // writes to the combined depth-stencil attachment.
    struct SSAOUpsampleInputs
    {
        ALMetalDevice& device;
        ALMetalWorldGBufferRenderer& renderer;
        std::string error;
        const unsigned width, height;
        const bool reverse, high_normal, pbr;
        std::array<std::unique_ptr<ALMetalTexture>, 4> colors;
        std::unique_ptr<ALMetalRenderTarget> gbuffer, near_depth, far_depth, sky_depth;
        std::unique_ptr<ALMetalTexture> environment, full_map, half_map;

        SSAOUpsampleInputs(ALMetalDevice& gpu, ALMetalWorldGBufferRenderer& world,
                           unsigned w, unsigned h, bool reverse_z, bool high, bool material_pbr)
            : device(gpu), renderer(world), width(w), height(h),
              reverse(reverse_z), high_normal(high), pbr(material_pbr)
        {
            ALMetalRenderTargetDescriptor descriptor;
            descriptor.width = width; descriptor.height = height;
            descriptor.color_attachment_count = 4;
            descriptor.colors[0].format = ALMetalPixelFormat::rgba8_unorm_srgb;
            descriptor.colors[1].format = ALMetalPixelFormat::rgba8_unorm;
            descriptor.colors[2].format = high_normal ? ALMetalPixelFormat::rgba16_unorm
                                                     : ALMetalPixelFormat::rgb10a2_unorm;
            descriptor.colors[3].format = ALMetalPixelFormat::rg11b10_float;
            descriptor.depth_stencil_format = ALMetalPixelFormat::depth32_float_stencil8;
            descriptor.depth_stencil_shader_read = true;
            descriptor.label = "SSAO upsample authored G-buffer";
            for (unsigned attachment = 0; attachment < colors.size(); ++attachment)
            {
                ALMetalTextureDescriptor texture;
                texture.width = width; texture.height = height;
                texture.format = descriptor.colors[attachment].format;
                texture.usage = ALMetalTextureUsage::shader_read | ALMetalTextureUsage::render_target;
                colors[attachment] = ALMetalTexture::create(device, texture, &error);
                INFO(error); REQUIRE(colors[attachment]);
                descriptor.colors[attachment].texture = colors[attachment].get();
            }
            gbuffer = ALMetalRenderTarget::create(device, descriptor, &error);
            INFO(error); REQUIRE(gbuffer);
            descriptor.color_attachment_count = 0;
            near_depth = ALMetalRenderTarget::create(device, descriptor, &error);
            far_depth = ALMetalRenderTarget::create(device, descriptor, &error);
            sky_depth = ALMetalRenderTarget::create(device, descriptor, &error);
            REQUIRE(near_depth); REQUIRE(far_depth); REQUIRE(sky_depth);

            ALMetalTextureDescriptor map;
            map.type = ALMetalTextureType::texture_cube;
            map.format = ALMetalPixelFormat::rgba8_unorm;
            map.usage = ALMetalTextureUsage::shader_read;
            environment = ALMetalTexture::create(device, map, &error); REQUIRE(environment);
            map.type = ALMetalTextureType::texture_2d;
            map.width = width; map.height = height; map.format = ALMetalPixelFormat::rg8_unorm;
            full_map = ALMetalTexture::create(device, map, &error); REQUIRE(full_map);
            map.width = (width + 1) / 2; map.height = (height + 1) / 2;
            half_map = ALMetalTexture::create(device, map, &error); REQUIRE(half_map);

            auto command = device.makeCommandBuffer("SSAO upsample fixed authored inputs", &error);
            REQUIRE(command);
            const auto clear = [&](ALMetalRenderTarget& target, double depth)
            {
                ALMetalRenderPassConfig config;
                config.clear_depth = depth;
                config.depth_store = config.stencil_store = ALMetalStoreAction::store;
                auto pass = target.makeRenderPass(config, &error); REQUIRE(pass);
                auto encoder = ALMetalRenderEncoder::begin(*command, *pass,
                    "SSAO upsample fixed guide depth", &error); REQUIRE(encoder);
                REQUIRE(encoder->end(&error));
            };
            clear(*near_depth, reverse ? .75 : .25);
            clear(*far_depth, reverse ? .25 : .75);
            clear(*sky_depth, reverse ? 0. : 1.);
            std::vector<std::uint8_t> albedo(width * height * 4, 255);
            for (unsigned pixel = 0; pixel < width * height; ++pixel)
                albedo[pixel * 4 + 3] = 0;
            std::vector<std::uint32_t> zeros(width * height, 0);
            std::vector<std::array<std::uint8_t, 4>> material(width * height,
                {static_cast<std::uint8_t>(pbr ? 255 : 0),
                 static_cast<std::uint8_t>(pbr ? 128 : 0), 0, 0});
            REQUIRE(colors[0]->upload(*command, 0, 0, {}, albedo.data(), width * 4, &error));
            REQUIRE(colors[1]->upload(*command, 0, 0, {}, material.data(), width * 4, &error));
            REQUIRE(colors[3]->upload(*command, 0, 0, {}, zeros.data(), width * 4, &error));
            if (high_normal)
            {
                std::vector<std::array<std::uint16_t, 4>> normals(width * height,
                    {32768, 32768, static_cast<std::uint16_t>(pbr ? 32896 : 0),
                     static_cast<std::uint16_t>(pbr ? 43908 : 0)});
                REQUIRE(colors[2]->upload(*command, 0, 0, {}, normals.data(), width * 8, &error));
            }
            else
            {
                std::vector<std::uint32_t> normals(width * height,
                    512u | (512u << 10) | (pbr ? (528u << 20) | (2u << 30) : 0u));
                REQUIRE(colors[2]->upload(*command, 0, 0, {}, normals.data(), width * 4, &error));
            }
            const std::array<std::uint8_t, 4> black{0, 0, 0, 255};
            for (unsigned face = 0; face < 6; ++face)
                REQUIRE(environment->upload(*command, 0, face, {}, black.data(), 4, &error));
            REQUIRE(gbuffer->copyDepthStencilFrom(*command, *near_depth->depthStencilTexture(), {}, &error));
            REQUIRE(command->commitAndWait(&error));
        }

        void guides(bool edge, bool vertical, bool right_is_sky = false)
        {
            auto command = device.makeCommandBuffer("SSAO upsample guide-depth layout", &error);
            REQUIRE(command);
            REQUIRE(gbuffer->copyDepthStencilFrom(*command, *near_depth->depthStencilTexture(), {}, &error));
            if (edge)
            {
                ALMetalTextureCopy copy;
                const unsigned boundary = (vertical ? height : width) / 2;
                copy.destination_x = vertical ? 0 : boundary;
                copy.destination_y = vertical ? boundary : 0;
                copy.source_region.width = vertical ? width : width - boundary;
                copy.source_region.height = vertical ? height - boundary : height;
                const auto& source = right_is_sky ? sky_depth : far_depth;
                REQUIRE(gbuffer->copyDepthStencilFrom(*command, *source->depthStencilTexture(), copy, &error));
            }
            REQUIRE(command->commitAndWait(&error));
        }

        unsigned thinSurface(bool background_is_sky)
        {
            // Neither of the adjacent coarse guides lies on this one-pixel
            // surface. A nearest-AO fallback would incorrectly darken it.
            const unsigned column = width == 8 ? 2 : 3;
            auto command = device.makeCommandBuffer("SSAO upsample unmatched thin surface", &error);
            REQUIRE(command);
            const auto& background = background_is_sky ? sky_depth : far_depth;
            REQUIRE(gbuffer->copyDepthStencilFrom(*command, *background->depthStencilTexture(), {}, &error));
            ALMetalTextureCopy copy;
            copy.source_region.width = 1; copy.source_region.height = height;
            copy.destination_x = column;
            REQUIRE(gbuffer->copyDepthStencilFrom(*command, *near_depth->depthStencilTexture(), copy, &error));
            REQUIRE(command->commitAndWait(&error));
            return column;
        }

        void halfConstant(std::uint8_t value)
        {
            const unsigned w = (width + 1) / 2, h = (height + 1) / 2;
            std::vector<std::uint8_t> values(w * h * 2, 255);
            for (unsigned pixel = 0; pixel < w * h; ++pixel) values[pixel * 2 + 1] = value;
            auto command = device.makeCommandBuffer("SSAO upsample constant reduced AO", &error);
            REQUIRE(command);
            REQUIRE(half_map->upload(*command, 0, 0, {}, values.data(), w * 2, &error));
            REQUIRE(command->commitAndWait(&error));
        }

        void maps(bool edge, bool vertical, std::uint8_t constant = 255)
        {
            const auto fill = [&](unsigned w, unsigned h, bool reduced)
            {
                std::vector<std::uint8_t> values(w * h * 2, 255);
                for (unsigned y = 0; y < h; ++y) for (unsigned x = 0; x < w; ++x)
                {
                    // This is the authored half image's classification, not
                    // the reconstruction formula under test. Align each AO
                    // value with the producer's nearest full-depth texel.
                    const unsigned px = reduced ? ((2 * x + 1) * width) / (2 * w) : x;
                    const unsigned py = reduced ? ((2 * y + 1) * height) / (2 * h) : y;
                    const bool first = (vertical ? py : px) < (vertical ? height : width) / 2;
                    values[(y * w + x) * 2 + 1] = edge ? (first ? 0 : constant) : constant;
                }
                return values;
            };
            const auto full = fill(width, height, false);
            const unsigned half_width = (width + 1) / 2, half_height = (height + 1) / 2;
            const auto half = fill(half_width, half_height, true);
            auto command = device.makeCommandBuffer("SSAO upsample authored visibility maps", &error);
            REQUIRE(command);
            REQUIRE(full_map->upload(*command, 0, 0, {}, full.data(), width * 2, &error));
            REQUIRE(half_map->upload(*command, 0, 0, {}, half.data(), half_width * 2, &error));
            REQUIRE(command->commitAndWait(&error));
        }

        ALMetalWorldBaseLightingScene baseScene(bool half)
        {
            ALMetalWorldBaseLightingScene scene;
            scene.gbuffer = gbuffer.get(); scene.light_map = full_map.get();
            scene.separate_ssao = half ? half_map.get() : nullptr;
            scene.legacy_environment = environment.get(); scene.hdr = true;
            scene.constants.environment_config[0] = 1;
            scene.constants.config[0] = reverse;
            scene.constants.config[3] = 1;
            scene.constants.surface[1] = high_normal;
            scene.constants.light_direction[2] = 1.f;
            for (unsigned channel = 0; channel < 3; ++channel)
                scene.constants.atmos_amblit[channel] = 1.f;
            scene.constants.lighting[1] = 1.f;
            scene.constants.lighting[3] = 1.f;
            // Perspective camera with near=1, far=100. Complementary device
            // depths reconstruct the same view positions for both Z modes.
            scene.constants.inverse_projection[0] = scene.constants.inverse_projection[5] = 1.f;
            scene.constants.inverse_projection[14] = -1.f;
            scene.constants.inverse_projection[11] = reverse ? .99f : -.495f;
            scene.constants.inverse_projection[15] = reverse ? .01f : .505f;
            return scene;
        }

        std::vector<std::uint16_t> render(bool half)
        {
            const auto scene = baseScene(half);
            auto output = renderer.renderBaseLighting(scene, &error);
            INFO(error); REQUIRE(output);
            std::vector<std::uint16_t> result(width * height * 4);
            REQUIRE(output->colorTexture(0)->readback(device, 0, 0, {},
                result.data(), width * 8, &error));
            return result;
        }
    };
}

TEST_CASE("almetal: half SSAO BASE reconstruction preserves flat surfaces and rejects depth-edge bleed",
          "[almetal][half-ssao-upsample]")
{
    @autoreleasepool
    {
        std::string error;
        auto device = ALMetalDevice::create(&error); INFO(error); REQUIRE(device);
        auto loaded = ALMetalShaderLibrary::loadFile(*device, AL_METAL_BUILTIN_LIBRARY_PATH, &error);
        INFO(error); REQUIRE(loaded);
        std::shared_ptr<const ALMetalShaderLibrary> library(std::move(loaded));
        auto renderer = ALMetalWorldGBufferRenderer::create(*device, 1, library, &error);
        INFO(error); REQUIRE(renderer);
        for (const bool reverse : {false, true}) for (const bool high_normal : {false, true})
        for (const bool pbr : {false, true})
        for (const auto extent : {std::array<unsigned, 2>{8, 6}, std::array<unsigned, 2>{7, 5}})
        {
            CAPTURE(reverse, high_normal, pbr, extent[0], extent[1]);
            SSAOUpsampleInputs input(*device, *renderer, extent[0], extent[1], reverse, high_normal, pbr);
            for (const std::uint8_t value : {std::uint8_t{0}, std::uint8_t{64}, std::uint8_t{255}})
            {
                CAPTURE(value);
                input.guides(false, false); input.maps(false, false, value);
                const auto full = input.render(false);
                CHECK(input.render(true) == full);
                CHECK(input.render(false) == full);
                for (const auto sample : full) CHECK((sample & 0x7c00u) != 0x7c00u);
                if (value == 255) CHECK(halfValue(full[0]) > .1f);
            }
            for (const bool vertical : {false, true})
            {
                CAPTURE(vertical);
                input.guides(true, vertical); input.maps(true, vertical);
                const auto full = input.render(false);
                const auto reduced = input.render(true);
                // Surface-constant AO is unchanged at both sides and right
                // beside the depth discontinuity. Plain bilinear upsampling
                // necessarily mixes these authored 0/1 surfaces at the edge.
                CHECK(reduced == full);
                CHECK(input.render(false) == full);
                const unsigned boundary = (vertical ? input.height : input.width) / 2;
                const unsigned before = vertical ? (boundary - 1) * input.width : boundary - 1;
                const unsigned after = vertical ? boundary * input.width : boundary;
                CHECK(halfValue(full[before * 4]) == 0.f);
                CHECK(halfValue(full[after * 4]) > .1f);

                input.guides(true, vertical, true);
                const auto sky_full = input.render(false);
                CHECK(input.render(true) == sky_full);
                CHECK(input.render(false) == sky_full);
            }

            input.guides(false, false);
            input.maps(false, false, input.width == 8 ? 63 : 126);
            const auto linear_reference = input.render(false);
            input.maps(true, false, 252);
            const auto interpolated = input.render(true);
            // With equal guide depths the edge-aware result must retain
            // ordinary linear reconstruction, rather than always selecting
            // one nearest AO texel. These two centres are known quarter/half
            // points between authored RG8 values0 and252: the expected AO is
            // exactly63/255 or126/255. Evaluate that AO through Full itself;
            // PBR's multibounce response is deliberately not assumed linear.
            const unsigned probe = (input.height / 2 * input.width + 3) * 4;
            for (unsigned channel = 0; channel < 4; ++channel)
                CHECK(interpolated[probe + channel] == linear_reference[probe + channel]);
            CHECK(halfValue(interpolated[probe]) > .01f);

            for (const bool sky_background : {false, true})
            {
                CAPTURE(sky_background);
                const unsigned column = input.thinSurface(sky_background);
                input.maps(false, false, 255); input.halfConstant(0);
                const auto full = input.render(false);
                const auto reduced = input.render(true);
                for (unsigned row = 0; row < input.height; ++row)
                    for (unsigned channel = 0; channel < 4; ++channel)
                    {
                        const unsigned pixel = (row * input.width + column) * 4 + channel;
                        // No guide represents this thin foreground. Keep it
                        // unoccluded instead of borrowing the background AO.
                        CHECK(reduced[pixel] == full[pixel]);
                    }
                CHECK(halfValue(reduced[column * 4]) > .1f);
                CHECK(input.render(false) == full);
            }

            const auto full_control = input.render(false);
            auto invalid = input.baseScene(true);
            invalid.separate_ssao = input.full_map.get();
            // An explicit reduced attachment must really have reduced size.
            // Full binds the original map internally through the null API;
            // an incompatible optional attachment is rejected before encode.
            CHECK_FALSE(renderer->renderBaseLighting(invalid, &input.error));
            CHECK(input.error.find("incompatible") != std::string::npos);
            input.error.clear();
            CHECK(input.render(false) == full_control);
        }
        device->waitUntilIdle();
    }
}

#include "almetal_probe_lighting_fusion_test.inl"
#include "almetal_empty_light_pass_native.inl"
