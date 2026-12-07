/**
 * @file almetal_spatial_hdr_test.mm
 * @brief Normalized linear HDR scaling, vendor control and open quality oracle.
 * SPDX-License-Identifier: LGPL-2.1-only
 */
#include "almetalspatialscaler.h"
#import <Metal/Metal.h>
#import <MetalFX/MetalFX.h>
#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <limits>
#include <vector>

namespace
{
using Pixel = std::array<float, 4>;
using HalfPixel = std::array<std::uint16_t, 4>;
// Matches the display post/presentation boundary. It is a fixed unit change,
// never a function of display headroom, camera exposure, or the observed peak.
constexpr float display_linear_scale = 64.f;

Pixel normalizedDisplay(Pixel physical)
{
    for (unsigned c = 0; c < 3; ++c) physical[c] /= display_linear_scale;
    return physical; // MetalFX does not own the source alpha contract.
}

float widen(std::uint16_t bits)
{
    __fp16 value;
    std::memcpy(&value, &bits, sizeof(value));
    return static_cast<float>(value);
}

struct Fixture
{
    std::string error;
    std::unique_ptr<ALMetalDevice> device;
    std::unique_ptr<ALMetalSpatialScaler> scaler;

    Fixture()
    {
        const char* api = std::getenv("MTL_DEBUG_LAYER");
        const char* shader = std::getenv("MTL_SHADER_VALIDATION");
        REQUIRE(api);
        REQUIRE(shader);
        REQUIRE(std::string(api) == "1");
        REQUIRE(std::string(shader) == "1");
        device = ALMetalDevice::create(&error, ALMetalResourcePlanMode::enabled);
        INFO(error); REQUIRE(device);
        REQUIRE(ALMetalSpatialScaler::supported(*device));
        scaler = ALMetalSpatialScaler::create(*device, &error);
        INFO(error); REQUIRE(scaler);
    }

    static ALMetalSpatialScalerDescriptor descriptor(bool linear = true, bool odd = false)
    {
        ALMetalSpatialScalerDescriptor result;
        result.input_width = odd ? 37 : 48;
        result.input_height = odd ? 29 : 36;
        result.output_width = odd ? 55 : 64;
        result.output_height = odd ? 43 : 48;
        result.color_mode = linear ? ALMetalSpatialScalerColorMode::linear
                                   : ALMetalSpatialScalerColorMode::perceptual;
        return result;
    }

    std::unique_ptr<ALMetalTexture> texture(const ALMetalSpatialScalerDescriptor& desc,
        bool output, ALMetalStorageMode storage = ALMetalStorageMode::private_gpu)
    {
        ALMetalSpatialScalerRequirements usage;
        REQUIRE(scaler->prepare(desc, usage, &error)); INFO(error);
        ALMetalTextureDescriptor td;
        td.width = output ? desc.output_width : desc.input_width;
        td.height = output ? desc.output_height : desc.input_height;
        td.format = output ? desc.output_format : desc.input_format;
        td.usage = (output ? usage.output_usage : usage.input_usage) |
            ALMetalTextureUsage::shader_read;
        td.storage = storage;
        auto value = ALMetalTexture::create(*device, td, &error);
        INFO(error); REQUIRE(value);
        return value;
    }

    void upload(ALMetalCommandBuffer& command, ALMetalTexture& texture,
                const std::vector<Pixel>& values)
    {
        REQUIRE(values.size() == std::size_t(texture.width()) * texture.height());
        std::vector<std::array<__fp16, 4>> pixels(values.size());
        for (std::size_t p = 0; p < values.size(); ++p)
            for (unsigned c = 0; c < 4; ++c) pixels[p][c] = values[p][c];
        REQUIRE(texture.upload(command, 0, 0, {}, pixels.data(),
            std::size_t(texture.width()) * 8, &error));
        INFO(error);
    }

    std::vector<HalfPixel> read(const ALMetalTexture& texture)
    {
        REQUIRE(texture.descriptor().format == ALMetalPixelFormat::rgba16_float);
        std::vector<HalfPixel> pixels(std::size_t(texture.width()) * texture.height());
        REQUIRE(texture.readback(*device, 0, 0, {}, pixels.data(),
            std::size_t(texture.width()) * 8, &error));
        INFO(error);
        return pixels;
    }

    id<MTLFXSpatialScaler> reference(const ALMetalSpatialScalerDescriptor& desc)
    {
        auto native = [MTLFXSpatialScalerDescriptor new];
        native.inputWidth = desc.input_width; native.inputHeight = desc.input_height;
        native.outputWidth = desc.output_width; native.outputHeight = desc.output_height;
        native.colorTextureFormat = MTLPixelFormatRGBA16Float;
        native.outputTextureFormat = MTLPixelFormatRGBA16Float;
        native.colorProcessingMode = desc.color_mode == ALMetalSpatialScalerColorMode::linear
            ? MTLFXSpatialScalerColorProcessingModeLinear
            : MTLFXSpatialScalerColorProcessingModePerceptual;
        auto effect = [native newSpatialScalerWithDevice:(__bridge id<MTLDevice>)device->nativeHandle()];
        REQUIRE(effect != nil);
        REQUIRE(effect.colorProcessingMode == native.colorProcessingMode);
        return effect;
    }

    void encodeReference(ALMetalCommandBuffer& command,
        id<MTLFXSpatialScaler> reference, const ALMetalSpatialScalerDescriptor& desc,
        const ALMetalTexture& input, const ALMetalTexture& output)
    {
        namespace RP = ALMetalResourcePlanning;
        std::uint64_t pass = 0;
        REQUIRE(command.beginResourcePass(RP::Pass::render, pass, &error));
        REQUIRE(command.useResource(input.resourceView(), RP::Access::read, &error));
        REQUIRE(command.useResource(output.resourceView(), RP::Access::write, &error));
        reference.colorTexture = (__bridge id<MTLTexture>)input.nativeHandle();
        reference.outputTexture = (__bridge id<MTLTexture>)output.nativeHandle();
        reference.inputContentWidth = desc.input_width;
        reference.inputContentHeight = desc.input_height;
        auto native = (__bridge id<MTLCommandBuffer>)command.nativeHandleForDeclaredResources();
        REQUIRE(native != nil);
        [reference encodeToCommandBuffer:native];
        REQUIRE(command.endResourcePass(pass, &error));
    }

    static void reportAlpha(const std::vector<HalfPixel>& pixels, float input_alpha)
    {
        unsigned preserved = 0, one = 0, finite = 0;
        for (const auto& pixel : pixels)
        {
            const auto alpha = widen(pixel[3]);
            preserved += alpha == input_alpha;
            one += alpha == 1.f;
            finite += std::isfinite(alpha);
        }
        // Observation only: this API processes RGB and has no alpha guarantee.
        std::cout << "Spatial alpha observation: pixels=" << pixels.size()
                  << ", matches_constant_input=" << preserved
                  << ", opaque=" << one << ", finite=" << finite
                  << "; caller must own glow/coverage/final-alpha policy\n";
    }
};
}

TEST_CASE("Spatial linear and perceptual descriptors remain distinct cached color contracts",
          "[metal][spatial-hdr][spatial-hdr-key]")
{
    Fixture f;
    auto sdr = Fixture::descriptor(false);
    auto linear = Fixture::descriptor(true);
    CHECK(sdr.color_mode == ALMetalSpatialScalerDescriptor{}.color_mode);
    ALMetalSpatialScalerRequirements sdr_usage, linear_usage;
    REQUIRE(f.scaler->prepare(sdr, sdr_usage, &f.error)); INFO(f.error);
    REQUIRE(f.scaler->prepare(linear, linear_usage, &f.error)); INFO(f.error);
    CHECK(f.scaler->stats().creation_attempts == 2);
    CHECK(f.scaler->stats().creation_successes == 2);
    for (unsigned i = 0; i < 8; ++i)
    {
        REQUIRE(f.scaler->prepare(sdr, sdr_usage, &f.error));
        REQUIRE(f.scaler->prepare(linear, linear_usage, &f.error));
    }
    CHECK(f.scaler->stats().creation_attempts == 2);
    CHECK(f.scaler->stats().cached_entries == 2);
    CHECK(linear_usage.output_storage == ALMetalStorageMode::private_gpu);
    CHECK(linear_usage.native_input_usage != 0);
    CHECK(linear_usage.native_output_usage != 0);
    auto normalized = linear;
    normalized.output_format = ALMetalPixelFormat::bgra8_unorm;
    REQUIRE_FALSE(f.scaler->prepare(normalized, linear_usage, &f.error));
    CHECK(f.scaler->lastFailure() == ALMetalSpatialScalerFailure::unsupported_format);
    REQUIRE_FALSE(f.scaler->prepare(normalized, linear_usage, &f.error));
    CHECK(f.scaler->stats().creation_attempts == 2);
    auto unknown = linear;
    unknown.color_mode = static_cast<ALMetalSpatialScalerColorMode>(99);
    REQUIRE_FALSE(f.scaler->prepare(unknown, linear_usage, &f.error));
    CHECK(f.scaler->lastFailure() == ALMetalSpatialScalerFailure::invalid_descriptor);
    REQUIRE(f.scaler->prepare(sdr, sdr_usage, &f.error));
    CHECK(f.scaler->stats().creation_attempts == 2);
}

TEST_CASE("Spatial wrapper matches explicit vendor Linear without changing perceptual encoding",
          "[metal][spatial-hdr][spatial-hdr-vendor]")
{
    Fixture f;
    for (const auto mode : {ALMetalSpatialScalerColorMode::linear,
                           ALMetalSpatialScalerColorMode::perceptual})
        for (const bool odd : {false, true})
        {
            const bool linear = mode == ALMetalSpatialScalerColorMode::linear;
            const auto desc = Fixture::descriptor(linear, odd);
            CAPTURE(linear, odd);
            auto input = f.texture(desc, false);
            auto output = f.texture(desc, true);
            auto expected = f.texture(desc, true);
            auto control = f.reference(desc);
            std::vector<Pixel> values(std::size_t(desc.input_width) * desc.input_height);
            for (unsigned y = 0; y < desc.input_height; ++y)
                for (unsigned x = 0; x < desc.input_width; ++x)
                {
                    const float t = float(x) / float(desc.input_width - 1);
                    const float v = float(y) / float(desc.input_height - 1);
                    values[std::size_t(y) * desc.input_width + x] = linear
                        ? normalizedDisplay(Pixel{.0625f + 15.9375f * t, .125f + 7.875f * v,
                                (x / 4) % 2 ? 6.f : .18f, .375f})
                        : Pixel{.125f + .75f * t, .0625f + .75f * v,
                                (x / 4) % 2 ? .75f : .18f, .375f};
                }
            auto command = f.device->makeCommandBuffer("Spatial explicit color-mode comparison", &f.error);
            REQUIRE(command);
            f.upload(*command, *input, values);
            const std::vector<Pixel> initial(std::size_t(desc.output_width) * desc.output_height,
                Pixel{-1.f, -1.f, -1.f, .125f});
            f.upload(*command, *output, initial);
            f.upload(*command, *expected, initial);
            const auto before = ALMetalDevice::committedCommandBufferCount();
            REQUIRE(f.scaler->encode(*command, desc, *input, *output, &f.error)); INFO(f.error);
            CHECK(ALMetalDevice::committedCommandBufferCount() == before);
            f.encodeReference(*command, control, desc, *input, *expected);
            REQUIRE(command->commitAndWait(&f.error)); INFO(f.error);
            REQUIRE(command->status() == ALMetalCommandStatus::completed);
            const auto actual = f.read(*output), vendor = f.read(*expected);
            REQUIRE(actual.size() == vendor.size());
            unsigned extended = 0;
            for (std::size_t p = 0; p < actual.size(); ++p)
                for (unsigned c = 0; c < 3; ++c)
                {
                    CAPTURE(p, c);
                    CHECK(actual[p][c] == vendor[p][c]);
                    CHECK(std::isfinite(widen(actual[p][c])));
                    CHECK(widen(actual[p][c]) >= 0.f);
                    extended += widen(actual[p][c]) * display_linear_scale > 1.f;
                }
            if (linear) CHECK(extended != 0);
            Fixture::reportAlpha(actual, .375f);
        }
    CHECK(f.scaler->stats().creation_attempts == 4);
    CHECK(f.scaler->stats().encoded_calls == 4);
}

TEST_CASE("Spatial fixed64 Linear retains the original strict HDR constant quality criterion",
          "[metal][spatial-hdr][spatial-hdr-constant]")
{
    Fixture f;
    const auto desc = Fixture::descriptor();
    for (const Pixel color : {Pixel{0, 0, 0, .375f}, {.18f, .18f, .18f, .375f},
                             {1, 1, 1, .375f}, {8, 8, 8, .375f}, {64, 64, 64, .375f},
                             {8, 0, 0, .375f}, {0, 6, 0, .375f}, {0, 0, 4, .375f}})
    {
        CAPTURE(color[0], color[1], color[2]);
        auto input = f.texture(desc, false), output = f.texture(desc, true);
        auto command = f.device->makeCommandBuffer("Spatial normalized linear display constant", &f.error);
        REQUIRE(command);
        f.upload(*command, *input,
            std::vector<Pixel>(std::size_t(desc.input_width) * desc.input_height,
                normalizedDisplay(color)));
        f.upload(*command, *output,
            std::vector<Pixel>(std::size_t(desc.output_width) * desc.output_height,
                Pixel{-1.f, -1.f, -1.f, .125f}));
        REQUIRE(f.scaler->encode(*command, desc, *input, *output, &f.error)); INFO(f.error);
        REQUIRE(command->commitAndWait(&f.error)); INFO(f.error);
        const auto actual = f.read(*output);
        for (const auto& pixel : actual)
            for (unsigned c = 0; c < 3; ++c)
            {
                const float value = widen(pixel[c]) * display_linear_scale;
                CHECK(std::isfinite(value));
                // PPD800 remains open: direct vendor Linear also misses this
                // unchanged 0.4%/0.004 physical-RGB criterion on this host.
                // API parity does not qualify numerical quality. Do not hide
                // this failure, skip it, or loosen it to make the suite green.
                CHECK(std::abs(value - color[c]) <= std::max(.004f, color[c] * .004f));
                if (color[c] > 1.f) CHECK(value > 1.f);
            }
        Fixture::reportAlpha(actual, .375f);
    }
    CHECK(f.scaler->stats().creation_attempts == 1);
    CHECK(f.scaler->stats().encoded_calls == 8);
}

TEST_CASE("Spatial linear rejects nonfloat storage and shared output before encoding",
          "[metal][spatial-hdr][spatial-hdr-preflight]")
{
    Fixture f;
    auto desc = Fixture::descriptor();
    ALMetalSpatialScalerRequirements usage;
    auto invalid = desc;
    invalid.input_format = ALMetalPixelFormat::rgb10a2_unorm;
    REQUIRE_FALSE(f.scaler->prepare(invalid, usage, &f.error));
    CHECK(f.scaler->lastFailure() == ALMetalSpatialScalerFailure::unsupported_format);
    CHECK(f.scaler->stats().creation_attempts == 0);
    auto input = f.texture(desc, false);
    auto shared = f.texture(desc, true, ALMetalStorageMode::shared);
    auto command = f.device->makeCommandBuffer("Spatial HDR rejected shared output", &f.error);
    REQUIRE(command);
    REQUIRE_FALSE(f.scaler->encode(*command, desc, *input, *shared, &f.error));
    CHECK(f.scaler->lastFailure() == ALMetalSpatialScalerFailure::incompatible_texture);
    CHECK(f.scaler->stats().encoded_calls == 0);
    // On any encode failure the caller abandons this whole command; do not
    // replay another mode over a potentially started vendor prefix.
}
