/**
 * @file almetal_encoder_cache_test.mm
 * @brief Real-device regressions for encoder-local native state caching.
 *
 * $LicenseInfo:firstyear=2026&license=viewerlgpl$
 * Alchemy Viewer Source Code
 * Copyright (C) 2026, Alchemy Viewer Project
 * $/LicenseInfo$
 */

#include "../almetaldevice.h"
#include "../almetalpipeline.h"
#include "../almetalresource.h"

#include <catch2/catch_test_macros.hpp>
#import <Foundation/Foundation.h>
#import <IOSurface/IOSurface.h>
#import <Metal/Metal.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <string>

namespace
{
    const char* cacheTestSource = R"metal(
#include <metal_stdlib>
using namespace metal;
struct CacheVertex { float4 position [[position]]; float4 value; };
vertex CacheVertex cache_vertex(uint id [[vertex_id]],
    constant float4& value [[buffer(0)]])
{
    const float2 points[3] = {float2(-1,-1), float2(3,-1), float2(-1,3)};
    return {float4(points[id], 0.5f, 1.f), value};
}

fragment float4 cache_color(CacheVertex in [[stage_in]],
    constant float4& color [[buffer(0)]]) { return in.value * color; }
fragment float4 cache_inverse(CacheVertex in [[stage_in]],
    constant float4& color [[buffer(0)]]) { return 1.f - in.value * color; }
[[patch(quad, 4)]]
vertex CacheVertex cache_patch(float2 uv [[position_in_patch]])
{
    return {float4(uv * 2.f - 1.f, 0.5f, 1.f), float4(1.f)};
}
)metal";

    std::unique_ptr<ALMetalRenderPipeline> cachePipeline(
        const ALMetalDevice& device, const ALMetalShaderLibrary& library,
        const char* vertex, const char* fragment, bool tessellated,
        std::string& error)
    {
        ALMetalRenderPipelineDescriptor descriptor;
        descriptor.library = &library;
        descriptor.vertex_function = vertex;
        descriptor.fragment_function = fragment;
        descriptor.label = std::string("Encoder cache ") + vertex + "/" + fragment;
        descriptor.colors[0].format = ALMetalPixelFormat::rgba8_unorm;
        descriptor.tessellation.enabled = tessellated;
        descriptor.tessellation.maximum_factor = tessellated ? 4 : 1;
        return ALMetalRenderPipeline::create(device, descriptor, &error);
    }
}

TEST_CASE("almetal: encoder caches preserve buffer bytes offsets and raster transitions",
          "[almetal][encoder-cache]")
{
    @autoreleasepool
    {
        std::string error;
        auto device = ALMetalDevice::create(&error);
        INFO(error);
        REQUIRE(device);
        auto library = ALMetalShaderLibrary::compileSource(
            *device, cacheTestSource, "Encoder cache regression", &error);
        INFO(error);
        REQUIRE(library);
        auto pipeline = cachePipeline(*device, *library,
            "cache_vertex", "cache_color", false, error);
        auto inverse = cachePipeline(*device, *library,
            "cache_vertex", "cache_inverse", false, error);
        REQUIRE(pipeline);
        REQUIRE(inverse);
        ALMetalDepthStencilDescriptor depth_descriptor;
        depth_descriptor.depth_compare = ALMetalCompareFunction::always;
        depth_descriptor.depth_write_enabled = false;
        depth_descriptor.label = "Encoder cache disabled depth state";
        auto depth = ALMetalDepthStencilState::create(*device, depth_descriptor, &error);
        REQUIRE(depth);

        ALMetalBufferDescriptor buffer_descriptor;
        buffer_descriptor.length = 512;
        buffer_descriptor.label = "Encoder cache argument values";
        auto vertex_values = ALMetalBuffer::create(*device, buffer_descriptor, &error);
        auto colors = ALMetalBuffer::create(*device, buffer_descriptor, &error);
        REQUIRE(vertex_values);
        REQUIRE(colors);
        const std::array<float, 4> one = {1.f, 1.f, 1.f, 1.f};
        const std::array<float, 4> half = {0.5f, 0.5f, 0.5f, 1.f};
        const std::array<float, 4> quarter = {0.25f, 0.25f, 0.25f, 1.f};
        const std::array<float, 4> red = {1.f, 0.f, 0.f, 1.f};
        const std::array<float, 4> green = {0.f, 1.f, 0.f, 1.f};
        const std::array<float, 4> blue = {0.f, 0.f, 1.f, 1.f};
        REQUIRE(vertex_values->write(0, one.data(), sizeof(one), &error));
        REQUIRE(vertex_values->write(256, quarter.data(), sizeof(quarter), &error));
        REQUIRE(colors->write(0, red.data(), sizeof(red), &error));
        REQUIRE(colors->write(256, blue.data(), sizeof(blue), &error));

        ALMetalRenderTargetDescriptor target_descriptor;
        target_descriptor.width = 16;
        target_descriptor.height = 4;
        target_descriptor.colors[0].format = ALMetalPixelFormat::rgba8_unorm;
        target_descriptor.label = "Encoder cache transition pixels";
        auto target = ALMetalRenderTarget::create(*device, target_descriptor, &error);
        REQUIRE(target);
        auto pass = target->makeRenderPass({}, &error);
        auto command = device->makeCommandBuffer("Encoder cache transitions", &error);
        REQUIRE(pass);
        REQUIRE(command);
        auto encoder = ALMetalRenderEncoder::begin(*command, *pass, "Cache pass", &error);
        REQUIRE(encoder);
        REQUIRE(encoder->setPipeline(*pipeline, &error));
        REQUIRE(encoder->setPipeline(*pipeline, &error));
        const ALMetalViewport viewport{0., 0., 16., 4., 0., 1.};
        REQUIRE(encoder->setViewport(viewport, &error));
        REQUIRE(encoder->setViewport(viewport, &error));
        REQUIRE(encoder->setCullMode(ALMetalCullMode::none, &error));
        REQUIRE(encoder->setCullMode(ALMetalCullMode::none, &error));
        REQUIRE(encoder->setTriangleFillMode(ALMetalTriangleFillMode::fill, &error));
        REQUIRE(encoder->setDepthStencilState(depth.get(), &error));
        REQUIRE(encoder->setDepthStencilState(depth.get(), &error));
        REQUIRE(encoder->setDepthBias(0.f, 0.f, 0.f, &error));
        REQUIRE(encoder->setDepthBias(0.f, 0.f, 0.f, &error));
        REQUIRE(encoder->setStencilReferenceValue(0, &error));
        REQUIRE(encoder->setStencilReferenceValue(0, &error));
        REQUIRE(encoder->setDepthClipMode(ALMetalDepthClipMode::clip, &error));
        REQUIRE(encoder->setDepthClipMode(ALMetalDepthClipMode::clamp, &error));
        REQUIRE(encoder->setDepthClipMode(ALMetalDepthClipMode::clip, &error));
        REQUIRE(encoder->setVisibilityResultMode(ALMetalVisibilityResultMode::disabled, 0, &error));
        REQUIRE(encoder->setVisibilityResultMode(ALMetalVisibilityResultMode::disabled, 0, &error));
        const auto draw_pixel = [&](std::uint32_t x, std::uint32_t y)
        {
            const ALMetalScissorRect scissor{x, y, 1, 1};
            REQUIRE(encoder->setScissor(scissor, &error));
            REQUIRE(encoder->setScissor(scissor, &error));
            REQUIRE(encoder->draw(ALMetalPrimitiveType::triangle, 0, 3, 1, &error));
        };
        REQUIRE(encoder->setVertexBuffer(0, *vertex_values, 0, &error));
        REQUIRE(encoder->setFragmentBuffer(0, *colors, 0, &error));
        draw_pixel(0, 0);
        REQUIRE(encoder->setVertexBytes(0, half.data(), sizeof(half), &error));
        draw_pixel(1, 0);
        // Rebinding the same pre-bytes buffer must enter Metal again.
        REQUIRE(encoder->setVertexBuffer(0, *vertex_values, 0, &error));
        draw_pixel(2, 0);
        REQUIRE(encoder->setVertexBuffer(0, *vertex_values, 256, &error));
        draw_pixel(3, 0);
        REQUIRE(encoder->setVertexBuffer(0, *vertex_values, 0, &error));
        REQUIRE(encoder->setVertexBuffer(0, *vertex_values, 0, &error));
        draw_pixel(4, 0);
        REQUIRE(encoder->setFragmentBytes(0, green.data(), sizeof(green), &error));
        draw_pixel(5, 0);
        REQUIRE(encoder->setFragmentBuffer(0, *colors, 0, &error));
        REQUIRE(encoder->setFragmentBuffer(0, *colors, 0, &error));
        draw_pixel(6, 0);
        REQUIRE(encoder->setFragmentBuffer(0, *colors, 256, &error));
        draw_pixel(7, 0);
        REQUIRE(encoder->setFragmentBuffer(0, *colors, 0, &error));
        REQUIRE(encoder->setPipeline(*inverse, &error));
        draw_pixel(8, 0);
        REQUIRE(encoder->setPipeline(*pipeline, &error));
        draw_pixel(9, 0);

        // Invalid setters must still fail on a cache hit, leaving the last
        // successfully issued state in place.
        CHECK_FALSE(encoder->setVertexBuffer(0, *vertex_values, 512, &error));
        CHECK_FALSE(encoder->setFragmentBuffer(31, *colors, 0, &error));
        CHECK_FALSE(encoder->setVertexBytes(0, one.data(), 0, &error));
        CHECK_FALSE(encoder->setScissor({0, 0, 0, 1}, &error));
        draw_pixel(10, 0);

        REQUIRE(encoder->setFrontFacingWinding(ALMetalWinding::counter_clockwise, &error));
        REQUIRE(encoder->setCullMode(ALMetalCullMode::front, &error));
        draw_pixel(11, 0);
        REQUIRE(encoder->setCullMode(ALMetalCullMode::back, &error));
        draw_pixel(12, 0);
        REQUIRE(encoder->setFrontFacingWinding(ALMetalWinding::clockwise, &error));
        draw_pixel(13, 0);
        REQUIRE(encoder->setCullMode(ALMetalCullMode::none, &error));
        REQUIRE(encoder->setTriangleFillMode(ALMetalTriangleFillMode::lines, &error));
        draw_pixel(14, 0);
        REQUIRE(encoder->setTriangleFillMode(ALMetalTriangleFillMode::fill, &error));
        draw_pixel(15, 0);
        REQUIRE(encoder->end(&error));
        CHECK_FALSE(encoder->setPipeline(*pipeline, &error));
        CHECK_FALSE(encoder->setVertexBuffer(0, *vertex_values, 0, &error));

        ALMetalRenderPassConfig load;
        load.colors[0].load = ALMetalLoadAction::load;
        auto next_pass = target->makeRenderPass(load, &error);
        REQUIRE(next_pass);
        auto next = ALMetalRenderEncoder::begin(*command, *next_pass, "New cache scope", &error);
        REQUIRE(next);
        CHECK_FALSE(next->draw(ALMetalPrimitiveType::triangle, 0, 3, 1, &error));
        REQUIRE(next->setPipeline(*pipeline, &error));
        REQUIRE(next->setVertexBuffer(0, *vertex_values, 0, &error));
        REQUIRE(next->setFragmentBuffer(0, *colors, 0, &error));
        REQUIRE(next->setViewport(viewport, &error));
        REQUIRE(next->setScissor({0, 1, 1, 1}, &error));
        REQUIRE(next->setCullMode(ALMetalCullMode::none, &error));
        REQUIRE(next->draw(ALMetalPrimitiveType::triangle, 0, 3, 1, &error));
        REQUIRE(next->end(&error));
        REQUIRE(command->commitAndWait(&error));
        INFO(error);
        std::array<std::uint8_t, 16 * 4 * 4> pixels{};
        REQUIRE(target->colorTexture(0)->readback(
            *device, 0, 0, {}, pixels.data(), 16 * 4, &error));
        const auto pixel = [&](unsigned x, unsigned y, unsigned channel)
        { return pixels[(y * 16 + x) * 4 + channel]; };
        for (unsigned x : {0u, 2u, 4u, 6u, 9u, 10u, 15u})
        {
            CHECK(pixel(x, 0, 0) == 255);
            CHECK(pixel(x, 0, 1) == 0);
            CHECK(pixel(x, 0, 2) == 0);
        }
        CHECK(std::abs(int(pixel(1, 0, 0)) - 128) <= 1);
        CHECK(std::abs(int(pixel(3, 0, 0)) - 64) <= 1);
        CHECK(pixel(5, 0, 1) == 255);
        CHECK(pixel(7, 0, 2) == 255);
        CHECK(pixel(8, 0, 0) == 0);
        CHECK(pixel(8, 0, 1) == 255);
        CHECK(pixel(8, 0, 2) == 255);
        CHECK(int(pixel(11, 0, 0)) + int(pixel(12, 0, 0)) == 255);
        CHECK(pixel(11, 0, 0) == pixel(13, 0, 0));
        CHECK(pixel(14, 0, 0) == 0);
        CHECK(pixel(0, 1, 0) == 255);
    }
}

TEST_CASE("almetal: repeated pipelines retain tessellation factor preconditions",
          "[almetal][encoder-cache]")
{
    @autoreleasepool
    {
        std::string error;
        auto device = ALMetalDevice::create(&error);
        REQUIRE(device);
        auto library = ALMetalShaderLibrary::compileSource(
            *device, cacheTestSource, "Tessellation cache regression", &error);
        REQUIRE(library);
        auto patch = cachePipeline(*device, *library, "cache_patch", "cache_color", true, error);
        auto plain = cachePipeline(*device, *library, "cache_vertex", "cache_color", false, error);
        INFO(error);
        REQUIRE(patch);
        REQUIRE(plain);
        ALMetalRenderTargetDescriptor descriptor;
        descriptor.width = descriptor.height = 8;
        descriptor.colors[0].format = ALMetalPixelFormat::rgba8_unorm;
        descriptor.label = "Encoder cache tessellation pixels";
        auto target = ALMetalRenderTarget::create(*device, descriptor, &error);
        REQUIRE(target);
        auto pass = target->makeRenderPass({}, &error);
        auto command = device->makeCommandBuffer("Tessellation cache preconditions", &error);
        REQUIRE(pass);
        REQUIRE(command);
        auto encoder = ALMetalRenderEncoder::begin(*command, *pass, "Tessellation cache", &error);
        REQUIRE(encoder);
        ALMetalBufferDescriptor factors_descriptor;
        factors_descriptor.length = 256;
        factors_descriptor.label = "Encoder cache tessellation factors";
        auto factors = ALMetalBuffer::create(*device, factors_descriptor, &error);
        REQUIRE(factors);
        std::array<std::uint16_t, 6> factor_data;
        factor_data.fill(0x3c00); // Six half-precision factors set to one.
        REQUIRE(factors->write(0, factor_data.data(), sizeof(factor_data), &error));
        const std::array<float, 4> red = {1.f, 0.f, 0.f, 1.f};
        REQUIRE(encoder->setPipeline(*patch, &error));
        CHECK_FALSE(encoder->drawPatches(4, 0, 1, 1, 0, &error));
        REQUIRE(encoder->setTessellationFactorBuffer(*factors, 0, 0, &error));
        REQUIRE(encoder->setPipeline(*patch, &error));
        // The old wrapper resets this precondition at every setPipeline;
        // skipping the native duplicate must preserve that contract.
        CHECK_FALSE(encoder->drawPatches(4, 0, 1, 1, 0, &error));
        REQUIRE(encoder->setTessellationFactorBuffer(*factors, 0, 0, &error));
        REQUIRE(encoder->setFragmentBytes(0, red.data(), sizeof(red), &error));
        REQUIRE(encoder->setViewport({0., 0., 8., 8., 0., 1.}, &error));
        REQUIRE(encoder->setScissor({0, 0, 8, 8}, &error));
        REQUIRE(encoder->setCullMode(ALMetalCullMode::none, &error));
        REQUIRE(encoder->drawPatches(4, 0, 1, 1, 0, &error));
        REQUIRE(encoder->setPipeline(*plain, &error));
        CHECK_FALSE(encoder->setTessellationFactorBuffer(*factors, 0, 0, &error));
        CHECK_FALSE(encoder->drawPatches(4, 0, 1, 1, 0, &error));
        REQUIRE(encoder->setPipeline(*patch, &error));
        CHECK_FALSE(encoder->drawPatches(4, 0, 1, 1, 0, &error));
        REQUIRE(encoder->end(&error));
        REQUIRE(command->commitAndWait(&error));
        INFO(error);
        std::array<std::uint8_t, 8 * 8 * 4> pixels{};
        REQUIRE(target->colorTexture(0)->readback(
            *device, 0, 0, {}, pixels.data(), 8 * 4, &error));
        CHECK(pixels[(4 * 8 + 4) * 4] == 255);
    }
}

namespace buffer_owner_test
{
constexpr unsigned width = 16, height = 4;
using Pixels = std::array<std::uint8_t, width * height * 4>;
using Color = std::array<std::uint8_t, 4>;
constexpr Color red{255, 0, 0, 255}, green{0, 255, 0, 255};

void checkOwner(const ALMetalBuffer& buffer, const ALMetalDevice& device)
{
    id<MTLBuffer> native = (__bridge id<MTLBuffer>)buffer.nativeHandle();
    REQUIRE(native != nil);
    // Observe the actual native property independently of whether the
    // production encoder uses that property or the immutable owner accessor.
    REQUIRE(buffer.nativeDevice() == (__bridge void*)native.device);
    REQUIRE(buffer.nativeDevice() == device.nativeHandle());
}

struct Fixture
{
    std::string error;
    std::unique_ptr<ALMetalDevice> device;
    std::unique_ptr<ALMetalShaderLibrary> library;
    std::unique_ptr<ALMetalRenderPipeline> pipeline;
    std::unique_ptr<ALMetalRenderTarget> target;
    std::array<std::unique_ptr<ALMetalBuffer>, 2> vertex, fragment, index;

    template<class T>
    std::unique_ptr<ALMetalBuffer> buffer(const ALMetalDevice& owner, const T& values,
                                        ALMetalStorageMode storage = ALMetalStorageMode::shared)
    {
        ALMetalBufferDescriptor descriptor;
        descriptor.length = 256; descriptor.storage = storage;
        descriptor.label = "Buffer owner binding input";
        auto result = ALMetalBuffer::create(owner, descriptor, &error);
        INFO(error); REQUIRE(result);
        checkOwner(*result, owner);
        if (storage == ALMetalStorageMode::private_gpu)
        {
            auto command = owner.makeCommandBuffer("Buffer owner private upload", &error); REQUIRE(command);
            REQUIRE(result->upload(*command, 0, &values, sizeof(values), &error));
            REQUIRE(command->commitAndWait(&error));
        }
        else REQUIRE(result->write(0, &values, sizeof(values), &error));
        return result;
    }

    Fixture()
    {
        device = ALMetalDevice::create(&error, ALMetalResourcePlanMode::enabled);
        INFO(error); REQUIRE(device);
        library = ALMetalShaderLibrary::compileSource(*device, cacheTestSource, "Buffer owner binding", &error);
        INFO(error); REQUIRE(library);
        pipeline = cachePipeline(*device, *library, "cache_vertex", "cache_color", false, error);
        INFO(error); REQUIRE(pipeline);
        const auto validation = [(__bridge id<MTLRenderPipelineState>)pipeline->nativeHandle() shaderValidation];
        std::cout << "buffer_owner_shader_validation=" << unsigned(validation) << '\n';
        if (const char* requested = std::getenv("MTL_SHADER_VALIDATION"))
            if (std::strcmp(requested, "1") == 0) CHECK(validation == MTLShaderValidationEnabled);
        ALMetalRenderTargetDescriptor descriptor;
        descriptor.width = width; descriptor.height = height;
        descriptor.colors[0].format = ALMetalPixelFormat::rgba8_unorm;
        descriptor.label = "Buffer owner binding pixels";
        target = ALMetalRenderTarget::create(*device, descriptor, &error); REQUIRE(target);
        const std::array<float, 4> one{1, 1, 1, 1}, only_green{0, 1, 0, 1}, only_red{1, 0, 0, 1};
        const std::array<std::uint16_t, 3> indices{0, 1, 2};
        vertex[0] = buffer(*device, one); vertex[1] = buffer(*device, only_green);
        fragment[0] = buffer(*device, only_red); fragment[1] = buffer(*device, one);
        index[0] = buffer(*device, indices); index[1] = buffer(*device, indices);
    }

    std::unique_ptr<ALMetalRenderEncoder> begin(ALMetalCommandBuffer& command)
    {
        error.clear();
        ALMetalRenderPassConfig config;
        config.colors[0].load = ALMetalLoadAction::clear;
        config.colors[0].store = ALMetalStoreAction::store;
        config.colors[0].clear = {0, 0, 0, 1};
        auto pass = target->makeRenderPass(config, &error); REQUIRE(pass);
        auto encoder = ALMetalRenderEncoder::begin(command, *pass, "Buffer owner native binding", &error);
        INFO(error); REQUIRE(encoder);
        REQUIRE(encoder->setPipeline(*pipeline, &error));
        REQUIRE(encoder->setIndexedTriangleJoining(false, &error));
        REQUIRE(encoder->setViewport({0, 0, width, height, 0, 1}, &error));
        REQUIRE(encoder->setScissor({0, 0, width, height}, &error));
        REQUIRE(encoder->setCullMode(ALMetalCullMode::none, &error));
        REQUIRE(encoder->setVertexBuffer(0, *vertex[0], 0, &error));
        REQUIRE(encoder->setFragmentBuffer(0, *fragment[0], 0, &error));
        return encoder;
    }

    Pixels read()
    {
        Pixels result{};
        REQUIRE(target->colorTexture(0)->readback(*device, 0, 0, {}, result.data(), width * 4, &error));
        return result;
    }

    static Pixels solid(Color color)
    {
        Pixels result{};
        for (unsigned pixel = 0; pixel < width * height; ++pixel)
            std::copy(color.begin(), color.end(), result.begin() + pixel * 4);
        return result;
    }

    Pixels precheck()
    {
        auto command = device->makeCommandBuffer("Buffer owner exact binding precheck", &error); REQUIRE(command);
        auto encoder = begin(*command);
        REQUIRE(encoder->setScissor({0, 0, width / 2, height}, &error));
        REQUIRE(encoder->drawIndexed(ALMetalPrimitiveType::triangle, 3, ALMetalIndexType::uint16,
                                     *index[0], 0, 1, &error));
        REQUIRE(encoder->setVertexBuffer(0, *vertex[1], 0, &error));
        REQUIRE(encoder->setFragmentBuffer(0, *fragment[1], 0, &error));
        REQUIRE(encoder->setScissor({width / 2, 0, width / 2, height}, &error));
        REQUIRE(encoder->drawIndexedWithBaseInstance(ALMetalPrimitiveType::triangle, 3,
                    ALMetalIndexType::uint16, *index[1], 0, 7, &error));
        REQUIRE(encoder->end(&error)); REQUIRE(command->commitAndWait(&error));
        auto expected = solid(red);
        for (unsigned y = 0; y < height; ++y) for (unsigned x = width / 2; x < width; ++x)
            std::copy(green.begin(), green.end(), expected.begin() + (y * width + x) * 4);
        const auto actual = read();
        REQUIRE(bool(actual == expected));
        return actual;
    }
};

}

TEST_CASE("almetal: immutable buffer owners survive facades and retain registry validation",
          "[almetal][encoder-cache][buffer-owner]")
{
    using namespace buffer_owner_test;
    @autoreleasepool
    {
        Fixture fixture;
        auto facade = ALMetalDevice::create(&fixture.error, ALMetalResourcePlanMode::enabled); REQUIRE(facade);
        REQUIRE(facade.get() != fixture.device.get());
        REQUIRE(facade->nativeHandle() == fixture.device->nativeHandle());
        REQUIRE(facade->nativeCommandQueue() == fixture.device->nativeCommandQueue());
        REQUIRE(facade->resourcePlan() == fixture.device->resourcePlan());
        const std::array<float, 4> one{1, 1, 1, 1}, only_red{1, 0, 0, 1};
        const std::array<std::uint16_t, 3> indices{0, 1, 2};
        fixture.vertex[0] = fixture.buffer(*facade, one);
        fixture.fragment[0] = fixture.buffer(*facade, only_red, ALMetalStorageMode::private_gpu);
        fixture.index[0] = fixture.buffer(*facade, indices);
        facade.reset();
        // Actual draws consume the shared vertex/index and private fragment
        // buffers after the creating C++ facade has been destroyed.
        const auto expected = fixture.precheck();

        auto foreign_owner = ALMetalDevice::create(&fixture.error, ALMetalResourcePlanMode::accounting_only);
        REQUIRE(foreign_owner);
        REQUIRE(foreign_owner->nativeHandle() == fixture.device->nativeHandle());
        REQUIRE(foreign_owner->resourcePlan() != fixture.device->resourcePlan());
        auto foreign = fixture.buffer(*foreign_owner, one);
        // This is a real foreign registry on the SAME physical GPU, not a
        // claim that two facades represent distinct physical Metal devices.
        for (bool vertex : {true, false})
        {
            auto command = fixture.device->makeCommandBuffer("Buffer owner rejected registry", &fixture.error); REQUIRE(command);
            auto encoder = fixture.begin(*command);
            const bool bound = vertex ? encoder->setVertexBuffer(0, *foreign, 0, &fixture.error)
                                      : encoder->setFragmentBuffer(0, *foreign, 0, &fixture.error);
            CHECK_FALSE(bound); REQUIRE(command->resourceUsePlan());
            CHECK_FALSE(command->resourceUsePlan()->stats().valid);
            REQUIRE(encoder->end(&fixture.error));
            const auto before = ALMetalDevice::committedCommandBufferCount();
            CHECK_FALSE(command->commit(&fixture.error));
            CHECK(ALMetalDevice::committedCommandBufferCount() == before);
            encoder.reset(); command.reset();
            CHECK(fixture.device->uniqueResourceStats().uncommitted_uses == 0);
            REQUIRE(bool(fixture.precheck() == expected));
        }
    }
}

namespace texture_owner_test
{
constexpr unsigned width = 16, height = 4;
using Color = std::array<std::uint8_t, 4>;
using Pixels = std::array<std::uint8_t, width * height * 4>;
constexpr Color red{128, 0, 0, 255}, green{0, 128, 0, 255};
constexpr Color decoded_red{55, 0, 0, 255}, decoded_green{0, 55, 0, 255};
const char* source = R"metal(
#include <metal_stdlib>
using namespace metal;
vertex float4 texture_owner_vertex(uint id [[vertex_id]])
{
    const float2 p[3] = {float2(-1,-1), float2(3,-1), float2(-1,3)};
    return float4(p[id], 0.5f, 1.f);
}
fragment float4 texture_owner_fragment(texture2d<float> image [[texture(0)]])
{
    constexpr sampler point(coord::normalized, filter::nearest,
        mip_filter::none, address::clamp_to_edge);
    return image.sample(point, float2(.5f), level(0.f));
}
)metal";

void checkOwner(const ALMetalTexture& texture, const ALMetalDevice& device)
{
    id<MTLTexture> native = (__bridge id<MTLTexture>)texture.nativeHandle();
    id<MTLTexture> linear = (__bridge id<MTLTexture>)texture.nativeLinearHandle();
    REQUIRE(native != nil); REQUIRE(linear != nil);
    // Compare both real views independently of whether the production
    // encoder uses native.device or the immutable nativeDevice() accessor.
    REQUIRE(texture.nativeDevice() == (__bridge void*)native.device);
    REQUIRE(texture.nativeDevice() == (__bridge void*)linear.device);
    REQUIRE(texture.nativeDevice() == device.nativeHandle());
}

struct Fixture
{
    std::string error;
    std::unique_ptr<ALMetalDevice> device;
    std::unique_ptr<ALMetalShaderLibrary> library;
    std::unique_ptr<ALMetalRenderPipeline> pipeline;
    std::unique_ptr<ALMetalRenderTarget> target;
    std::array<std::unique_ptr<ALMetalTexture>, 2> textures;

    std::unique_ptr<ALMetalTexture> texture(const ALMetalDevice& owner, Color bytes,
        ALMetalStorageMode storage = ALMetalStorageMode::private_gpu, bool swizzled = false)
    {
        ALMetalTextureDescriptor descriptor;
        descriptor.format = ALMetalPixelFormat::rgba8_unorm_srgb;
        descriptor.storage = storage;
        descriptor.label = "Texture owner sampled sRGB input";
        if (swizzled) descriptor.swizzle = {ALMetalTextureSwizzle::blue, ALMetalTextureSwizzle::one,
            ALMetalTextureSwizzle::red, ALMetalTextureSwizzle::alpha};
        auto result = ALMetalTexture::create(owner, descriptor, &error); INFO(error); REQUIRE(result);
        auto command = owner.makeCommandBuffer("Texture owner input upload", &error); REQUIRE(command);
        REQUIRE(result->upload(*command, 0, 0, {}, bytes.data(), bytes.size(), &error));
        REQUIRE(command->commitAndWait(&error));
        checkOwner(*result, owner); // Also precreates the lazy linear view.
        REQUIRE(result->nativeHandle() != result->nativeLinearHandle());
        return result;
    }

    Fixture()
    {
        device = ALMetalDevice::create(&error, ALMetalResourcePlanMode::enabled); INFO(error); REQUIRE(device);
        library = ALMetalShaderLibrary::compileSource(*device, source, "Texture owner binding", &error);
        INFO(error); REQUIRE(library);
        pipeline = cachePipeline(*device, *library, "texture_owner_vertex", "texture_owner_fragment", false, error);
        INFO(error); REQUIRE(pipeline);
        const auto validation = [(__bridge id<MTLRenderPipelineState>)pipeline->nativeHandle() shaderValidation];
        std::cout << "texture_owner_shader_validation=" << unsigned(validation) << '\n';
        if (const char* requested = std::getenv("MTL_SHADER_VALIDATION"))
            if (std::strcmp(requested, "1") == 0) REQUIRE(validation == MTLShaderValidationEnabled);
        ALMetalRenderTargetDescriptor descriptor;
        descriptor.width = width; descriptor.height = height;
        descriptor.colors[0].format = ALMetalPixelFormat::rgba8_unorm;
        descriptor.label = "Texture owner sampling output";
        target = ALMetalRenderTarget::create(*device, descriptor, &error); REQUIRE(target);
        textures[0] = texture(*device, red); textures[1] = texture(*device, green);
    }

    static bool bind(ALMetalRenderEncoder& encoder, const ALMetalTexture* texture,
                     bool linear, std::string* error)
    { return linear ? encoder.setFragmentTextureLinear(0, texture, error)
                    : encoder.setFragmentTexture(0, texture, error); }

    std::unique_ptr<ALMetalRenderEncoder> begin(ALMetalCommandBuffer& command, bool linear = false)
    {
        error.clear();
        ALMetalRenderPassConfig config;
        config.colors[0].load = ALMetalLoadAction::clear;
        config.colors[0].store = ALMetalStoreAction::store;
        config.colors[0].clear = {0, 0, 0, 1};
        auto pass = target->makeRenderPass(config, &error); REQUIRE(pass);
        auto encoder = ALMetalRenderEncoder::begin(command, *pass, "Texture owner fragment binding", &error);
        INFO(error); REQUIRE(encoder);
        REQUIRE(encoder->setPipeline(*pipeline, &error));
        REQUIRE(encoder->setIndexedTriangleJoining(false, &error));
        REQUIRE(encoder->setViewport({0, 0, width, height, 0, 1}, &error));
        REQUIRE(encoder->setScissor({0, 0, width, height}, &error));
        REQUIRE(encoder->setCullMode(ALMetalCullMode::none, &error));
        REQUIRE(bind(*encoder, textures[0].get(), linear, &error));
        return encoder;
    }

    Pixels read()
    {
        Pixels result{};
        REQUIRE(target->colorTexture(0)->readback(*device, 0, 0, {}, result.data(), width * 4, &error));
        return result;
    }
    static Pixels solid(Color color)
    {
        Pixels result{};
        for (unsigned pixel = 0; pixel < width * height; ++pixel)
            std::copy(color.begin(), color.end(), result.begin() + pixel * 4);
        return result;
    }
    Pixels render(const ALMetalTexture& input, bool linear)
    {
        auto command = device->makeCommandBuffer("Texture owner pixels", &error); REQUIRE(command);
        auto encoder = begin(*command);
        REQUIRE(bind(*encoder, &input, linear, &error));
        REQUIRE(encoder->draw(ALMetalPrimitiveType::triangle, 0, 3, 1, &error));
        REQUIRE(encoder->end(&error)); REQUIRE(command->commitAndWait(&error));
        return read();
    }
    Pixels precheck()
    {
        auto command = device->makeCommandBuffer("Texture owner native view and nil transitions", &error); REQUIRE(command);
        auto encoder = begin(*command);
        Pixels expected{};
        for (unsigned band = 0; band < 4; ++band)
        {
            const bool linear = (band & 1u) != 0;
            const unsigned slot = band == 3 ? 1u : 0u;
            if (band == 0 || band == 3)
            {
                // Clear both methods through their shared slot cache, and
                // rebind before drawing: sampling nil is not valid input.
                REQUIRE(bind(*encoder, nullptr, !linear, &error));
                REQUIRE(bind(*encoder, nullptr, linear, &error));
            }
            // Bands 0/1/2 switch one wrapper normal->linear->normal without a
            // clear, so comparing only wrapper identity cannot satisfy pixels.
            REQUIRE(bind(*encoder, textures[slot].get(), linear, &error));
            REQUIRE(encoder->setScissor({band * width / 4, 0, width / 4, height}, &error));
            REQUIRE(encoder->draw(ALMetalPrimitiveType::triangle, 0, 3, 1, &error));
            const Color color = linear ? (slot ? green : red) : (slot ? decoded_green : decoded_red);
            for (unsigned y = 0; y < height; ++y) for (unsigned x = band * width / 4; x < (band + 1) * width / 4; ++x)
                std::copy(color.begin(), color.end(), expected.begin() + (y * width + x) * 4);
        }
        CHECK_FALSE(encoder->setFragmentTexture(128, textures[0].get(), &error));
        CHECK_FALSE(encoder->setFragmentTextureLinear(128, textures[0].get(), &error));
        REQUIRE(encoder->end(&error));
        CHECK_FALSE(bind(*encoder, textures[0].get(), false, &error));
        CHECK_FALSE(bind(*encoder, textures[0].get(), true, &error));
        REQUIRE(command->commitAndWait(&error));
        const auto actual = read(); REQUIRE(bool(actual == expected));
        return actual;
    }
};

}

TEST_CASE("almetal: texture owners preserve native views imports aliases and registry rejection",
          "[almetal][encoder-cache][texture-owner]")
{
    using namespace texture_owner_test;
    @autoreleasepool
    {
        Fixture fixture;
        const auto expected = fixture.precheck();
        for (const auto storage : {ALMetalStorageMode::shared, ALMetalStorageMode::private_gpu})
        {
            auto facade = ALMetalDevice::create(&fixture.error, ALMetalResourcePlanMode::enabled); REQUIRE(facade);
            REQUIRE(facade.get() != fixture.device.get());
            REQUIRE(facade->nativeHandle() == fixture.device->nativeHandle());
            REQUIRE(facade->nativeCommandQueue() == fixture.device->nativeCommandQueue());
            REQUIRE(facade->resourcePlan() == fixture.device->resourcePlan());
            auto original = fixture.texture(*facade, {128, 64, 192, 224}, storage, true);
            auto alias = ALMetalTexture::retainSharedBacking(*original, &fixture.error); REQUIRE(alias);
            const auto native = original->nativeHandle(), linear = original->nativeLinearHandle();
            original.reset(); facade.reset();
            checkOwner(*alias, *fixture.device);
            REQUIRE(alias->nativeHandle() == native); REQUIRE(alias->nativeLinearHandle() == linear);
            REQUIRE(bool(fixture.render(*alias, false) == Fixture::solid({134, 255, 55, 224})));
            REQUIRE(bool(fixture.render(*alias, true) == Fixture::solid({192, 255, 128, 224})));
        }

        const auto row_bytes = IOSurfaceAlignProperty(kIOSurfaceBytesPerRow, 4);
        NSDictionary* properties = @{
            (__bridge NSString*)kIOSurfaceWidth: @1, (__bridge NSString*)kIOSurfaceHeight: @1,
            (__bridge NSString*)kIOSurfaceBytesPerElement: @4,
            (__bridge NSString*)kIOSurfaceBytesPerRow: @(row_bytes),
            (__bridge NSString*)kIOSurfacePixelFormat: @(0x42475241u)};
        struct SurfaceOwner
        {
            IOSurfaceRef value;
            ~SurfaceOwner() { if (value) CFRelease(value); }
        } surface{IOSurfaceCreate((__bridge CFDictionaryRef)properties)};
        REQUIRE(surface.value);
        REQUIRE(IOSurfaceLock(surface.value, 0, nullptr) == kIOReturnSuccess);
        auto* bytes = IOSurfaceGetBaseAddress(surface.value); REQUIRE(bytes);
        const Color bgra{17, 37, 89, 255}; std::memcpy(bytes, bgra.data(), bgra.size());
        REQUIRE(IOSurfaceUnlock(surface.value, 0, nullptr) == kIOReturnSuccess);
        ALMetalTextureDescriptor imported_descriptor;
        imported_descriptor.format = ALMetalPixelFormat::bgra8_unorm;
        imported_descriptor.storage = ALMetalStorageMode::shared;
        auto imported = ALMetalTexture::createFromIOSurface(*fixture.device, surface.value, 0,
            imported_descriptor, &fixture.error); INFO(fixture.error); REQUIRE(imported);
        checkOwner(*imported, *fixture.device);
        REQUIRE(imported->nativeHandle() == imported->nativeLinearHandle());
        REQUIRE(bool(fixture.render(*imported, false) == Fixture::solid({89, 37, 17, 255})));
        REQUIRE(bool(fixture.render(*imported, true) == Fixture::solid({89, 37, 17, 255})));

        auto foreign_owner = ALMetalDevice::create(&fixture.error, ALMetalResourcePlanMode::accounting_only);
        REQUIRE(foreign_owner); REQUIRE(foreign_owner->nativeHandle() == fixture.device->nativeHandle());
        REQUIRE(foreign_owner->resourcePlan() != fixture.device->resourcePlan());
        auto foreign = fixture.texture(*foreign_owner, green);
        for (const bool linear : {false, true})
        {
            auto command = fixture.device->makeCommandBuffer("Texture owner rejected registry", &fixture.error); REQUIRE(command);
            auto encoder = fixture.begin(*command);
            CHECK_FALSE(Fixture::bind(*encoder, foreign.get(), linear, &fixture.error));
            REQUIRE(command->resourceUsePlan()); CHECK_FALSE(command->resourceUsePlan()->stats().valid);
            REQUIRE(encoder->end(&fixture.error));
            const auto before = ALMetalDevice::committedCommandBufferCount();
            CHECK_FALSE(command->commit(&fixture.error));
            CHECK(ALMetalDevice::committedCommandBufferCount() == before);
            encoder.reset(); command.reset();
            CHECK(fixture.device->uniqueResourceStats().uncommitted_uses == 0);
            REQUIRE(bool(fixture.precheck() == expected));
        }
    }
}
