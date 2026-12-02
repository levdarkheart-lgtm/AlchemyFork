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
#import <Metal/Metal.h>

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <string>
#include <time.h>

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
using Clock = std::chrono::steady_clock;
constexpr unsigned width = 16, height = 4, draws = 2048, warmups = 4, measured = 12;
using Pixels = std::array<std::uint8_t, width * height * 4>;
using Color = std::array<std::uint8_t, 4>;
constexpr Color red{255, 0, 0, 255}, green{0, 255, 0, 255};

void checkOwner(const ALMetalBuffer& buffer, const ALMetalDevice& device)
{
    id<MTLBuffer> native = (__bridge id<MTLBuffer>)buffer.nativeHandle();
    REQUIRE(native != nil);
    // Observe the actual native property outside every cost interval. This is
    // independent of whether the encoder uses that property or the accessor.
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

std::uint64_t cpuNS()
{
    timespec stamp{};
    if (clock_gettime(CLOCK_THREAD_CPUTIME_ID, &stamp) != 0)
        throw std::runtime_error("Buffer owner calling-thread CPU clock is unavailable");
    return std::uint64_t(stamp.tv_sec) * 1'000'000'000ull + std::uint64_t(stamp.tv_nsec);
}
double ms(Clock::time_point first, Clock::time_point last)
{ return std::chrono::duration<double, std::milli>(last - first).count(); }
bool enabled(const char* key)
{ const char* value = std::getenv(key); return value && *value && std::strcmp(value, "0") != 0; }
struct Cost
{
    unsigned block = 0, order = 0;
    bool alternating = false;
    double encode_wall = 0, encode_cpu = 0, commit_wall = 0, commit_cpu = 0, wait_wall = 0, wait_cpu = 0;
};

Cost sample(Fixture& fixture, bool alternating)
{
    auto command = fixture.device->makeCommandBuffer("Buffer owner cost command", &fixture.error); REQUIRE(command);
    auto encoder = fixture.begin(*command);
    auto completion = command->completionToken(); REQUIRE(completion);
    const auto cpu_start = cpuNS(); const auto start = Clock::now();
    bool accepted = true;
    for (unsigned draw = 0; draw < draws; ++draw)
    {
        const unsigned slot = alternating ? draw & 1u : 0u;
        accepted &= encoder->setVertexBuffer(0, *fixture.vertex[slot], 0, &fixture.error);
        accepted &= encoder->setFragmentBuffer(0, *fixture.fragment[slot], 0, &fixture.error);
        accepted &= encoder->drawIndexed(ALMetalPrimitiveType::triangle, 3, ALMetalIndexType::uint16,
                                         *fixture.index[slot], 0, 1, &fixture.error);
    }
    const auto encoded = Clock::now(); const auto cpu_encoded = cpuNS();
    INFO(fixture.error); REQUIRE(accepted); REQUIRE(encoder->end(&fixture.error));
    const auto cpu_commit_start = cpuNS(); const auto commit_start = Clock::now();
    const bool committed = command->commit(&fixture.error);
    const auto committed_at = Clock::now(); const auto cpu_committed = cpuNS();
    INFO(fixture.error); REQUIRE(committed);
    const auto cpu_wait_start = cpuNS(); const auto wait_start = Clock::now();
    const bool completed = completion->waitUntilCompleted(&fixture.error);
    const auto finished = Clock::now(); const auto cpu_finished = cpuNS();
    INFO(fixture.error); REQUIRE(completed);
    Cost result;
    result.alternating = alternating;
    result.encode_wall = ms(start, encoded); result.encode_cpu = (cpu_encoded - cpu_start) / 1e6;
    result.commit_wall = ms(commit_start, committed_at); result.commit_cpu = (cpu_committed - cpu_commit_start) / 1e6;
    result.wait_wall = ms(wait_start, finished); result.wait_cpu = (cpu_finished - cpu_wait_start) / 1e6;
    // Positive readback is outside all timing. A skipped vertex or fragment
    // switch would make the alternating final pixel white or black, not green.
    REQUIRE(bool(fixture.read() == Fixture::solid(alternating ? green : red)));
    return result;
}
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

TEST_CASE("almetal: complete native buffer binding CPU cost keeps cached and switched cells",
          "[.buffer-owner-cost][almetal]")
{
    using namespace buffer_owner_test;
#ifndef NDEBUG
    FAIL("Buffer owner cost requires optimized Release test objects and libraries");
#endif
    REQUIRE_FALSE(enabled("MTL_DEBUG_LAYER")); REQUIRE_FALSE(enabled("MTL_SHADER_VALIDATION"));
    REQUIRE_FALSE(enabled("MTL_CAPTURE_ENABLED")); REQUIRE_FALSE(enabled("MTL_HUD_ENABLED"));
    REQUIRE_FALSE(ALMetalDevice::commandTimingEnabled());
    const char* output = std::getenv("ALCHEMY_BUFFER_OWNER_COST_OUTPUT"); REQUIRE(output); REQUIRE(*output);
    const std::filesystem::path directory(output); REQUIRE(directory.is_absolute());
    std::filesystem::create_directories(directory);
    REQUIRE_FALSE(std::filesystem::exists(directory / "buffer-owner-cost.csv"));
    REQUIRE_FALSE(std::filesystem::exists(directory / "scope.txt"));
    @autoreleasepool
    {
        Fixture fixture;
        const auto pixels = fixture.precheck();
        std::array<Cost, (warmups + measured) * 2> rows{};
        unsigned row = 0;
        for (unsigned block = 0; block < warmups + measured; ++block)
            for (unsigned order = 0; order < 2; ++order)
            {
                // Rotate both cells' physical order; baseline/candidate source
                // comparison is performed externally with unchanged fixtures.
                auto result = sample(fixture, bool(order ^ (block & 1u)));
                result.block = block; result.order = order; rows[row++] = result;
            }
        std::ofstream csv(directory / "buffer-owner-cost.csv"); REQUIRE(csv.good());
        csv << std::setprecision(12)
            << "cell,phase,block,order,draws,encode_wall_ms,encode_thread_cpu_ms,commit_wall_ms,commit_thread_cpu_ms,wait_wall_ms,wait_thread_cpu_ms\n";
        for (const auto& result : rows)
            csv << (result.alternating ? "alternating_two_handles" : "cached_same_handle") << ','
                << (result.block < warmups ? "warmup" : "measured") << ',' << result.block << ',' << result.order << ',' << draws << ','
                << result.encode_wall << ',' << result.encode_cpu << ',' << result.commit_wall << ',' << result.commit_cpu << ','
                << result.wait_wall << ',' << result.wait_cpu << '\n';
        csv.close(); REQUIRE(csv.good());
        std::ofstream raw(directory / "precheck.rgba8", std::ios::binary); REQUIRE(raw.good());
        raw.write(reinterpret_cast<const char*>(pixels.data()), static_cast<std::streamsize>(pixels.size()));
        raw.close(); REQUIRE(raw.good());
        std::ofstream scope(directory / "scope.txt"); REQUIRE(scope.good());
        scope << "resource_planning=enabled\nwidth=" << width << "\nheight=" << height << "\ndraws_per_sample=" << draws
              << "\nwarmups_per_cell=" << warmups << "\nmeasured_per_cell=" << measured
              << "\ncell_order=alternates_each_block\n"
                 "encode_scope=actual_ALMetalRenderEncoder_vertex_fragment_bind_and_indexed_draw_loop\n"
                 "PSO=existing_cache_vertex_and_cache_color_test_shader\nindexed_triangle_joining=disabled\n"
                 "cached_cell=same_vertex_fragment_index_handles_and_offsets\n"
                 "alternating_cell=two_real_handles_per_stage_first_draw_is_prebound\n"
                 "index_scope=ordinary_uint16_indexed_draw_each_iteration\n"
                 "CPU_clock=CLOCK_THREAD_CPUTIME_ID\ncommit_and_command_completion_wait=separate\n"
                 "excluded=PSO_buffers_target_pass_encoder_setup_end_readback_IO_retirement\n"
                 "validation=off\ncapture=off\nHUD=off\nGPU_ms=not_measured\nviewer_FPS=not_measured\n"
                 "physical_cross_device_rejection=not_exercised_on_single_native_device\n"
                 "speed_threshold_assertions=none\n";
        scope.close(); REQUIRE(scope.good());
        std::cout << "BUFFER_OWNER_COST rows=" << rows.size() << " output=" << directory << '\n';
    }
}
