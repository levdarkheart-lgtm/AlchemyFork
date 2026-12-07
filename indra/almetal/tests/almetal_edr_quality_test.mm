/**
 * @file almetal_edr_quality_test.mm
 * @brief Selected AA, sharpening and presentation effects retain linear EDR data.
 * $LicenseInfo:firstyear=2026&license=viewerlgpl$
 * Copyright (C) 2026, Alchemy Viewer Project
 * Licensed under the GNU Lesser General Public License version 2.1 only.
 * $/LicenseInfo$
 */
#include "../almetalworld.h"
#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <memory>
#include <vector>

namespace
{
using Pixel = std::array<float, 4>;
using Pixels = std::vector<Pixel>;
constexpr unsigned W = 48, H = 32;
constexpr float HEADROOM = 4.f;

float decode(float value)
{
    return value <= .04045f ? value / 12.92f
        : std::pow((value + .055f) / 1.055f, 2.4f);
}

// One binary16 store quantum, with a small allowance for the native transfer
// function approximation. No pre-existing SDR oracle/tolerance is changed.
float tolerance(float value)
{
    int exponent = 0;
    std::frexp(std::max(std::abs(value), std::ldexp(1.f, -14)), &exponent);
    return std::ldexp(1.f, exponent - 11) + 2.e-5f;
}

void checkPixel(const Pixel& actual, const Pixel& expected)
{
    for (unsigned c = 0; c < 4; ++c)
    {
        CAPTURE(c, actual[c], expected[c]);
        CHECK(std::isfinite(actual[c]));
        CHECK(std::abs(actual[c] - expected[c]) <= tolerance(expected[c]));
    }
}

void checkRange(const Pixels& values, float maximum = HEADROOM)
{
    bool finite = true, bounded = true;
    for (const auto& value : values)
    {
        for (float channel : value) finite &= std::isfinite(channel);
        for (unsigned c = 0; c < 3; ++c)
            bounded &= value[c] >= 0.f && value[c] <= maximum;
    }
    CHECK(finite);
    CHECK(bounded);
}

float peak(const Pixels& values)
{
    float result = 0.f;
    for (const auto& value : values)
        result = std::max({result, value[0], value[1], value[2]});
    return result;
}

unsigned changedRGB(const Pixels& before, const Pixels& after)
{
    REQUIRE(before.size() == after.size());
    unsigned changed = 0;
    for (unsigned p = 0; p < before.size(); ++p)
        if (std::abs(before[p][0] - after[p][0]) > .004f ||
            std::abs(before[p][1] - after[p][1]) > .004f ||
            std::abs(before[p][2] - after[p][2]) > .004f) ++changed;
    return changed;
}

Pixels stairEdge()
{
    Pixels result(W * H);
    for (unsigned y = 0; y < H; ++y)
        for (unsigned x = 0; x < W; ++x)
            result[y * W + x] = y > x / 2 + 3
                ? Pixel{3.f, 2.f, 1.25f, .375f}
                : Pixel{.125f, .25f, .375f, .375f};
    return result;
}

struct Fixture
{
    std::string error;
    std::unique_ptr<ALMetalDevice> device;
    std::unique_ptr<ALMetalWorldGBufferRenderer> world;

    Fixture()
    {
        device = ALMetalDevice::create(&error); INFO(error); REQUIRE(device);
        world = ALMetalWorldGBufferRenderer::create(*device, 1, &error);
        INFO(error); REQUIRE(world);
        auto data = ALMetalWorldFrameData::create(*device, &error); REQUIRE(data);
        data->beginFrame(1); world->setFrameData(std::move(data));
    }
    ~Fixture()
    {
        if (world) world->cancelCommandBatch();
        if (device) device->waitUntilIdle();
    }

    std::unique_ptr<ALMetalRenderTarget> source(
        const Pixels& values, ALMetalPixelFormat format = ALMetalPixelFormat::rgba16_float)
    {
        REQUIRE(values.size() == W * H);
        ALMetalRenderTargetDescriptor descriptor;
        descriptor.width = W; descriptor.height = H;
        descriptor.colors[0].format = format;
        descriptor.label = "EDR quality actual post-processing input";
        auto result = ALMetalRenderTarget::create(*device, descriptor, &error);
        INFO(error); REQUIRE(result);
        auto command = device->makeCommandBuffer("EDR quality source upload", &error);
        REQUIRE(command);
        if (format == ALMetalPixelFormat::rgba16_float)
        {
            std::vector<__fp16> half(values.size() * 4);
            for (unsigned p = 0; p < values.size(); ++p)
                for (unsigned c = 0; c < 4; ++c) half[p * 4 + c] = values[p][c];
            REQUIRE(const_cast<ALMetalTexture*>(result->colorTexture(0))->upload(
                *command, 0, 0, {}, half.data(), W * 8, &error));
        }
        else
        {
            REQUIRE(format == ALMetalPixelFormat::rgba8_unorm);
            std::vector<std::uint8_t> bytes(values.size() * 4);
            for (unsigned p = 0; p < values.size(); ++p)
                for (unsigned c = 0; c < 4; ++c)
                    bytes[p * 4 + c] = std::lround(values[p][c] * 255.f);
            REQUIRE(const_cast<ALMetalTexture*>(result->colorTexture(0))->upload(
                *command, 0, 0, {}, bytes.data(), W * 4, &error));
        }
        REQUIRE(command->commitAndWait(&error)); INFO(error);
        return result;
    }

    std::unique_ptr<ALMetalTexture> depth()
    {
        ALMetalTextureDescriptor descriptor;
        descriptor.format = ALMetalPixelFormat::depth32_float;
        descriptor.width = W; descriptor.height = H;
        descriptor.storage = ALMetalStorageMode::private_gpu;
        descriptor.usage = ALMetalTextureUsage::shader_read;
        descriptor.label = "EDR quality real RLVa depth input";
        auto result = ALMetalTexture::create(*device, descriptor, &error);
        INFO(error); REQUIRE(result);
        const std::vector<float> values(W * H, .5f);
        auto command = device->makeCommandBuffer("EDR RLVa depth upload", &error);
        REQUIRE(command);
        REQUIRE(result->upload(*command, 0, 0, {}, values.data(), W * sizeof(float), &error));
        REQUIRE(command->commitAndWait(&error)); INFO(error);
        return result;
    }

    ALMetalWorldRlvSphereScene sphere(
        const ALMetalRenderTarget& source, const ALMetalTexture& depth)
    {
        ALMetalWorldRlvSphereScene result;
        result.linear_display = true;
        result.source = &source; result.depth_texture = &depth;
        result.inverse_projection[0] = result.inverse_projection[5] =
            result.inverse_projection[10] = result.inverse_projection[15] = 1.f;
        // The entire reconstructed view lies past the upper distance limit.
        // This exercises the actual depth/projection/sphere owner while making
        // the selected effect's strength independent of sample position.
        result.origin[0] = 100.f; result.origin[3] = 1.f;
        result.distance_value[0] = result.distance_value[2] = 1.f;
        result.distance_value[1] = 0.f; result.distance_value[3] = 1.f;
        result.extend_max = true;
        return result;
    }

    Pixels read(const ALMetalRenderTarget& target, unsigned width = W, unsigned height = H)
    {
        const auto* texture = target.colorTexture(0); REQUIRE(texture);
        const auto& descriptor = texture->descriptor();
        REQUIRE(descriptor.width == width); REQUIRE(descriptor.height == height);
        const unsigned stride = width * texture->bytesPerBlock();
        std::vector<std::uint8_t> bytes(stride * height);
        REQUIRE(texture->readback(*device, 0, 0, {}, bytes.data(), stride, &error));
        INFO(error);
        Pixels result(width * height);
        for (unsigned p = 0; p < result.size(); ++p)
        {
            if (descriptor.format == ALMetalPixelFormat::rgba16_float)
            {
                for (unsigned c = 0; c < 4; ++c)
                {
                    __fp16 value;
                    std::memcpy(&value, bytes.data() + p * 8 + c * 2, 2);
                    result[p][c] = value;
                }
            }
            else if (descriptor.format == ALMetalPixelFormat::rgb10a2_unorm)
            {
                std::uint32_t value;
                std::memcpy(&value, bytes.data() + p * 4, 4);
                result[p] = {float(value & 1023u) / 1023.f,
                    float((value >> 10) & 1023u) / 1023.f,
                    float((value >> 20) & 1023u) / 1023.f,
                    float(value >> 30) / 3.f};
            }
            else
            {
                REQUIRE((descriptor.format == ALMetalPixelFormat::rgba8_unorm ||
                         descriptor.format == ALMetalPixelFormat::bgra8_unorm));
                const bool bgra = descriptor.format == ALMetalPixelFormat::bgra8_unorm;
                result[p] = {bytes[p * 4 + (bgra ? 2 : 0)] / 255.f,
                    bytes[p * 4 + 1] / 255.f,
                    bytes[p * 4 + (bgra ? 0 : 2)] / 255.f,
                    bytes[p * 4 + 3] / 255.f};
            }
        }
        return result;
    }

    Pixels floatOutput(std::unique_ptr<ALMetalRenderTarget> result)
    {
        INFO(error); REQUIRE(result);
        REQUIRE(result->descriptor().colors[0].format == ALMetalPixelFormat::rgba16_float);
        return read(*result);
    }

    ALMetalWorldPresentationScene presentation(const ALMetalRenderTarget& source)
    {
        ALMetalWorldPresentationScene result;
        result.source = &source; result.edr_output = true;
        result.edr_headroom = HEADROOM;
        result.output_width = W; result.output_height = H;
        return result;
    }

    Pixels present(const ALMetalWorldPresentationScene& scene)
    {
        error.clear();
        return floatOutput(world->renderPresentationPost(scene, &error));
    }
};
}

TEST_CASE("EDR FXAA keeps all selected quality presets and filters HDR edges",
          "[almetal][edr-quality][fxaa]")
{
    Fixture f;
    const auto authored = stairEdge();
    auto source = f.source(authored);
    auto white = f.source(Pixels(W * H, {1, 1, 1, .375f}));
    for (unsigned quality = 0; quality < 4; ++quality)
    {
        CAPTURE(quality);
        const auto actual = f.floatOutput(f.world->renderFXAA(*source, quality, &f.error, true));
        checkRange(actual);
        CHECK(changedRGB(authored, actual) > 0);
        CHECK(peak(actual) > 1.f);
        const auto neutral = f.floatOutput(f.world->renderFXAA(*white, quality, &f.error, true));
        for (unsigned c = 0; c < 3; ++c) CHECK(neutral[W * H / 2][c] == 1.f);
        // FXAA carries center luminance in alpha, not original cutout coverage.
        CHECK(std::isfinite(actual[W * H / 2][3]));
    }
}

TEST_CASE("EDR SMAA retains edge weight and stencil work at every quality",
          "[almetal][edr-quality][smaa]")
{
    Fixture f;
    const auto authored = stairEdge();
    auto source = f.source(authored);
    for (unsigned quality = 0; quality < 4; ++quality)
    {
        CAPTURE(quality);
        ALMetalWorldSMAAIntermediates intermediates;
        ALMetalWorldSMAAScene scene;
        scene.source = source.get(); scene.quality = quality;
        scene.linear_display = true; scene.use_stencil = (quality & 1u) != 0;
        scene.intermediates = &intermediates;
        const auto actual = f.floatOutput(f.world->renderSMAA(scene, &f.error));
        REQUIRE(intermediates.edges); REQUIRE(intermediates.weights);
        CHECK(intermediates.edges->descriptor().colors[0].format == ALMetalPixelFormat::rgba8_unorm);
        CHECK(intermediates.weights->descriptor().colors[0].format == ALMetalPixelFormat::rgba8_unorm);
        const auto edges = f.read(*intermediates.edges);
        const auto weights = f.read(*intermediates.weights);
        CHECK(std::any_of(edges.begin(), edges.end(), [](const Pixel& p) { return p[0] > 0 || p[1] > 0; }));
        CHECK(std::any_of(weights.begin(), weights.end(), [](const Pixel& p) {
            return std::max({p[0], p[1], p[2], p[3]}) > 0; }));
        CHECK(changedRGB(authored, actual) > 0);
        CHECK(peak(actual) > 1.f);
        checkRange(actual);
        CHECK(std::all_of(actual.begin(), actual.end(), [](const Pixel& p) { return p[3] == .375f; }));
    }
}

TEST_CASE("EDR SMAA neighborhood blends actual linear color and straight coverage",
          "[almetal][edr-quality][smaa][linear-blend]")
{
    Fixture f;
    Pixels authored(W * H), authored_weights(W * H, {0, 0, 0, 0});
    for (unsigned y = 0; y < H; ++y)
        for (unsigned x = 0; x < W; ++x)
            authored[y * W + x] = x < W / 2
                ? Pixel{0, 0, 0, .25f} : Pixel{4, 2, 1, .75f};
    const unsigned center = (H / 2) * W + W / 2;
    // Equal horizontal contributions sample one texel to either side.
    authored_weights[center][2] = 1.f;
    authored_weights[center + 1][3] = 1.f;
    auto source = f.source(authored);
    auto weights = f.source(authored_weights, ALMetalPixelFormat::rgba8_unorm);
    ALMetalWorldSMAANeighborhoodScene scene;
    scene.source = source.get(); scene.weights = weights.get(); scene.linear_display = true;
    const auto actual = f.floatOutput(f.world->renderSMAANeighborhood(scene, &f.error));
    checkPixel(actual[center], {2, 1, .5f, .5f});
    checkPixel(actual[center + 8], {4, 2, 1, .75f});
    checkPixel(actual[center - 8], {0, 0, 0, .25f});
}

TEST_CASE("EDR CAS sharpens nonconstant HDR detail without flattening highlights",
          "[almetal][edr-quality][cas]")
{
    Fixture f;
    Pixels authored(W * H);
    for (unsigned y = 0; y < H; ++y)
        for (unsigned x = 0; x < W; ++x)
        {
            const float value = 2.f + .5f * std::sin(x * .7f) * std::cos(y * .6f);
            authored[y * W + x] = {value, value * .75f, value * .5f, .375f};
        }
    auto source = f.source(authored);
    const auto uploaded = f.read(*source);
    const auto actual = f.floatOutput(f.world->renderCAS(*source, .8f, &f.error, HEADROOM));
    checkRange(actual);
    CHECK(peak(actual) > 1.f);
    CHECK(changedRGB(uploaded, actual) > 0);
    CHECK(std::all_of(actual.begin(), actual.end(), [](const Pixel& p) { return p[3] == 0.f; }));
    auto white = f.source(Pixels(W * H, {1, 1, 1, .375f}));
    const auto neutral = f.floatOutput(f.world->renderCAS(*white, .8f, &f.error, HEADROOM));
    checkPixel(neutral[W * H / 2], {1, 1, 1, 0});
}

TEST_CASE("EDR final presentation retains authored lens vignette CVD and preview effects",
          "[almetal][edr-quality][presentation]")
{
    Fixture f;
    auto source = f.source(Pixels(W * H, {2.f, .5f, .25f, .375f}));
    const auto ordinary_scene = f.presentation(*source);
    const auto ordinary = f.present(ordinary_scene);
    checkPixel(ordinary[0], {2, .5f, .25f, .375f});
    auto white = f.source(Pixels(W * H, {1, 1, 1, .375f}));
    checkPixel(f.present(f.presentation(*white))[0], {1, 1, 1, .375f});
    const unsigned center = (H / 2) * W + W / 2;

    SECTION("lens masks corners while the HDR center and alpha survive")
    {
        auto scene = ordinary_scene;
        scene.lens_distortion_amount = 1.f;
        scene.lens_distortion_k[0] = .5f; scene.lens_distortion_k[1] = .25f;
        scene.lens_distortion_scale = 2.f;
        const auto actual = f.present(scene);
        checkPixel(actual[0], {0, 0, 0, .375f});
        checkPixel(actual[center], {2, .5f, .25f, .375f});
        CHECK(changedRGB(ordinary, actual) > 0);
    }
    SECTION("vignette authored tint is decoded once and does not scale SDR white")
    {
        auto scene = ordinary_scene;
        scene.vignette_amount = 1.f; scene.vignette_radius = .7f;
        scene.vignette_softness = .3f;
        scene.vignette_outer_color[0] = .5f;
        scene.vignette_outer_color[1] = .25f;
        scene.vignette_outer_color[2] = .125f;
        const auto actual = f.present(scene);
        checkPixel(actual[0], {decode(.5f), decode(.25f), decode(.125f), .375f});
        checkPixel(actual[center], {2, .5f, .25f, .375f});
        CHECK(changedRGB(ordinary, actual) > 0);
    }
    SECTION("CVD compensation acts on linear HDR instead of clamping its input")
    {
        auto scene = ordinary_scene;
        scene.cvd_mode = 1; scene.cvd_amount = 1.f;
        const auto actual = f.present(scene);
        const float red_error = 2.f - (2.f * .152286f + .5f * 1.052583f - .25f * .204868f);
        const float green_error = .5f - (2.f * .114503f + .5f * .786281f + .25f * .099216f);
        checkPixel(actual[center], {2.f, .5f + red_error * .7f + green_error,
            .25f + red_error * .7f, .375f});
        CHECK(changedRGB(ordinary, actual) > 0);
        checkRange(actual);
    }
    SECTION("CVD preview remains selected and keeps linear luminance")
    {
        auto scene = ordinary_scene; scene.preview_mode = 4;
        const auto actual = f.present(scene);
        const float luminance = 2.f * .2126f + .5f * .7152f + .25f * .0722f;
        checkPixel(actual[center], {luminance, luminance, luminance, .375f});
        CHECK(changedRGB(ordinary, actual) > 0);
    }
    SECTION("final CVD compensation cannot exceed available display headroom")
    {
        auto bright = f.source(Pixels(W * H, {3.75f, 3.75f, .25f, .375f}));
        auto scene = f.presentation(*bright);
        scene.cvd_mode = 3; scene.cvd_amount = 1.f;
        const auto actual = f.present(scene);
        checkRange(actual);
        // Tritan compensation raises green above4 for this in-range input.
        // The output boundary must cap it at headroom, not at SDR white1.
        CHECK(actual[center][1] == HEADROOM);
        CHECK(actual[center][3] == .375f);
    }
    SECTION("false-color preview remains an SDR diagnostic palette")
    {
        auto scene = f.presentation(*white); scene.preview_mode = 7;
        const auto actual = f.present(scene);
        checkPixel(actual[center], {1, 1, 1, .375f});
    }
}

TEST_CASE("EDR presentation keeps deterministic grain dither and animation",
          "[almetal][edr-quality][presentation][print]")
{
    Fixture f;
    auto source = f.source(Pixels(W * H, {2.f, 1.f, .5f, .375f}));
    auto scene = f.presentation(*source);
    const auto ordinary = f.present(scene);
    SECTION("grain")
    {
        scene.grain_amount = 1.f; scene.grain_style = 1;
        scene.grain_size = 3.f; scene.grain_range = .5f;
        scene.grain_animated = false;
    }
    SECTION("dither")
    {
        scene.dither_amount = 1.f; scene.dither_bits = 8;
        scene.dither_animated = false;
    }
    const auto frozen = f.present(scene);
    CHECK(frozen == f.present(scene));
    CHECK(frozen != ordinary);
    CHECK(peak(frozen) > 1.f);
    checkRange(frozen);
    scene.grain_animated = true; scene.dither_animated = true; scene.frame_id = 73;
    const auto animated = f.present(scene);
    CHECK(animated != frozen);
    CHECK(std::all_of(animated.begin(), animated.end(), [](const Pixel& p) { return p[3] == .375f; }));
    checkRange(animated);
}

TEST_CASE("EDR references preserve float highlights and decode normalized SDR once",
          "[almetal][edr-quality][reference]")
{
    Fixture f;
    auto current = f.source(Pixels(W * H, {2.f, .75f, .25f, .625f}));
    auto hdr = f.source(Pixels(W * H, {3.f, 1.5f, .5f, .375f}));
    auto hdr_reference = f.world->capturePresentationReference(*hdr, &f.error);
    INFO(f.error); REQUIRE(hdr_reference);
    REQUIRE(hdr_reference->descriptor().colors[0].format == ALMetalPixelFormat::rgba16_float);
    CHECK(f.read(*hdr_reference) == f.read(*hdr));
    auto sdr = f.source(Pixels(W * H, {128.f / 255, 64.f / 255, 32.f / 255, 128.f / 255}),
        ALMetalPixelFormat::rgba8_unorm);
    auto sdr_reference = f.world->capturePresentationReference(*sdr, &f.error);
    INFO(f.error); REQUIRE(sdr_reference);
    REQUIRE(sdr_reference->descriptor().colors[0].format == ALMetalPixelFormat::rgb10a2_unorm);
    Pixel sdr_expected = f.read(*sdr_reference)[0];
    for (unsigned c = 0; c < 3; ++c) sdr_expected[c] = decode(sdr_expected[c]);
    const unsigned left = (H / 2) * W + W / 4;
    const unsigned right = (H / 2) * W + 3 * W / 4;
    for (unsigned mode : {1u, 2u})
    {
        CAPTURE(mode);
        auto scene = f.presentation(*current);
        scene.reference_mode = mode; scene.reference_position = .5f;
        scene.reference_texture = hdr_reference->colorTexture(0);
        const auto hdr_comparison = f.present(scene);
        checkPixel(hdr_comparison[left], {3, 1.5f, .5f, .375f});
        checkPixel(hdr_comparison[right], {2, .75f, .25f, .625f});
        scene.reference_texture = sdr_reference->colorTexture(0);
        const auto sdr_comparison = f.present(scene);
        checkPixel(sdr_comparison[left], sdr_expected);
        checkPixel(sdr_comparison[right], {2, .75f, .25f, .625f});
        checkRange(hdr_comparison); checkRange(sdr_comparison);
    }
}

TEST_CASE("EDR AA CAS and lens keep original late cutout coverage",
          "[almetal][edr-quality][cutout]")
{
    Fixture f;
    auto authored = stairEdge();
    for (unsigned y = 0; y < H; ++y)
        for (unsigned x = 0; x < W; ++x)
            authored[y * W + x][3] = ((x + 3 * y) % 8) / 8.f;
    auto source = f.source(authored);
    auto fxaa = f.world->renderFXAA(*source, 3, &f.error, true);
    INFO(f.error); REQUIRE(fxaa);
    auto cas = f.world->renderCAS(*fxaa, .4f, &f.error, HEADROOM);
    INFO(f.error); REQUIRE(cas);
    const auto sharpened = f.read(*cas);
    CHECK(std::all_of(sharpened.begin(), sharpened.end(),
        [](const Pixel& p) { return p[3] == 0.f; }));
    auto scene = f.presentation(*cas);
    scene.cutout_coverage_texture = source->colorTexture(0);
    scene.lens_distortion_amount = 1.f;
    scene.lens_distortion_k[0] = .5f; scene.lens_distortion_scale = 2.f;
    const auto actual = f.present(scene);
    CHECK(peak(actual) > 1.f);
    checkRange(actual);
    unsigned mismatches = 0;
    for (unsigned p = 0; p < actual.size(); ++p)
        if (actual[p][3] != authored[p][3]) ++mismatches;
    CHECK(mismatches == 0);
}

TEST_CASE("EDR RLVa solid sphere decodes its authored tint once and blends linear highlights",
          "[almetal][edr-quality][rlv-sphere][solid]")
{
    Fixture f;
    auto source = f.source(Pixels(W * H, {3.f,2.f,1.25f,.375f}));
    auto depth = f.depth();
    auto scene = f.sphere(*source, *depth);
    scene.distance_value[0] = scene.distance_value[2] = .5f;
    scene.mode = 0;
    scene.effect[0] = .5f; scene.effect[1] = .25f; scene.effect[2] = .125f;
    const auto actual = f.floatOutput(f.world->renderRlvSphere(scene, &f.error));
    checkPixel(actual[W * H / 2], {
        1.5f + decode(.5f) * .5f,
        1.f + decode(.25f) * .5f,
        .625f + decode(.125f) * .5f, 0.f});
    CHECK(changedRGB(f.read(*source), actual) > 0);
    CHECK(peak(actual) > 1.f);
    checkRange(actual);
    CHECK(std::all_of(actual.begin(), actual.end(), [](const Pixel& p) { return p[3] == 0.f; }));

    // The transfer flag is a typed source contract, not an optional feature
    // fallback: this float input cannot be silently reinterpreted as SDR.
    const auto committed = ALMetalDevice::committedCommandBufferCount();
    scene.linear_display = false;
    CHECK_FALSE(f.world->renderRlvSphere(scene, &f.error));
    CHECK(ALMetalDevice::committedCommandBufferCount() == committed);
}

TEST_CASE("EDR RLVa fixed and variable sphere blur perform work while retaining HDR energy",
          "[almetal][edr-quality][rlv-sphere][blur]")
{
    Fixture f;
    const auto authored = stairEdge();
    auto source = f.source(authored);
    auto constant = f.source(Pixels(W * H, {3.f,2.f,1.25f,.375f}));
    auto depth = f.depth();
    auto scene = f.sphere(*source, *depth);
    Pixels fixed;
    for (unsigned mode : {1u, 2u})
    {
        CAPTURE(mode);
        scene.mode = mode; scene.effect[0] = 7.f;
        const auto actual = f.floatOutput(f.world->renderRlvSphere(scene, &f.error));
        CHECK(changedRGB(authored, actual) > 0);
        CHECK(peak(actual) > 1.f);
        CHECK(std::all_of(actual.begin(), actual.end(), [](const Pixel& p) { return p[3] == 0.f; }));
        checkRange(actual);
        if (mode == 1) fixed = actual;
        else CHECK(changedRGB(fixed, actual) > 0);

        auto constant_scene = scene;
        constant_scene.source = constant.get();
        const auto neutral = f.floatOutput(f.world->renderRlvSphere(constant_scene, &f.error));
        checkPixel(neutral[W * H / 2], {3,2,1.25f,0});
    }
}

TEST_CASE("Developer buffers retain their normalized SDR visualization in an EDR float container",
          "[almetal][edr-quality][debug-buffer]")
{
    Fixture f;
    Pixels authored(W * H);
    for (unsigned p = 0; p < authored.size(); ++p)
        authored[p] = p % 3 == 0 ? Pixel{4,2,.5f,1}
            : p % 3 == 1 ? Pixel{.5f,.25f,.125f,1} : Pixel{-.5f,2,.25f,1};
    auto source = f.source(authored);
    ALMetalWorldDebugBufferScene scene;
    scene.source = source->colorTexture(0); scene.width = W; scene.height = H;
    scene.output_format = ALMetalPixelFormat::rgba8_unorm;
    auto sdr = f.world->renderDebugBuffer(scene, &f.error);
    INFO(f.error); REQUIRE(sdr);
    const auto original = f.read(*sdr);
    scene.output_format = ALMetalPixelFormat::rgba16_float;
    auto floating = f.world->renderDebugBuffer(scene, &f.error);
    INFO(f.error); REQUIRE(floating);
    const auto actual = f.read(*floating);
    checkRange(actual, 1.f);
    for (unsigned p = 0; p < actual.size(); ++p)
    {
        for (unsigned c = 0; c < 3; ++c)
            CHECK(std::abs(actual[p][c] - decode(original[p][c])) < .006f);
        CHECK(actual[p][3] == 1.f);
    }
    checkPixel(actual[1], {decode(.5f),decode(.25f),decode(.125f),1});
    const auto presented = f.present(f.presentation(*floating));
    checkPixel(presented[1], actual[1]);
    CHECK(peak(presented) <= 1.f);
}

TEST_CASE("Legacy glow retains its original display addition and is decoded once for EDR storage",
          "[almetal][edr-quality][legacy-glow]")
{
    Fixture f;
    const Pixel encoded{64.f/255.f,96.f/255.f,128.f/255.f,128.f/255.f};
    const Pixel glow_value{16.f/255.f,24.f/255.f,32.f/255.f,0};
    auto sdr_source = f.source(Pixels(W * H, encoded), ALMetalPixelFormat::rgba8_unorm);
    auto glow = f.source(Pixels(W * H, glow_value), ALMetalPixelFormat::rgba8_unorm);
    auto sdr = f.world->combineLegacyGlow(*sdr_source, *glow, &f.error);
    INFO(f.error); REQUIRE(sdr);
    const auto expected = f.read(*sdr);
    auto linear_values = f.read(*sdr_source);
    for (auto& pixel : linear_values)
        for (unsigned c = 0; c < 3; ++c) pixel[c] = decode(pixel[c]);
    auto linear_source = f.source(linear_values);
    const auto actual = f.floatOutput(f.world->combineLegacyGlow(*linear_source, *glow, &f.error));
    for (unsigned p = 0; p < actual.size(); ++p)
        for (unsigned c = 0; c < 4; ++c)
        {
            const float reference = c < 3 ? decode(expected[p][c]) : expected[p][c];
            // One half input store and the encoded/linear conversion pair
            // precede the output half store; normalized SDR bytes stay exact.
            CHECK(std::abs(actual[p][c] - reference) <= 2.f * tolerance(reference));
        }
    checkRange(actual, 1.f);

    // This is explicitly the legacy normalized creative path: a float
    // container does not turn its clamped post-display glow into scene HDR.
    for (auto& pixel : linear_values) pixel[0] = 2.f;
    auto bright = f.source(linear_values);
    const auto clipped = f.floatOutput(f.world->combineLegacyGlow(*bright, *glow, &f.error));
    CHECK(clipped[W * H / 2][0] == 1.f);
    checkRange(clipped, 1.f);
}

TEST_CASE("EDR normalized and float reference edges interpolate in the same linear domain",
          "[almetal][edr-quality][reference][ppd804]")
{
    Fixture f;
    auto current = f.source(Pixels(W * H, {2.f,.75f,.25f,1.f}));
    Pixels edge(W * H);
    for (unsigned y = 0; y < H; ++y)
        for (unsigned x = 0; x < W; ++x)
        {
            const float value = x < W / 2 + 1 ? 0.f : 1.f;
            edge[y * W + x] = {value,value,value,1.f};
        }
    // At black and white the two storage encodings are exactly equivalent.
    // Fractional gathers must therefore agree without inferring an HDR curve
    // or copying the production warp/interpolation implementation.
    auto normalized = f.source(edge, ALMetalPixelFormat::rgba8_unorm);
    auto floating = f.source(edge);
    for (unsigned variant = 0; variant < 3; ++variant)
    {
        CAPTURE(variant);
        auto scene = f.presentation(*current);
        scene.reference_mode = variant == 1 ? 2 : 1;
        scene.reference_position = .8f;
        unsigned width = W;
        if (variant == 0) scene.output_width = width = W - 1;
        if (variant == 2)
        {
            scene.lens_distortion_amount = 1.f;
            scene.lens_distortion_k[0] = .15f;
            scene.lens_distortion_scale = .75f;
        }
        scene.reference_texture = floating->colorTexture(0);
        auto float_result = f.world->renderPresentationPost(scene, &f.error);
        INFO(f.error); REQUIRE(float_result);
        const auto expected = f.read(*float_result, width, H);
        scene.reference_texture = normalized->colorTexture(0);
        auto sdr_result = f.world->renderPresentationPost(scene, &f.error);
        INFO(f.error); REQUIRE(sdr_result);
        const auto actual = f.read(*sdr_result, width, H);
        unsigned fractional = 0;
        float largest_difference = 0.f;
        for (unsigned p = 0; p < expected.size(); ++p)
        {
            for (unsigned c = 0; c < 3; ++c)
                largest_difference = std::max(largest_difference,
                    std::abs(actual[p][c] - expected[p][c]));
            if (expected[p][0] > .05f && expected[p][0] < .95f) ++fractional;
        }
        CHECK(fractional > 0);
        // The small allowance is for the float path's encoded artistic-effects
        // transfer pair and half stores. Decode-after-filter is off by~.286 at
        // a .5 black/white gather, far beyond this numerical tolerance.
        CHECK(largest_difference < .004f);
        checkRange(actual); checkRange(expected);
        if (variant == 1)
        {
            const unsigned center = (H / 2) * W + W / 4;
            CHECK(std::abs(expected[center][0] - .5f) < .003f);
            CHECK(std::abs(actual[center][0] - .5f) < .003f);
        }
    }
}
