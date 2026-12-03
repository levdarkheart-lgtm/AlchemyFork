/**
 * @file almetal_texture_estimate_test.mm
 * @brief Allocation accounting across immutable texture creation paths.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#include "../almetaldevice.h"
#include "../almetalresource.h"
#import <Foundation/Foundation.h>
#import <IOSurface/IOSurface.h>
#include <catch2/catch_test_macros.hpp>
#include <array>

TEST_CASE("almetal: texture estimates preserve mip blocks, slices and samples PPD767",
          "[almetal][texture-estimate][ppd767]")
{
    @autoreleasepool
    {
        std::string error;
        auto device = ALMetalDevice::create(&error); INFO(error); REQUIRE(device);
        using Format = ALMetalPixelFormat;
        using Type = ALMetalTextureType;
        struct Case
        {
            Format format;
            Type type;
            std::uint32_t width, height, mips, slices, samples;
            std::uint64_t expected;
        };
        // Independent expected totals include incomplete BC edge blocks and
        // the one-block tail of each compressed mip chain.
        const Case cases[] = {
            {Format::rgba8_unorm, Type::texture_2d, 7,5,3,1,1,168},
            {Format::rgba8_unorm_srgb, Type::texture_2d, 7,5,3,1,1,168},
            {Format::bgra8_unorm, Type::texture_2d, 13,9,4,1,1,592},
            {Format::bc1_rgba, Type::texture_2d, 13,9,4,1,1,128},
            {Format::bc3_rgba_srgb, Type::texture_2d, 13,9,4,1,1,256},
            {Format::rg16_float, Type::texture_2d, 7,5,3,1,1,168},
            {Format::rgba16_float, Type::texture_2d, 7,5,3,1,1,336},
            {Format::rgba32_float, Type::texture_2d, 7,5,3,1,1,672},
            {Format::depth32_float_stencil8, Type::texture_2d, 7,5,1,1,1,280},
            {Format::rgba8_unorm, Type::texture_2d_array, 7,5,3,3,1,504},
            {Format::rgba8_unorm, Type::texture_cube, 8,8,4,1,1,2040},
            {Format::rgba8_unorm, Type::texture_cube_array, 8,8,4,2,1,4080},
            {Format::rgba8_unorm, Type::texture_2d_multisample, 7,5,1,1,4,560},
        };
        for (const auto& test : cases)
        {
            CAPTURE(test.width, test.height, test.mips, test.slices, test.samples, test.expected);
            ALMetalTextureDescriptor descriptor;
            descriptor.type = test.type; descriptor.format = test.format;
            descriptor.width = test.width; descriptor.height = test.height;
            descriptor.mipmap_level_count = test.mips; descriptor.array_length = test.slices;
            descriptor.sample_count = test.samples;
            descriptor.label = "PPD767 immutable accounting";
            if (test.type == Type::texture_2d_multisample)
                descriptor.usage = ALMetalTextureUsage::render_target;
            auto texture = ALMetalTexture::create(*device, descriptor, &error);
            INFO(error); REQUIRE(texture);
            CHECK(texture->estimatedAllocationBytes() == test.expected);
            descriptor.width = 1; descriptor.mipmap_level_count = 1;
            CHECK(texture->width() == test.width);
            texture->setLabel("PPD767 renamed accounting");
            CHECK(texture->estimatedAllocationBytes() == test.expected);
            auto alias = ALMetalTexture::retainSharedBacking(*texture, &error);
            INFO(error); REQUIRE(alias);
            CHECK(alias->nativeHandle() == texture->nativeHandle());
            CHECK(alias->estimatedAllocationBytes() == test.expected);
            texture.reset();
            CHECK(alias->estimatedAllocationBytes() == test.expected);
        }
    }
}

TEST_CASE("almetal: uploads and padded IOSurface imports preserve texture estimates PPD767",
          "[almetal][texture-estimate][ppd767]")
{
    @autoreleasepool
    {
        std::string error;
        auto device = ALMetalDevice::create(&error); INFO(error); REQUIRE(device);
        ALMetalTextureDescriptor descriptor;
        descriptor.width = 7; descriptor.height = 5; descriptor.mipmap_level_count = 3;
        auto texture = ALMetalTexture::create(*device, descriptor, &error); REQUIRE(texture);
        std::array<std::uint8_t, 7*5*4> pixels{};
        pixels.fill(73);
        auto command = device->makeCommandBuffer("PPD767 upload", &error); REQUIRE(command);
        REQUIRE(texture->upload(*command, 0, 0, {}, pixels.data(), 7*4, &error));
        REQUIRE(texture->generateMipmaps(*command, &error));
        REQUIRE(command->commitAndWait(&error));
        CHECK(texture->estimatedAllocationBytes() == 168);
        std::array<std::uint8_t, 7*5*4> observed{};
        REQUIRE(texture->readback(*device, 0, 0, {}, observed.data(), 7*4, &error));
        CHECK(observed == pixels);

        const std::size_t row = IOSurfaceAlignProperty(kIOSurfaceBytesPerRow, 7*4);
        NSDictionary* properties = @{
            (__bridge NSString*)kIOSurfaceWidth: @7,
            (__bridge NSString*)kIOSurfaceHeight: @5,
            (__bridge NSString*)kIOSurfaceBytesPerElement: @4,
            (__bridge NSString*)kIOSurfaceBytesPerRow: @(row),
            (__bridge NSString*)kIOSurfaceAllocSize: @(row*5),
            (__bridge NSString*)kIOSurfacePixelFormat: @(0x42475241u)
        };
        IOSurfaceRef surface = IOSurfaceCreate((__bridge CFDictionaryRef)properties);
        REQUIRE(surface);
        ALMetalTextureDescriptor imported_descriptor;
        imported_descriptor.width = 7; imported_descriptor.height = 5;
        imported_descriptor.format = ALMetalPixelFormat::bgra8_unorm;
        imported_descriptor.storage = ALMetalStorageMode::shared;
        auto imported = ALMetalTexture::createFromIOSurface(*device, surface, 0,
                                                           imported_descriptor, &error);
        CFRelease(surface);
        INFO(error); REQUIRE(imported);
        // This is the established tight descriptor estimate, not the padded
        // IOSurface allocation size or measured physical GPU memory.
        CHECK(imported->estimatedAllocationBytes() == 140);
        imported->setLabel("PPD767 renamed import");
        CHECK(imported->estimatedAllocationBytes() == 140);
    }
}
