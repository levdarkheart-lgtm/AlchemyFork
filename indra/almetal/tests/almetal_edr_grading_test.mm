/**
 * @file almetal_edr_grading_test.mm
 * @brief Artistic controls and headroom continuity through the actual display shader.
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
#include <limits>
#include <vector>

namespace
{
using Pixel = std::array<float, 4>;
using Pixels = std::vector<Pixel>;
constexpr unsigned W = 8, H = 2;

float decode(float value)
{
    return value <= .04045f ? value / 12.92f
        : std::pow((value + .055f) / 1.055f, 2.4f);
}

void configureTone(ALMetalWorldDisplayPostScene& scene, unsigned type, float mix)
{
    scene.tonemap_type = type; scene.tonemap_mix = mix;
    std::fill(std::begin(scene.tonemap_params), std::end(scene.tonemap_params), 0.f);
    if (type == 2 || type == 4) scene.tonemap_params[0] = 1.f;
    if (type == 3) scene.tonemap_params[0] = 16.f;
    if (type == 6)
        std::fill(std::begin(scene.tonemap_params), std::end(scene.tonemap_params), 1.f);
}

void checkBounded(const Pixels& values, float headroom)
{
    for (unsigned p = 0; p < values.size(); ++p)
    {
        for (unsigned c = 0; c < 3; ++c)
        {
            CAPTURE(p, c, values[p][c], headroom);
            CHECK(std::isfinite(values[p][c]));
            CHECK(values[p][c] >= 0.f);
            CHECK(values[p][c] <= headroom + .001f);
        }
        CHECK(values[p][3] == .625f);
    }
}

void checkNear(const Pixels& actual, const Pixels& expected, float tolerance = .006f)
{
    REQUIRE(actual.size() == expected.size());
    for (unsigned p = 0; p < actual.size(); ++p)
        for (unsigned c = 0; c < 3; ++c)
        {
            CAPTURE(p, c, actual[p][c], expected[p][c]);
            CHECK(std::abs(actual[p][c] - expected[p][c]) <= tolerance);
        }
}

enum class LUT { identity, black, white, rotate, affine, tiny_slope };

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

    std::unique_ptr<ALMetalRenderTarget> sourceRow(const std::array<Pixel, W>& row)
    {
        ALMetalRenderTargetDescriptor descriptor;
        descriptor.width = W; descriptor.height = H;
        descriptor.colors[0].format = ALMetalPixelFormat::rgba16_float;
        descriptor.label = "EDR grading authored source";
        auto target = ALMetalRenderTarget::create(*device, descriptor, &error);
        INFO(error); REQUIRE(target);
        std::vector<__fp16> pixels(W * H * 4);
        for (unsigned p = 0; p < W * H; ++p)
            for (unsigned c = 0; c < 4; ++c) pixels[p * 4 + c] = row[p % W][c];
        auto command = device->makeCommandBuffer("EDR grading source upload", &error);
        REQUIRE(command);
        REQUIRE(const_cast<ALMetalTexture*>(target->colorTexture(0))->upload(
            *command, 0, 0, {}, pixels.data(), W * 8, &error));
        REQUIRE(command->commitAndWait(&error)); INFO(error);
        return target;
    }

    std::unique_ptr<ALMetalRenderTarget> source(Pixel value)
    {
        std::array<Pixel, W> row;
        row.fill(value);
        return sourceRow(row);
    }

    std::unique_ptr<ALMetalTexture> lut(LUT kind)
    {
        ALMetalTextureDescriptor descriptor;
        descriptor.type = ALMetalTextureType::texture_2d_array;
        descriptor.format = ALMetalPixelFormat::rgba16_unorm;
        descriptor.width = 2; descriptor.height = 2; descriptor.array_length = 2;
        descriptor.storage = ALMetalStorageMode::private_gpu;
        descriptor.usage = ALMetalTextureUsage::shader_read;
        descriptor.label = "EDR grading authored 2x2x2 LUT";
        auto texture = ALMetalTexture::create(*device, descriptor, &error);
        INFO(error); REQUIRE(texture);
        auto command = device->makeCommandBuffer("EDR artist LUT upload", &error);
        REQUIRE(command);
        for (unsigned z = 0; z < 2; ++z)
        {
            std::array<std::uint16_t, 16> texels{};
            for (unsigned y = 0; y < 2; ++y)
                for (unsigned x = 0; x < 2; ++x)
                {
                    Pixel value{float(x), float(y), float(z), 1.f};
                    if (kind == LUT::black) value = {0, 0, 0, 1};
                    if (kind == LUT::white) value = {1, 1, 1, 1};
                    if (kind == LUT::rotate) value = {float(y), float(z), float(x), 1};
                    if (kind == LUT::affine)
                        value = {.2f + .25f * x, .1f + .5f * y, .3f + .2f * z, 1};
                    if (kind == LUT::tiny_slope)
                        value = {x / 65535.f, y / 65535.f, z / 65535.f, 1};
                    for (unsigned c = 0; c < 4; ++c)
                        texels[(y * 2 + x) * 4 + c] =
                            std::uint16_t(std::lround(value[c] * 65535.f));
                }
            REQUIRE(texture->upload(*command, 0, z, {}, texels.data(), 16, &error));
        }
        REQUIRE(command->commitAndWait(&error)); INFO(error);
        return texture;
    }

    std::unique_ptr<ALMetalTexture> curve()
    {
        ALMetalTextureDescriptor descriptor;
        descriptor.format = ALMetalPixelFormat::rgba16_unorm;
        descriptor.width = 2; descriptor.height = 1;
        descriptor.storage = ALMetalStorageMode::private_gpu;
        descriptor.usage = ALMetalTextureUsage::shader_read;
        descriptor.label = "EDR nonidentity half-slope channel curve";
        auto texture = ALMetalTexture::create(*device, descriptor, &error);
        INFO(error); REQUIRE(texture);
        // The entire function, including its boundary-cell extension, is affine.
        // A clamped boundary sampler loses bright detail; an identity shortcut
        // also cannot satisfy the independent output properties below.
        const std::array<std::uint16_t, 8> values{{16384,16384,16384,65535,
            49151,49151,49151,65535}};
        auto command = device->makeCommandBuffer("EDR artist curve upload", &error);
        REQUIRE(command);
        REQUIRE(texture->upload(*command, 0, 0, {}, values.data(), 16, &error));
        REQUIRE(command->commitAndWait(&error)); INFO(error);
        return texture;
    }

    std::unique_ptr<ALMetalTexture> exposure(float red)
    {
        ALMetalTextureDescriptor descriptor;
        descriptor.format = ALMetalPixelFormat::rgba16_float;
        descriptor.width = 1; descriptor.height = 1;
        descriptor.storage = ALMetalStorageMode::private_gpu;
        descriptor.usage = ALMetalTextureUsage::shader_read;
        descriptor.label = "EDR current frame exposure hint";
        auto texture = ALMetalTexture::create(*device, descriptor, &error);
        INFO(error); REQUIRE(texture);
        const __fp16 values[4] = {__fp16(red), __fp16(31), __fp16(17), __fp16(.875f)};
        auto command = device->makeCommandBuffer("EDR exposure hint upload", &error);
        REQUIRE(command);
        REQUIRE(texture->upload(*command, 0, 0, {}, values, 8, &error));
        REQUIRE(command->commitAndWait(&error)); INFO(error);
        return texture;
    }

    ALMetalWorldDisplayPostScene scene(const ALMetalRenderTarget& source, float headroom = 4.f)
    {
        ALMetalWorldDisplayPostScene result;
        result.source = &source; result.hdr = true;
        result.edr_output = true; result.edr_headroom = headroom;
        result.tonemap_type = 1; result.tonemap_mix = .7f;
        return result;
    }

    Pixels render(ALMetalWorldDisplayPostScene scene)
    {
        error.clear();
        auto result = world->renderDisplayPost(scene, &error); INFO(error); REQUIRE(result);
        const auto* texture = result->colorTexture(0); REQUIRE(texture);
        const auto format = texture->descriptor().format;
        const unsigned stride = W * texture->bytesPerBlock();
        std::vector<std::uint8_t> bytes(stride * H);
        REQUIRE(texture->readback(*device, 0, 0, {}, bytes.data(), stride, &error));
        INFO(error);
        Pixels pixels(W * H);
        for (unsigned p = 0; p < pixels.size(); ++p)
        {
            if (format == ALMetalPixelFormat::rgba16_float)
            {
                for (unsigned c = 0; c < 4; ++c)
                {
                    __fp16 value;
                    std::memcpy(&value, bytes.data() + p * 8 + c * 2, 2);
                    pixels[p][c] = value;
                }
            }
            else
            {
                REQUIRE(format == ALMetalPixelFormat::rgb10a2_unorm);
                std::uint32_t value;
                std::memcpy(&value, bytes.data() + p * 4, 4);
                pixels[p] = {float(value & 1023u) / 1023.f,
                    float((value >> 10) & 1023u) / 1023.f,
                    float((value >> 20) & 1023u) / 1023.f,
                    float(value >> 30) / 3.f};
            }
        }
        return pixels;
    }
};
}

TEST_CASE("EDR executes the selected artistic tone map and strength",
          "[almetal][edr-grading][red-control][tonemap]")
{
    Fixture f;
    auto source = f.source({.125f, .375f, .75f, .625f});
    auto scene = f.scene(*source);
    scene.tonemap_mix = 0.f;
    const auto untoned = f.render(scene);
    scene.tonemap_mix = 1.f;
    const auto toned = f.render(scene);
    // Both are subwhite, so the HDR shoulder is not the reason for a change.
    float largest_change = 0.f;
    for (unsigned c = 0; c < 3; ++c)
        largest_change = std::max(largest_change, std::abs(untoned[0][c] - toned[0][c]));
    CHECK(largest_change > .015f);
    CHECK(toned[0][3] == .625f);
}

TEST_CASE("EDR executes the existing linear grading controls",
          "[almetal][edr-grading][red-control][grade]")
{
    Fixture f;
    auto source = f.source({.125f, .375f, .75f, .625f});
    auto scene = f.scene(*source);
    const auto neutral = f.render(scene);
    scene.color_grade.enabled = true;
    scene.color_grade.gain[0] = 1.5f;
    const auto graded = f.render(scene);
    CHECK(graded[0][0] > neutral[0][0] + .02f);
    CHECK(graded[0][3] == .625f);
}

TEST_CASE("Every EDR artistic tone style and strength approaches the actual SDR rendition",
          "[almetal][edr-grading][tonemap][sdr-parity]")
{
    Fixture f;
    const std::array<Pixel, W> row{{{0,0,0,.625f}, {.02f,.02f,.02f,.625f},
        {.18f,.18f,.18f,.625f}, {.5f,.5f,.5f,.625f}, {1,1,1,.625f},
        {2,2,2,.625f}, {8,8,8,.625f}, {8,.5f,.125f,.625f}}};
    auto source = f.sourceRow(row);
    for (unsigned type = 0; type < 7; ++type)
        for (float mix : {0.f, .5f, 1.f})
        {
            CAPTURE(type, mix);
            auto scene = f.scene(*source, 1.f);
            configureTone(scene, type, mix);
            scene.edr_output = false;
            auto decoded_sdr = f.render(scene);
            for (auto& pixel : decoded_sdr)
                for (unsigned c = 0; c < 3; ++c) pixel[c] = decode(pixel[c]);
            scene.edr_output = true;
            const auto edr = f.render(scene);
            // Actual RGB10 quantization before its sRGB decode contributes up
            // to ~.0023; the independent float EDR path adds one half store.
            checkNear(edr, decoded_sdr, .0045f);
            checkBounded(edr, 1.f);
        }
}

TEST_CASE("Graded EDR remains continuous at headroom one including bounded LUT overshoots",
          "[almetal][edr-grading][headroom-continuity][sdr-parity]")
{
    Fixture f;
    auto source = f.source({.75f,.125f,.25f,.625f});
    auto lut = f.lut(LUT::affine);
    for (bool use_lut : {false, true})
    {
        CAPTURE(use_lut);
        auto scene = f.scene(*source, 1.f);
        configureTone(scene, 1, 0.f);
        scene.color_grade.enabled = true;
        scene.color_grade.brightness_contrast_scale = 2.f;
        scene.color_grade.brightness_contrast_bias = .1f;
        if (use_lut)
        {
            scene.color_grade.color_lut_texture = lut.get();
            scene.color_grade.color_lut_size = 2;
            scene.color_grade.color_lut_strength = 1.f;
        }
        scene.edr_output = false;
        auto expected = f.render(scene);
        for (auto& pixel : expected)
            for (unsigned c = 0; c < 3; ++c) pixel[c] = decode(pixel[c]);
        scene.edr_output = true;
        const auto at_one = f.render(scene);
        checkNear(at_one, expected, .0045f);
        scene.edr_headroom = 1.f + 1.f / 65536.f;
        const auto just_above = f.render(scene);
        checkNear(just_above, at_one, .0045f);
        checkBounded(just_above, scene.edr_headroom);
    }
}

TEST_CASE("Real RGB highlights survive when their existing SDR rendition is identical",
          "[almetal][edr-grading][real-highlights]")
{
    Fixture f;
    auto two = f.source({2,2,2,.625f});
    auto eight = f.source({8,8,8,.625f});
    auto scene = f.scene(*two);
    configureTone(scene, 1, 0.f);
    scene.edr_output = false;
    const auto sdr_two = f.render(scene);
    scene.source = eight.get();
    const auto sdr_eight = f.render(scene);
    checkNear(sdr_two, sdr_eight, 0.f);
    scene.edr_output = true; scene.source = two.get();
    const auto edr_two = f.render(scene);
    scene.source = eight.get();
    const auto edr_eight = f.render(scene);
    for (unsigned c = 0; c < 3; ++c)
    {
        CHECK(edr_two[0][c] > 1.f);
        CHECK(edr_eight[0][c] > edr_two[0][c] + .1f);
    }
    checkBounded(edr_eight, 4.f);
}

TEST_CASE("HDR artist LUTs preserve identity constants and complete RGB permutation",
          "[almetal][edr-grading][lut]")
{
    Fixture f;
    auto source = f.source({8,2,.25f,.625f});
    auto scene = f.scene(*source);
    configureTone(scene, 1, 0.f);
    const auto baseline = f.render(scene);
    scene.color_grade.enabled = true;
    for (LUT kind : {LUT::identity, LUT::black, LUT::white, LUT::rotate})
    {
        CAPTURE(static_cast<unsigned>(kind));
        auto lut = f.lut(kind);
        scene.color_grade.color_lut_texture = lut.get();
        scene.color_grade.color_lut_size = 2;
        scene.color_grade.color_lut_strength = 1.f;
        const auto actual = f.render(scene);
        if (kind == LUT::identity) checkNear(actual, baseline);
        if (kind == LUT::rotate)
        {
            auto expected = baseline;
            for (auto& pixel : expected)
                pixel = {pixel[1], pixel[2], pixel[0], pixel[3]};
            checkNear(actual, expected);
            CHECK(actual[0][2] > 1.f);
            CHECK(actual[0][1] < .3f);
        }
        if (kind == LUT::black || kind == LUT::white)
        {
            const float expected = kind == LUT::white ? 1.f : 0.f;
            for (const auto& pixel : actual)
                for (unsigned c = 0; c < 3; ++c)
                    CHECK(std::abs(pixel[c] - expected) < .001f);
        }
        checkBounded(actual, 4.f);
    }
}

TEST_CASE("HDR nonidentity channel curves retain their boundary slope above SDR white",
          "[almetal][edr-grading][curve]")
{
    Fixture f;
    auto source = f.source({8,2,.0625f,.625f});
    auto scene = f.scene(*source);
    configureTone(scene, 1, 0.f);
    const auto baseline = f.render(scene);
    auto curve = f.curve();
    scene.color_grade.enabled = true;
    scene.color_grade.tone_curve_texture = curve.get();
    scene.color_grade.tone_curve_scale = .5f;
    scene.color_grade.tone_curve_bias = .25f;
    scene.color_grade.tone_curve_amount = 1.f;
    const auto curved = f.render(scene);
    // Both an ignored curve and a clamp-to-edge SDR curve fail these together.
    CHECK(curved[0][0] > 1.05f);
    CHECK(curved[0][0] < baseline[0][0] - .1f);
    CHECK(curved[0][2] > baseline[0][2] + .02f);
    checkBounded(curved, 4.f);
}

TEST_CASE("EDR grading responds to current exposure gain and full RGB hue changes",
          "[almetal][edr-grading][exposure][hue]")
{
    Fixture f;
    auto source = f.source({2,.5f,.125f,.625f});
    auto scene = f.scene(*source);
    configureTone(scene, 1, 0.f);
    const auto baseline = f.render(scene);
    scene.static_exposure = .5f;
    const auto dimmed = f.render(scene);
    CHECK(dimmed[0][0] < baseline[0][0] - .05f);
    scene.static_exposure = 1.f;
    scene.color_grade.enabled = true;
    scene.color_grade.gain[0] = 1.5f;
    const auto gained = f.render(scene);
    CHECK(gained[0][0] > baseline[0][0] + .05f);

    // The next actual GPU exposure texture replaces the deliberately unrelated
    // scalar fallback; it must affect this frame, including its HDR excess.
    auto exposure = f.exposure(.25f);
    scene.color_grade = {};
    scene.adapted_exposure = 3.f;
    scene.adapted_exposure_texture = exposure.get();
    const auto dynamic = f.render(scene);
    CHECK(dynamic[0][0] < dimmed[0][0] - .05f);
    scene.adapted_exposure_texture = nullptr;
    scene.adapted_exposure = 1.f;

    auto red = f.source({8,0,0,.625f});
    scene.source = red.get();
    const auto original_red = f.render(scene);
    scene.color_grade.enabled = true;
    scene.color_grade.hue_shift = 1.f / 3.f;
    const auto green = f.render(scene);
    CHECK(green[0][1] > 1.f);
    CHECK(green[0][0] < .01f);
    CHECK(green[0][2] < .01f);
    CHECK(std::abs(green[0][1] - original_red[0][0]) < .008f);

    // Maximum vibrance leaves an already saturated pure primary saturated;
    // the unnormalized SDR formula would give a negative saturation factor.
    scene.color_grade.hue_shift = 0.f;
    scene.color_grade.vibrance = 1.f;
    const auto vibrant = f.render(scene);
    checkNear(vibrant, original_red, .008f);
    checkBounded(vibrant, 4.f);
}

TEST_CASE("Graded finite extreme and saturated HDR sources remain finite in the display range",
          "[almetal][edr-grading][finite]")
{
    Fixture f;
    const std::array<Pixel, W> row{{{65024,32512,0,.625f}, {65024,0,0,.625f},
        {0,65024,0,.625f}, {0,0,65024,.625f}, {8,2,.125f,.625f},
        {.75f,.5f,.25f,.625f}, {0,0,0,.625f}, {1,1,1,.625f}}};
    auto source = f.sourceRow(row);
    auto scene = f.scene(*source);
    scene.color_grade.enabled = true;
    scene.color_grade.gain[0] = 1.5f;
    scene.color_grade.inverse_gamma[0] = 2.f;
    scene.color_grade.vibrance = 1.f;
    scene.color_grade.saturation = 1.5f;
    scene.color_grade.hue_shift = .25f;
    for (float headroom : {1.f, 1.f + 1.f / 65536.f, 4.f, 64.f})
    {
        CAPTURE(headroom);
        scene.edr_headroom = headroom;
        checkBounded(f.render(scene), headroom);
    }
}

TEST_CASE("HDR vibrance does not invert a primary after negative contrast components",
          "[almetal][edr-grading][vibrance][negative-controls]")
{
    Fixture f;
    auto source = f.source({0,2,0,.625f});
    auto scene = f.scene(*source, 64.f);
    configureTone(scene, 1, 0.f);
    scene.color_grade.enabled = true;
    scene.color_grade.brightness_contrast_scale = 2.f;
    scene.color_grade.brightness_contrast_bias = -1.5f;
    scene.color_grade.saturation = 2.f;
    scene.color_grade.vibrance = 1.f;
    const auto actual = f.render(scene);
    // Contrast and saturation can produce negative R/B before vibrance. An
    // unclamped chroma ratio exceeds one and reverses the saturation factor,
    // turning the HDR green primary into magenta. The HDR continuation must
    // retain its green energy; the small SDR contribution remains permitted.
    CHECK(actual[0][1] > 1.f);
    CHECK(actual[0][0] < .05f);
    CHECK(actual[0][2] < .05f);
    checkBounded(actual, 64.f);
}

TEST_CASE("HDR LUT continuation bounds cell indices without truncating valid color coordinates",
          "[almetal][edr-grading][lut][large-coordinates]")
{
    Fixture f;
    auto source = f.source({8,2,.25f,.625f});
    auto scene = f.scene(*source);
    configureTone(scene, 1, 0.f);
    auto lut = f.lut(LUT::tiny_slope);
    scene.color_grade.enabled = true;
    scene.color_grade.black_white_scale = 10000.f;
    scene.color_grade.color_lut_texture = lut.get();
    scene.color_grade.color_lut_size = 2;
    scene.color_grade.color_lut_strength = 1.f;
    const auto actual = f.render(scene);
    // Each LUT channel has the exactly authored slope 1/65535. The valid
    // contrast scale sends HDR red to a coordinate around 24500. Continuing
    // that cell produces a visible dark red; truncating the coordinate to256
    // makes it less than .001, despite neither arithmetic nor storage overflow.
    CHECK(actual[0][0] > .04f);
    CHECK(actual[0][0] < .2f);
    CHECK(actual[0][0] > actual[0][1]);
    checkBounded(actual, 4.f);
}


TEST_CASE("Highlights lowers white and HDR highlights when reduced",
          "[almetal][edr-grading][highlights-response]")
{
    Fixture f;
    const std::array<Pixel, W> row{{{0,0,0,.625f}, {.02f,.02f,.02f,.625f},
        {.18f,.18f,.18f,.625f}, {.5f,.5f,.5f,.625f}, {1,1,1,.625f},
        {2,2,2,.625f}, {4,4,4,.625f}, {8,8,8,.625f}}};
    auto source = f.sourceRow(row);
    for (float headroom : {1.f, 16.f})
        for (float mix : {0.f, .7f})
        {
            CAPTURE(headroom, mix);
            auto scene = f.scene(*source, headroom);
            configureTone(scene, 1, mix);
            scene.color_grade.enabled = true;
            const auto neutral = f.render(scene);
            // These are the production CPU packer's values for slider -1/+1.
            scene.color_grade.highlights_scaled = -.3f;
            const auto lower = f.render(scene);
            scene.color_grade.highlights_scaled = .3f;
            const auto higher = f.render(scene);
            scene.color_grade.enabled = false;
            const auto bypassed = f.render(scene);
            checkNear(bypassed, neutral, .002f);
            checkBounded(lower, headroom);
            checkBounded(higher, headroom);
            for (unsigned c = 0; c < 3; ++c)
            {
                CAPTURE(c);
                CHECK(std::abs(lower[1][c] - neutral[1][c]) < .002f);
                if (mix == 0.f)
                {
                    // Lowering Highlights must reach white, which a pull
                    // toward (1-color) cannot do even with an unclipped target.
                    CAPTURE(lower[4][c], neutral[4][c], higher[4][c]);
                    CHECK(lower[4][c] < neutral[4][c] - .01f);
                    if (headroom > 1.f)
                        CHECK(higher[4][c] > neutral[4][c] + .01f);
                }
                if (headroom > 1.f)
                    for (unsigned p : {5u, 6u})
                    {
                        CAPTURE(p, lower[p][c], neutral[p][c], higher[p][c]);
                        CHECK(lower[p][c] < neutral[p][c] - .005f);
                        CHECK(higher[p][c] > neutral[p][c] + .005f);
                    }
            }
        }
}


TEST_CASE("Highlights preserves display RGB ratios without bleaching colors",
          "[almetal][edr-grading][highlights-response]")
{
    Fixture f;
    auto source = f.source({.6f,.4f,.2f,.625f});
    auto scene = f.scene(*source);
    configureTone(scene, 1, 0.f);
    scene.edr_output = false;
    scene.color_grade.enabled = true;
    const auto neutral = f.render(scene);
    for (float amount : {-.3f, .3f})
    {
        CAPTURE(amount);
        scene.color_grade.highlights_scaled = amount;
        const auto graded = f.render(scene);
        std::array<float, 3> ratios{};
        for (unsigned c = 0; c < 3; ++c)
        {
            CAPTURE(c, graded[0][c], neutral[0][c]);
            ratios[c] = graded[0][c] / neutral[0][c];
            CHECK(std::isfinite(graded[0][c]));
            CHECK(graded[0][c] > 0.f);
            CHECK(graded[0][c] < 1.f);
            CHECK((graded[0][c] - neutral[0][c]) * amount > .001f);
        }
        CHECK(*std::max_element(ratios.begin(), ratios.end()) -
              *std::min_element(ratios.begin(), ratios.end()) < .01f);
        CHECK(graded[0][3] == neutral[0][3]);
    }
}

TEST_CASE("Highlights responds monotonically and retains headroom-one continuity",
          "[almetal][edr-grading][highlights-response][headroom-continuity]")
{
    Fixture f;
    auto source = f.source({4,4,4,.625f});
    auto scene = f.scene(*source, 16.f);
    scene.color_grade.enabled = true;
    float previous = -1.f;
    for (float amount : {-.3f, -.15f, 0.f, .15f, .3f})
    {
        CAPTURE(amount, previous);
        scene.color_grade.highlights_scaled = amount;
        const auto graded = f.render(scene);
        checkBounded(graded, 16.f);
        CHECK(graded[0][0] > previous + .01f);
        previous = graded[0][0];
    }

    auto colored = f.source({2,1,.5f,.625f});
    scene.source = colored.get();
    for (float amount : {-.3f, 0.f, .3f})
    {
        CAPTURE(amount);
        scene.color_grade.highlights_scaled = amount;
        scene.edr_output = false;
        auto expected = f.render(scene);
        for (auto& pixel : expected)
            for (unsigned c = 0; c < 3; ++c) pixel[c] = decode(pixel[c]);
        scene.edr_output = true;
        scene.edr_headroom = 1.f;
        const auto at_one = f.render(scene);
        checkNear(at_one, expected, .0045f);
        scene.edr_headroom = 1.f + 1.f / 65536.f;
        const auto just_above = f.render(scene);
        checkNear(just_above, at_one, .0045f);
        checkBounded(just_above, scene.edr_headroom);
    }

    auto extreme = f.source({60000,4,0,.625f});
    scene.source = extreme.get();
    scene.edr_headroom = 16.f;
    for (float amount : {-.3f, .3f})
    {
        scene.color_grade.highlights_scaled = amount;
        checkBounded(f.render(scene), 16.f);
    }
}
