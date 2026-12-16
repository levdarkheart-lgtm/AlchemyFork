/**
 * @file almetal_ao_blur_equivalence_test.mm
 * @brief RG8 blur-axis equivalence against an independently frozen shader.
 * $LicenseInfo:firstyear=2026&license=viewerlgpl$
 * Alchemy Viewer Source Code
 * Copyright (C) 2026, Alchemy Viewer Project
 * $/LicenseInfo$
 */
#include "../almetalpipeline.h"
#include "../almetalworld.h"
#import <Foundation/Foundation.h>
#include <catch2/catch_test_macros.hpp>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <iostream>
#include <limits>
#include <memory>
#include <string>
#include <vector>

namespace
{
// Frozen e73f046e4cc66c7f758cfef659d0b28d0fad3193 MSL. Only the fragment
// entry point is renamed; the types, vertex, oct decode and complete old blur
// helpers below are retained verbatim. Never extract the reference from the
// current production source at runtime. Raw RG8 and guides are authored inputs.
// Full string with original entry name restored: SHA256
// bf320910d214e5e98e3fa712a8d81ac4e7bee88133dda65b435a0ee538fb16f2.
constexpr const char* frozen_source = R"metal(
#include <metal_stdlib>
using namespace metal;
struct ALMetalWorldLightMapConstants
{
    float4x4 inverse_projection;
    float4 light_direction;
    float4 ssao;
    float4 blur_taps[4];
    float4 blur;
    float4 screen;
    uint4 config;
};

struct ALMetalWorldLocalLightVaryings
{
    float4 position [[position]];
    float2 texcoord;
};

static float3 almetal_world_oct_decode(float2 encoded)
{
    const float2 oct = encoded * 2.0 - 1.0;
    float3 normal = float3(
        oct, 1.0 - abs(oct.x) - abs(oct.y));
    const float fold = clamp(-normal.z, 0.0, 1.0);
    normal.xy += select(float2(fold), float2(-fold), normal.xy >= 0.0);
    return normalize(normal);
}

vertex ALMetalWorldLocalLightVaryings almetal_world_local_light_vertex(
    uint vertex_id [[vertex_id]])
{
    const float2 texcoord = float2((vertex_id << 1) & 2, vertex_id & 2);
    ALMetalWorldLocalLightVaryings output;
    output.position = float4(texcoord.x * 2.0 - 1.0,
                             1.0 - texcoord.y * 2.0,
                             0.0, 1.0);
    output.texcoord = texcoord;
    return output;
}

static int almetal_world_light_map_mirror(int value, int size)
{
    if (value >= -size && value < 2 * size)
    {
        return value < 0 ? -1 - value
                         : (value < size ? value : 2 * size - 1 - value);
    }
    const int period = 2 * size;
    const int mirrored = (value < 0 ? -1 - value : value) % period;
    return mirrored < size ? mirrored : period - 1 - mirrored;
}

static float almetal_world_light_map_view_depth(
    int2 texel, texture2d<float> depth_texture,
    constant ALMetalWorldLightMapConstants& constants)
{
    const int2 size = int2(constants.screen.xy);
    const int2 clamped = clamp(texel, int2(0), size - 1);
    uint2 source_pixel = uint2(clamped);
    const float depth = depth_texture.read(source_pixel).r;
    const bool reverse_z = constants.config.x != 0u;
    if ((reverse_z && depth <= 0.0) || (!reverse_z && depth >= 1.0))
    {
        return -1.0;
    }
    const float2 texcoord =
        (float2(clamped) + 0.5) / constants.screen.xy;
    const float2 screen_position = texcoord * 2.0 - 1.0;
    const float ndc_z = reverse_z ? depth : depth * 2.0 - 1.0;
    const float w =
        constants.inverse_projection[0].w * screen_position.x +
        constants.inverse_projection[1].w * screen_position.y +
        constants.inverse_projection[2].w * ndc_z +
        constants.inverse_projection[3].w;
    return 1.0 / max(w, 0.000001);
}

static float3 almetal_world_light_map_blur_kernel(
    int step, constant ALMetalWorldLightMapConstants& constants)
{
    const int index = step >> 1;
    return (step & 1) == 0
        ? constants.blur_taps[index].xyz
        : (constants.blur_taps[index].xyz +
           constants.blur_taps[index + 1].xyz) * 0.5;
}

struct ALMetalWorldLightMapBlurPixel
{
    float2 step;
    float2 origin;
    float3 plane;
    float offset;
    float tolerance;
};

static ALMetalWorldLightMapBlurPixel almetal_world_light_map_blur_pixel(
    int2 pixel, float2 delta, float view_depth,
    texture2d<float> normal_texture,
    constant ALMetalWorldLightMapConstants& constants)
{
    ALMetalWorldLightMapBlurPixel result;
    const float2 texcoord =
        (float2(pixel) + 0.5) / constants.screen.xy;
    uint2 source_pixel = uint2(pixel);
    const float4 normal_sample = normal_texture.read(source_pixel);
    const float3 normal = almetal_world_oct_decode(normal_sample.xy);
    const float2 texel_size = 2.0 / constants.screen.xy;
    const float across = dot(
        normal, constants.inverse_projection[0].xyz) * texel_size.x;
    const float down = dot(
        normal, constants.inverse_projection[1].xyz) * texel_size.y;
    result.plane = float3(
        dot(normal, constants.inverse_projection[3].xyz) +
            (across + down) * 0.5 -
            dot(normal, constants.inverse_projection[0].xyz +
                        constants.inverse_projection[1].xyz),
        across, down);
    const float3 position =
        (constants.inverse_projection[0].xyz *
             (texcoord.x * 2.0 - 1.0) +
         constants.inverse_projection[1].xyz *
             (texcoord.y * 2.0 - 1.0) +
         constants.inverse_projection[3].xyz) * view_depth;
    result.offset =
        (result.plane.x + float(pixel.x) * result.plane.y +
         float(pixel.y) * result.plane.z) * view_depth;
    result.step = constants.blur.x * delta /
        (1.0 + normal.xy * normal.xy);
    result.step /= max(-position.z * constants.blur.y, 1.0);
    result.tolerance = position.z * position.z * 0.00005;
    const float checker = float((pixel.x + pixel.y + 1) & 1);
    result.origin = float2(pixel) + 0.5 +
        (checker - 0.5) * constants.blur_taps[1].z *
            result.step * 0.5;
    return result;
}

static float2 almetal_world_light_map_blur(
    ALMetalWorldLocalLightVaryings input,
    constant ALMetalWorldLightMapConstants& constants,
    constant float4& blur_delta,
    texture2d<float> light_map,
    texture2d<float> normal_texture,
    texture2d<float> depth_texture,
    sampler point_sampler)
{
    const int2 pixel = int2(input.position.xy);
    const float2 center = light_map.read(uint2(pixel)).rg;
    const float center_depth = almetal_world_light_map_view_depth(
        pixel, depth_texture, constants);
    if (center_depth <= 0.0)
    {
        return center;
    }

    const ALMetalWorldLightMapBlurPixel blur =
        almetal_world_light_map_blur_pixel(
            pixel, blur_delta.xy, center_depth,
            normal_texture, constants);
    float defined_weight = constants.blur_taps[0].y;
    float ambient_occlusion = defined_weight * center.y;
    const int2 size = int2(constants.screen.xy);
    for (int index = 0; index < 12; ++index)
    {
        const int step = index < 6 ? index + 1 : index - 5;
        const float side = index < 6 ? 1.0 : -1.0;
        const float3 tap = almetal_world_light_map_blur_kernel(
            step, constants);
        const int2 unmirrored = int2(floor(
            blur.origin + side * tap.z * blur.step * 2.0));
        const float view_depth = almetal_world_light_map_view_depth(
            unmirrored, depth_texture, constants);
        const float distance =
            (blur.plane.x + float(unmirrored.x) * blur.plane.y +
             float(unmirrored.y) * blur.plane.z) * view_depth -
            blur.offset;
        const float weight = view_depth > 0.0 &&
            distance * distance <= blur.tolerance ? tap.y : 0.0;
        if (weight > 0.0)
        {
            const int2 texel(
                almetal_world_light_map_mirror(unmirrored.x, size.x),
                almetal_world_light_map_mirror(unmirrored.y, size.y));
            ambient_occlusion +=
                light_map.read(uint2(texel)).g * weight;
            defined_weight += weight;
        }
    }
    return float2(
        center.r, max(ambient_occlusion / defined_weight, 0.0));
}

fragment float2 regression_frozen_ao_blur_fragment(
    ALMetalWorldLocalLightVaryings input [[stage_in]],
    constant ALMetalWorldLightMapConstants& constants [[buffer(0)]],
    constant float4& blur_delta [[buffer(1)]],
    texture2d<float> light_map [[texture(0)]],
    texture2d<float> normal_texture [[texture(1)]],
    texture2d<float> depth_texture [[texture(2)]],
    sampler point_sampler [[sampler(0)]])
{
    return almetal_world_light_map_blur(input, constants, blur_delta,
        light_map, normal_texture, depth_texture, point_sampler);
}
)metal";

static_assert(sizeof(ALMetalWorldLightMapConstants) == 208);
using Pixels = std::vector<std::uint8_t>;

struct Kernel
{
    const char* name;
    float scale;
    std::array<float, 4> weights;
    std::array<float, 4> offsets;
};
constexpr std::array<Kernel, 4> kernels{{
    {"positive", 2.1f, {1.f, .8824969f, .60653066f, .32465246f}, {0, 1, 2, 3}},
    {"zero radius", 0.f, {1.f, .8824969f, .60653066f, .32465246f}, {0, 1, 2, 3}},
    {"zero and negative side weights", 2.1f, {1.f, 0.f, -.25f, .25f}, {0, 1, 2, 3}},
    {"multiple-period fallback", 64.f, {1.f, .8824969f, .60653066f, .32465246f}, {0, 1, 2, 3}},
}};
enum class Guides { flat, discontinuities, sky };

ALMetalWorldLightMapConstants constantsFor(unsigned width, unsigned height,
    bool reverse, bool high_normal, const Kernel& kernel)
{
    ALMetalWorldLightMapConstants value;
    value.inverse_projection[0] = value.inverse_projection[5] = 1.f;
    value.inverse_projection[11] = reverse ? 1.f : -.5f;
    value.inverse_projection[14] = -1.f;
    value.inverse_projection[15] = reverse ? .75f : 1.25f;
    value.light_direction[2] = 1.f;
    value.ssao[0] = value.ssao[1] = 16.f;
    value.ssao[2] = 4.f; value.ssao[3] = .25f;
    for (unsigned tap = 0; tap < 4; ++tap)
    {
        value.blur_taps[tap][0] = value.blur_taps[tap][1] = kernel.weights[tap];
        value.blur_taps[tap][2] = kernel.offsets[tap];
    }
    value.blur[0] = kernel.scale;
    value.blur[1] = 0.f;
    value.screen[0] = float(width); value.screen[1] = float(height);
    value.config[0] = reverse; value.config[2] = 1; value.config[3] = high_normal;
    return value;
}

void identical(const Pixels& actual, const Pixels& expected, unsigned width,
               const char* stage)
{
    REQUIRE(actual.size() == expected.size());
    std::size_t count = 0, first = actual.size();
    for (std::size_t index = 0; index < actual.size(); ++index)
        if (actual[index] != expected[index])
        {
            if (first == actual.size()) first = index;
            ++count;
        }
    INFO("stage=" << stage << ", mismatched bytes=" << count);
    if (count)
    {
        INFO("first x/y/channel=" << (first / 2) % width << '/'
             << (first / 2) / width << '/' << first % 2 << ", actual/reference="
             << unsigned(actual[first]) << '/' << unsigned(expected[first]));
        CHECK(count == 0);
    }
    else CHECK(count == 0);
}

struct Fixture
{
    std::string error;
    std::unique_ptr<ALMetalDevice> device;
    std::unique_ptr<ALMetalShaderLibrary> frozen, builtin;
    std::unique_ptr<ALMetalRenderPipeline> reference, specialized, fallback;
    std::unique_ptr<ALMetalSamplerState> point;
    unsigned cases = 0, selected = 0, declined = 0;

    Fixture()
    {
        device = ALMetalDevice::create(&error); INFO(error); REQUIRE(device);
        frozen = ALMetalShaderLibrary::compileSource(*device, frozen_source,
            "Frozen e73 AO blur reference", &error); INFO(error); REQUIRE(frozen);
        // The build's actual packaged candidate is mandatory. A stale/missing
        // FC10 asset must fail, never silently compile current source instead.
        builtin = ALMetalShaderLibrary::loadFile(*device, AL_METAL_BUILTIN_LIBRARY_PATH, &error);
        INFO(error); REQUIRE(builtin);
        REQUIRE(builtin->hasBoolFunctionConstant(
            "almetal_world_light_map_blur_branchless_fragment", 10, "almetal_ao_blur_branchless"));
        ALMetalRenderPipelineDescriptor descriptor;
        descriptor.vertex_function = "almetal_world_local_light_vertex";
        descriptor.colors[0].format = ALMetalPixelFormat::rg8_unorm;
        descriptor.library = frozen.get();
        descriptor.fragment_function = "regression_frozen_ao_blur_fragment";
        descriptor.label = "Frozen AO blur reference";
        reference = ALMetalRenderPipeline::create(*device, descriptor, &error);
        INFO(error); REQUIRE(reference);
        descriptor.library = builtin.get();
        descriptor.fragment_function = "almetal_world_light_map_blur_branchless_fragment";
        descriptor.fragment_bool_constants = {{10, true}};
        descriptor.label = "Built-in AO blur FC10 enabled";
        specialized = ALMetalRenderPipeline::create(*device, descriptor, &error);
        INFO(error); REQUIRE(specialized);
        descriptor.fragment_function = "almetal_world_light_map_blur_fragment";
        descriptor.fragment_bool_constants.clear();
        descriptor.label = "Built-in AO blur unmodified fallback";
        fallback = ALMetalRenderPipeline::create(*device, descriptor, &error);
        INFO(error); REQUIRE(fallback);
        ALMetalSamplerDescriptor sampler;
        sampler.min_filter = sampler.mag_filter = ALMetalSamplerFilter::nearest;
        sampler.mip_filter = ALMetalSamplerMipFilter::none;
        sampler.address_s = sampler.address_t = ALMetalSamplerAddressMode::clamp_to_edge;
        point = ALMetalSamplerState::create(*device, sampler, &error);
        INFO(error); REQUIRE(point);
    }

    std::unique_ptr<ALMetalTexture> texture(ALMetalPixelFormat format, unsigned width, unsigned height)
    {
        ALMetalTextureDescriptor descriptor;
        descriptor.format = format; descriptor.width = width; descriptor.height = height;
        descriptor.usage = ALMetalTextureUsage::shader_read;
        auto value = ALMetalTexture::create(*device, descriptor, &error);
        INFO(error); REQUIRE(value); return value;
    }

    std::unique_ptr<ALMetalRenderTarget> target(unsigned width, unsigned height)
    {
        ALMetalRenderTargetDescriptor descriptor;
        descriptor.width = width; descriptor.height = height;
        descriptor.colors[0].format = ALMetalPixelFormat::rg8_unorm;
        auto value = ALMetalRenderTarget::create(*device, descriptor, &error);
        INFO(error); REQUIRE(value); return value;
    }

    void axis(ALMetalCommandBuffer& command, const ALMetalRenderPipeline& pipeline,
              ALMetalRenderTarget& destination, const ALMetalTexture& input,
              const ALMetalTexture& normal, const ALMetalTexture& depth,
              const ALMetalWorldLightMapConstants& constants, bool vertical)
    {
        ALMetalRenderPassConfig config;
        config.colors[0].load = ALMetalLoadAction::clear;
        config.colors[0].store = ALMetalStoreAction::store;
        auto pass = destination.makeRenderPass(config, &error); REQUIRE(pass);
        auto encoder = ALMetalRenderEncoder::begin(command, *pass,
            vertical ? "AO equivalence vertical RG8" : "AO equivalence horizontal RG8", &error);
        INFO(error); REQUIRE(encoder);
        const float delta[4] = {vertical ? 0.f : 1.f, vertical ? 1.f : 0.f, 0.f, 0.f};
        REQUIRE(encoder->setPipeline(pipeline, &error));
        REQUIRE(encoder->setViewport({0,0,constants.screen[0],constants.screen[1],0,1}, &error));
        REQUIRE(encoder->setScissor({0,0,unsigned(constants.screen[0]),unsigned(constants.screen[1])}, &error));
        REQUIRE(encoder->setCullMode(ALMetalCullMode::none, &error));
        REQUIRE(encoder->setFragmentBytes(0, &constants, sizeof(constants), &error));
        REQUIRE(encoder->setFragmentBytes(1, delta, sizeof(delta), &error));
        REQUIRE(encoder->setFragmentTexture(0, &input, &error));
        REQUIRE(encoder->setFragmentTexture(1, &normal, &error));
        REQUIRE(encoder->setFragmentTexture(2, &depth, &error));
        REQUIRE(encoder->setFragmentSampler(0, point.get(), &error));
        REQUIRE(encoder->draw(ALMetalPrimitiveType::triangle, 0, 3, 1, &error));
        REQUIRE(encoder->end(&error));
    }

    Pixels read(const ALMetalTexture& texture, unsigned width, unsigned height)
    {
        Pixels result(std::size_t(width) * height * 2);
        REQUIRE(texture.readback(*device, 0, 0, {}, result.data(), width * 2, &error));
        return result;
    }

    void compare(unsigned width, unsigned height, bool reverse, bool high_normal,
                 const Kernel& kernel, Guides guides)
    {
        CAPTURE(width, height, reverse, high_normal, kernel.name, int(guides));
        const auto constants = constantsFor(width, height, reverse, high_normal, kernel);
        const bool eligible = almetalWorldLightMapBranchlessBlurEligible(constants);
        if (width == 1 || height == 1 || kernel.scale == 64.f) CHECK_FALSE(eligible);
        if (width >= 17 && height >= 17 && kernel.scale == 2.1f) CHECK(eligible);
        ++cases; eligible ? ++selected : ++declined;
        auto raw = texture(ALMetalPixelFormat::rg8_unorm, width, height);
        auto normal = texture(high_normal ? ALMetalPixelFormat::rgba16_unorm
                                         : ALMetalPixelFormat::rgb10a2_unorm, width, height);
        // Authored scalar device depths use identical float values to a
        // sampled depth plane. This fixture isolates the blur, not G-buffer
        // rasterization or depth/stencil attachment ownership.
        auto depth = texture(ALMetalPixelFormat::r32_float, width, height);
        auto command = device->makeCommandBuffer("Independent AO blur correctness inputs and axes", &error);
        INFO(error); REQUIRE(command);
        const std::size_t count = std::size_t(width) * height;
        Pixels input(count * 2);
        std::vector<float> depths(count);
        std::vector<std::uint32_t> packed(count);
        std::vector<std::array<std::uint16_t, 4>> unpacked(count);
        for (unsigned y = 0; y < height; ++y) for (unsigned x = 0; x < width; ++x)
        {
            const auto index = std::size_t(y) * width + x;
            input[2 * index] = std::uint8_t((37 * x + 53 * y + 19) & 255);
            input[2 * index + 1] = std::uint8_t((13 * x) ^ (71 * y) ^ (3 * x * y));
            float value = .5f;
            if (guides == Guides::discontinuities)
                value = x < width / 2 ? .25f : (y < height / 2 ? .65f : .9f);
            const bool sky = guides == Guides::sky || (guides == Guides::discontinuities &&
                (x == 0 || y == 0 || x + 1 == width || y + 1 == height || (x + 2 * y) % 13 == 0));
            if (sky) value = 1.f;
            depths[index] = reverse ? 1.f - value : value;
            constexpr std::array<unsigned, 4> oct_x{512, 171, 853, 1023};
            constexpr std::array<unsigned, 4> oct_y{512, 853, 171, 0};
            const unsigned normal_index = guides == Guides::flat ? 0 : (x + y) % 4;
            const auto nx = oct_x[normal_index], ny = oct_y[normal_index];
            packed[index] = nx | (ny << 10) | (511u << 20) | (3u << 30);
            unpacked[index] = {std::uint16_t((nx * 65535u + 511u) / 1023u),
                std::uint16_t((ny * 65535u + 511u) / 1023u), 32768, 65535};
        }
        REQUIRE(raw->upload(*command, 0, 0, {}, input.data(), width * 2, &error));
        REQUIRE(depth->upload(*command, 0, 0, {}, depths.data(), width * sizeof(float), &error));
        if (high_normal)
            REQUIRE(normal->upload(*command, 0, 0, {}, unpacked.data(), width * 8, &error));
        else REQUIRE(normal->upload(*command, 0, 0, {}, packed.data(), width * 4, &error));
        auto reference_h = target(width, height), reference_v = target(width, height);
        auto candidate_h = target(width, height), candidate_v = target(width, height);
        axis(*command, *reference, *reference_h, *raw, *normal, *depth, constants, false);
        axis(*command, *reference, *reference_v, *reference_h->colorTexture(0), *normal, *depth, constants, true);
        const auto& candidate = eligible ? *specialized : *fallback;
        axis(*command, candidate, *candidate_h, *raw, *normal, *depth, constants, false);
        axis(*command, candidate, *candidate_v, *candidate_h->colorTexture(0), *normal, *depth, constants, true);
        REQUIRE(command->commitAndWait(&error)); INFO(error);
        const auto rh = read(*reference_h->colorTexture(0), width, height);
        const auto rv = read(*reference_v->colorTexture(0), width, height);
        const auto ch = read(*candidate_h->colorTexture(0), width, height);
        const auto cv = read(*candidate_v->colorTexture(0), width, height);
        identical(read(*raw, width, height), input, width, "unchanged raw RG8");
        identical(ch, rh, width, "horizontal RG8");
        identical(cv, rv, width, "vertical RG8");
        std::size_t red_changes = 0;
        for (std::size_t index = 0; index < count; ++index)
            red_changes += rh[2 * index] != input[2 * index] || rv[2 * index] != input[2 * index] ||
                ch[2 * index] != input[2 * index] || cv[2 * index] != input[2 * index];
        CHECK(red_changes == 0);
        if (guides == Guides::sky || kernel.scale == 0.f)
        {
            identical(rh, input, width, "reference sky/zero horizontal");
            identical(rv, input, width, "reference sky/zero vertical");
        }
        if (eligible && guides == Guides::flat && std::strcmp(kernel.name, "positive") == 0)
        {
            std::size_t green_changes = 0;
            for (std::size_t index = 0; index < count; ++index)
                green_changes += rh[2 * index + 1] != input[2 * index + 1];
            CHECK(green_changes > 0); // Selected candidate is tested on actual nontrivial filtering.
        }
    }
};
}

TEST_CASE("almetal: AO blur keeps frozen raw horizontal and vertical RG8 bytes",
          "[almetal][ao-blur-equivalence]")
{
    @autoreleasepool
    {
        Fixture fixture;
        constexpr std::array<std::array<unsigned, 2>, 6> dimensions{{
            {1,1}, {1,7}, {7,1}, {3,5}, {17,19}, {32,24}}};
        for (const auto& extent : dimensions) for (bool reverse : {false,true})
        for (bool high_normal : {false,true}) for (const auto& kernel : kernels)
        for (const auto guides : {Guides::flat, Guides::discontinuities})
            fixture.compare(extent[0], extent[1], reverse, high_normal, kernel, guides);
        for (bool reverse : {false,true}) for (bool high_normal : {false,true})
            fixture.compare(32, 24, reverse, high_normal, kernels[0], Guides::sky);
        CHECK(fixture.selected > 0); CHECK(fixture.declined > 0);
        std::cout << "AO blur exact RG8 cases=" << fixture.cases << ", FC10 on=" << fixture.selected
                  << ", host fallback=" << fixture.declined << "; correctness only, no timing\n";
    }
}

TEST_CASE("almetal: AO blur host eligibility rejects unsafe constants before specialization",
          "[almetal][ao-blur-equivalence][ao-blur-eligibility]")
{
    const auto ordinary = constantsFor(32, 24, false, false, kernels[0]);
    REQUIRE(almetalWorldLightMapBranchlessBlurEligible(ordinary));
    auto invalid = ordinary;
    invalid.screen[0] = 0.f; CHECK_FALSE(almetalWorldLightMapBranchlessBlurEligible(invalid));
    invalid = ordinary; invalid.screen[1] = 1.f;
    CHECK_FALSE(almetalWorldLightMapBranchlessBlurEligible(invalid));
    invalid = ordinary; invalid.screen[0] = float((1u << 22) + 1u);
    CHECK_FALSE(almetalWorldLightMapBranchlessBlurEligible(invalid));
    invalid = ordinary; invalid.blur[0] = 64.f;
    CHECK_FALSE(almetalWorldLightMapBranchlessBlurEligible(invalid));
    for (float value : {std::numeric_limits<float>::quiet_NaN(),
                        std::numeric_limits<float>::infinity(),
                        -std::numeric_limits<float>::infinity(),
                        std::numeric_limits<float>::max()})
    {
        CAPTURE(value);
        invalid = ordinary; invalid.blur[0] = value;
        CHECK_FALSE(almetalWorldLightMapBranchlessBlurEligible(invalid));
        invalid = ordinary; invalid.blur[1] = value;
        CHECK_FALSE(almetalWorldLightMapBranchlessBlurEligible(invalid));
        invalid = ordinary; invalid.blur_taps[3][2] = value;
        CHECK_FALSE(almetalWorldLightMapBranchlessBlurEligible(invalid));
        invalid = ordinary; invalid.inverse_projection[0] = value;
        CHECK_FALSE(almetalWorldLightMapBranchlessBlurEligible(invalid));
    }
    // Exactly representable reach2*scale: reach+1 must be strictly below24.
    const Kernel below{"below reach margin", 11.f, {1,1,1,1}, {0,0,1,1}};
    const Kernel equal{"equal reach margin", 11.5f, {1,1,1,1}, {0,0,1,1}};
    const Kernel above{"above reach margin", 12.f, {1,1,1,1}, {0,0,1,1}};
    CHECK(almetalWorldLightMapBranchlessBlurEligible(constantsFor(32,24,false,false,below)));
    CHECK_FALSE(almetalWorldLightMapBranchlessBlurEligible(constantsFor(32,24,false,false,equal)));
    CHECK_FALSE(almetalWorldLightMapBranchlessBlurEligible(constantsFor(32,24,false,false,above)));
}
