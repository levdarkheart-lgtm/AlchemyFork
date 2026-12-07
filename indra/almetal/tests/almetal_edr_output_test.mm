/**
 * @file almetal_edr_output_test.mm
 * @brief Linear EDR values through the actual world display and ordered UI owners.
 * $LicenseInfo:firstyear=2026&license=viewerlgpl$
 * Copyright (C) 2026, Alchemy Viewer Project
 * Licensed under the GNU Lesser General Public License version 2.1 only.
 * $/LicenseInfo$
 */
#include "../almetalworld.h"
#include "../almetaluirenderer.h"
#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <limits>
#include <memory>
#include <vector>

namespace
{
using Pixel = std::array<float, 4>;
using Pixels = std::vector<Pixel>;
constexpr unsigned W = 8, H = 4;

float decodeSRGB(float value)
{
    return value <= .04045f ? value / 12.92f
        : std::pow((value + .055f) / 1.055f, 2.4f);
}

float encodeSRGB(float value)
{
    return value <= .0031308f ? value * 12.92f
        : 1.055f * std::pow(value, 1.f / 2.4f) - .055f;
}

// Numerical tolerance for binary16 storage plus native transfer/exp approximations.
// Black/reference-white/midtone invariants are checked exactly where applicable.
float halfStoreTolerance(float value)
{
    int exponent = 0;
    std::frexp(std::max(std::abs(value), std::ldexp(1.f, -14)), &exponent);
    return std::ldexp(1.f, exponent - 11) + 1.e-5f;
}

// Closed-form neutral-look fixture only: the actual shader's artistic controls
// are covered against real SDR readback in the separate grading suite. Here
// scene RGB and bloom/exposure are known inputs, so each channel independently
// retains its bounded base plus headroom-weighted real excess.
Pixel neutralHDRReference(Pixel value, float headroom, float exposure = 1.f)
{
    for (unsigned c = 0; c < 3; ++c)
    {
        const double exposed = value[c] * exposure;
        const double bounded = std::clamp(exposed, 0., 1.);
        const double input = bounded + (headroom - 1.) / headroom *
            std::max(exposed - 1., 0.);
        value[c] = input > 1. && headroom > 1.f
            ? static_cast<float>(1. + (headroom - 1.) *
                (1. - std::exp(-(input - 1.) / (headroom - 1.))))
            : static_cast<float>(bounded);
    }
    return value;
}

void checkFloatPixel(const Pixel& actual, const Pixel& expected)
{
    for (unsigned c = 0; c < 4; ++c)
    {
        CAPTURE(c, actual[c], expected[c]);
        CHECK(std::isfinite(actual[c]));
        CHECK(std::abs(actual[c] - expected[c]) <= halfStoreTolerance(expected[c]));
    }
}

struct Fixture
{
    std::string error;
    std::unique_ptr<ALMetalDevice> device;
    std::unique_ptr<ALMetalWorldGBufferRenderer> world;
    std::unique_ptr<ALMetalFrameScheduler> scheduler;
    std::unique_ptr<ALMetalBuffer> vertices;

    Fixture()
    {
        device = ALMetalDevice::create(&error); INFO(error); REQUIRE(device);
        world = ALMetalWorldGBufferRenderer::create(*device, 1, &error);
        INFO(error); REQUIRE(world);
        auto data = ALMetalWorldFrameData::create(*device, &error); REQUIRE(data);
        data->beginFrame(1); world->setFrameData(std::move(data));
        scheduler = ALMetalFrameScheduler::create(*device, 3, &error);
        INFO(error); REQUIRE(scheduler);

        const float positions[3][4] = {
            {-1.f, -1.f, 0.f, 1.f}, {3.f, -1.f, 0.f, 1.f}, {-1.f, 3.f, 0.f, 1.f}};
        const float uv[3][2] = {{0.f, 0.f}, {2.f, 0.f}, {0.f, 2.f}};
        std::array<std::uint8_t, 84> bytes{};
        std::memcpy(bytes.data(), positions, sizeof(positions));
        std::memcpy(bytes.data() + 48, uv, sizeof(uv));
        std::memset(bytes.data() + 72, 255, 12);
        ALMetalBufferDescriptor descriptor;
        descriptor.length = bytes.size();
        descriptor.storage = ALMetalStorageMode::shared;
        descriptor.label = "EDR UI actual authored fullscreen triangle";
        vertices = ALMetalBuffer::create(*device, descriptor, &error);
        REQUIRE(vertices);
        REQUIRE(vertices->write(0, bytes.data(), bytes.size(), &error));
    }

    ~Fixture()
    {
        if (world) world->cancelCommandBatch();
        if (device) device->waitUntilIdle();
    }

    std::unique_ptr<ALMetalRenderTarget> target(ALMetalPixelFormat format)
    {
        ALMetalRenderTargetDescriptor descriptor;
        descriptor.width = W; descriptor.height = H;
        descriptor.colors[0].format = format;
        descriptor.label = "EDR output contract fixture target";
        auto result = ALMetalRenderTarget::create(*device, descriptor, &error);
        INFO(error); REQUIRE(result);
        return result;
    }

    std::unique_ptr<ALMetalRenderTarget> source(const Pixels& values)
    {
        REQUIRE(values.size() == W * H);
        auto result = target(ALMetalPixelFormat::rgba16_float);
        std::vector<__fp16> half(values.size() * 4);
        for (unsigned p = 0; p < values.size(); ++p)
            for (unsigned c = 0; c < 4; ++c) half[p * 4 + c] = values[p][c];
        auto command = device->makeCommandBuffer("EDR authored linear HDR source", &error);
        REQUIRE(command);
        REQUIRE(const_cast<ALMetalTexture*>(result->colorTexture(0))->upload(
            *command, 0, 0, {}, half.data(), W * 8, &error));
        REQUIRE(command->commitAndWait(&error)); INFO(error);
        return result;
    }

    Pixels read(const ALMetalTexture& texture)
    {
        const auto& descriptor = texture.descriptor();
        REQUIRE(descriptor.width == W); REQUIRE(descriptor.height == H);
        const unsigned bytes_per_pixel = texture.bytesPerBlock();
        std::vector<std::uint8_t> bytes(W * H * bytes_per_pixel);
        REQUIRE(texture.readback(*device, 0, 0, {}, bytes.data(),
            W * bytes_per_pixel, &error)); INFO(error);
        Pixels result(W * H);
        for (unsigned p = 0; p < result.size(); ++p)
        {
            if (descriptor.format == ALMetalPixelFormat::rgba16_float)
            {
                for (unsigned c = 0; c < 4; ++c)
                {
                    __fp16 value;
                    std::memcpy(&value, bytes.data() + (p * 4 + c) * 2, 2);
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
                REQUIRE((descriptor.format == ALMetalPixelFormat::bgra8_unorm ||
                         descriptor.format == ALMetalPixelFormat::rgba8_unorm));
                const bool bgra = descriptor.format == ALMetalPixelFormat::bgra8_unorm;
                result[p] = {bytes[p * 4 + (bgra ? 2 : 0)] / 255.f,
                    bytes[p * 4 + 1] / 255.f,
                    bytes[p * 4 + (bgra ? 0 : 2)] / 255.f,
                    bytes[p * 4 + 3] / 255.f};
            }
        }
        return result;
    }

    ALMetalWorldDisplayPostScene display(const ALMetalRenderTarget& input, float headroom)
    {
        ALMetalWorldDisplayPostScene result;
        result.source = &input; result.hdr = true;
        result.edr_output = true; result.edr_headroom = headroom;
        // The output-owner fixture selects a neutral bounded SDR base. The
        // distinct grading fixture exercises every artistic style and strength.
        result.tonemap_type = 1; result.tonemap_mix = 0.f;
        return result;
    }

    Pixels sdrReference(ALMetalWorldDisplayPostScene scene)
    {
        scene.edr_output = false;
        auto target = world->renderDisplayPost(scene, &error);
        INFO(error); REQUIRE(target);
        auto result = read(*target->colorTexture(0));
        for (auto& pixel : result)
            for (unsigned c = 0; c < 3; ++c) pixel[c] = decodeSRGB(pixel[c]);
        return result;
    }

    ALMetalWorldPresentationScene presentation(const ALMetalRenderTarget& input, float headroom)
    {
        ALMetalWorldPresentationScene result;
        result.source = &input;
        result.output_width = W; result.output_height = H;
        result.edr_output = true; result.edr_headroom = headroom;
        return result;
    }

    ALMetalUIBatch batch(ALMetalScissorRect scissor, Pixel color, bool blend)
    {
        ALMetalUIBatch result;
        result.vertices = vertices.get(); result.texcoord_offset = 48;
        result.color_offset = 72; result.vertex_count = 3;
        result.shader = ALMetalUIShader::uniform_color;
        result.blend.enabled = blend;
        result.target_width = W; result.target_height = H;
        result.viewport = {0, 0, W, H, 0, 1}; result.scissor = scissor;
        std::copy(color.begin(), color.end(), result.solid_color);
        for (unsigned i = 0; i < 4; ++i)
        {
            result.matrices.modelview[i * 4 + i] = 1.f;
            result.matrices.projection[i * 4 + i] = 1.f;
            result.matrices.modelview_projection[i * 4 + i] = 1.f;
            result.matrices.inverse_projection[i * 4 + i] = 1.f;
            result.matrices.texture0[i * 4 + i] = 1.f;
        }
        return result;
    }
};
}

TEST_CASE("EDR display and presentation retain reference white RGB detail and highlight range",
          "[almetal][edr-output][color-contract]")
{
    Fixture f;
    const std::array<Pixel, W> row{{{0, 0, 0, .375f}, {.125f, .25f, .5f, .375f},
        {1, 1, 1, .375f}, {2, 2, 2, .375f}, {8, 2, .5f, .375f},
        {16, 0, 0, .375f}, {.75f, .5f, .25f, .375f}, {65024, 32512, 0, .375f}}};
    Pixels authored(W * H);
    for (unsigned p = 0; p < authored.size(); ++p) authored[p] = row[p % W];
    auto source = f.source(authored);
    const auto sdr = f.sdrReference(f.display(*source, 1.f));
    for (float headroom : {1.f, 1.f + 1.f / 1024.f, 2.f, 4.f, 8.f})
    {
        CAPTURE(headroom);
        auto display = f.world->renderDisplayPost(f.display(*source, headroom), &f.error);
        INFO(f.error); REQUIRE(display);
        REQUIRE(display->descriptor().colors[0].format == ALMetalPixelFormat::rgba16_float);
        auto final = f.world->renderPresentationPost(f.presentation(*display, headroom), &f.error);
        INFO(f.error); REQUIRE(final);
        REQUIRE(final->descriptor().colors[0].format == ALMetalPixelFormat::rgba16_float);
        const auto first = f.read(*display->colorTexture(0));
        const auto second = f.read(*final->colorTexture(0));
        unsigned extended = 0;
        for (unsigned p = 0; p < authored.size(); ++p)
        {
            CAPTURE(p);
            const auto expected = neutralHDRReference(authored[p], headroom);
            checkFloatPixel(first[p], expected);
            // Presentation performs the linear/display transfer pair for
            // artistic effects; its neutral result preserves one half store.
            checkFloatPixel(second[p], first[p]);
            CHECK(second[p][3] == .375f);
            for (unsigned c = 0; c < 3; ++c)
            {
                CHECK(second[p][c] >= 0.f);
                CHECK(second[p][c] <= headroom + halfStoreTolerance(headroom));
                if (headroom == 1.f)
                    CHECK(std::abs(second[p][c] - sdr[p][c]) < .0045f);
                extended += second[p][c] > 1.f;
            }
        }
        CHECK(second[0] == row[0]);
        checkFloatPixel(second[1], row[1]);
        CHECK(second[2] == row[2]);
        if (headroom > 1.01f) CHECK(extended > 0);
        else if (headroom == 1.f) CHECK(extended == 0);
    }
}

TEST_CASE("EDR shoulder consumes the unchanged world exposure and linear bloom",
          "[almetal][edr-output][exposure-bloom]")
{
    Fixture f;
    auto source = f.source(Pixels(W * H, {.25f, .5f, 1.f, .625f}));
    auto bloom = f.source(Pixels(W * H, {.5f, .25f, .125f, 0.f}));
    auto scene = f.display(*source, 4.f);
    scene.static_exposure = 2.f; scene.adapted_exposure = .5f;
    auto base = f.world->renderDisplayPost(scene, &f.error); INFO(f.error); REQUIRE(base);
    auto actual = f.read(*base->colorTexture(0));
    for (const auto& pixel : actual)
    {
        checkFloatPixel(pixel, {.25f, .5f, 1.f, .625f});
        CHECK(pixel[3] == .625f);
    }

    scene.bloom_texture = bloom->colorTexture(0); scene.bloom_strength = .5f;
    auto result = f.world->renderDisplayPost(scene, &f.error); INFO(f.error); REQUIRE(result);
    actual = f.read(*result->colorTexture(0));
    const auto expected = neutralHDRReference({.5f, .625f, 1.0625f, .625f}, 4.f);
    for (const auto& pixel : actual) checkFloatPixel(pixel, expected);
}

TEST_CASE("EDR reads GPU adapted exposure with and without linear bloom",
          "[almetal][edr-output][gpu-exposure]")
{
    Fixture f;
    const Pixel authored{.25f, .5f, 1.f, .625f};
    auto source = f.source(Pixels(W * H, authored));
    auto bloom = f.source(Pixels(W * H, {.5f, .25f, .125f, 0.f}));
    ALMetalTextureDescriptor descriptor;
    descriptor.width = descriptor.height = 1;
    descriptor.format = ALMetalPixelFormat::rgba16_float;
    descriptor.usage = ALMetalTextureUsage::shader_read;
    descriptor.label = "EDR current GPU exposure scale fixture";
    auto exposure = ALMetalTexture::create(*f.device, descriptor, &f.error);
    INFO(f.error); REQUIRE(exposure);
    // The red channel is the existing display-post GPU-scale contract. Other
    // channels and the CPU fallback intentionally differ, exposing a wrong
    // binding/channel or accidental scalar-exposure use in either lazy PSO.
    const std::array<__fp16, 4> scale{.5f, 31.f, 17.f, .875f};
    auto upload = f.device->makeCommandBuffer("EDR known GPU adapted-exposure scale", &f.error);
    REQUIRE(upload);
    REQUIRE(exposure->upload(*upload, 0, 0, {}, scale.data(), sizeof(scale), &f.error));
    REQUIRE(upload->commitAndWait(&f.error));

    for (bool with_bloom : {false, true})
    {
        CAPTURE(with_bloom);
        auto scene = f.display(*source, 4.f);
        scene.static_exposure = 2.f;
        scene.adapted_exposure = 3.f; // Valid fallback, deliberately not the GPU .5.
        scene.adapted_exposure_texture = exposure.get();
        const Pixel before_exposure = with_bloom
            ? Pixel{.5f, .625f, 1.0625f, .625f} : authored;
        if (with_bloom)
        {
            scene.bloom_texture = bloom->colorTexture(0);
            scene.bloom_strength = .5f;
        }
        auto display = f.world->renderDisplayPost(scene, &f.error);
        INFO(f.error); REQUIRE(display);
        REQUIRE(display->descriptor().colors[0].format == ALMetalPixelFormat::rgba16_float);
        const auto expected = neutralHDRReference(before_exposure, 4.f, 2.f * .5f);
        const auto wrong_scalar = neutralHDRReference(before_exposure, 4.f, 2.f * 3.f);
        for (const auto& pixel : f.read(*display->colorTexture(0)))
        {
            checkFloatPixel(pixel, expected);
            CHECK(pixel[3] == authored[3]);
            CHECK(std::abs(pixel[0] - wrong_scalar[0]) > .01f);
        }
    }
}

TEST_CASE("EDR highlights survive ordered textured and translucent UI at SDR reference white",
          "[almetal][edr-output][ordered-ui]")
{
    Fixture f;
    auto source = f.source(Pixels(W * H, {8.f, 4.f, 2.f, .375f}));
    auto display = f.world->renderDisplayPost(f.display(*source, 4.f), &f.error);
    INFO(f.error); REQUIRE(display);
    auto final = f.world->renderPresentationPost(f.presentation(*display, 4.f), &f.error);
    INFO(f.error); REQUIRE(final);
    const auto background = f.read(*final->colorTexture(0));
    REQUIRE(background[0][0] > 1.f);
    auto ui = ALMetalUIRenderer::createForTexture(*f.device, *f.scheduler,
        ALMetalPixelFormat::rgba16_float, &f.error, false, true);
    INFO(f.error); REQUIRE(ui);
    REQUIRE(ui->setFrameBackground(final->colorTexture(0), &f.error));

    ALMetalTextureDescriptor texture_descriptor;
    texture_descriptor.width = texture_descriptor.height = 1;
    texture_descriptor.format = ALMetalPixelFormat::rgba8_unorm;
    texture_descriptor.usage = ALMetalTextureUsage::shader_read;
    auto texture = ALMetalTexture::create(*f.device, texture_descriptor, &f.error);
    REQUIRE(texture);
    const std::array<std::uint8_t, 4> authored{128, 64, 255, 255};
    auto upload = f.device->makeCommandBuffer("EDR authored display-RGB UI texture", &f.error);
    REQUIRE(upload);
    REQUIRE(texture->upload(*upload, 0, 0, {}, authored.data(), authored.size(), &f.error));
    REQUIRE(upload->commitAndWait(&f.error));

    auto white = f.batch({0, 0, 2, H}, {1, 1, 1, 1}, false);
    REQUIRE(ui->draw(white, &f.error));
    auto image = f.batch({2, 0, 2, H}, {1, 1, 1, 1}, false);
    image.shader = ALMetalUIShader::textured; image.texture = texture.get();
    REQUIRE(ui->draw(image, &f.error));
    auto panel = f.batch({4, 0, 2, H}, {.5f, 1.f, 0.f, .5f}, true);
    REQUIRE(ui->draw(panel, &f.error));
    REQUIRE(ui->endFrame(&f.error)); INFO(f.error);
    REQUIRE(ui->outputTexture());
    REQUIRE(ui->outputTexture()->descriptor().format == ALMetalPixelFormat::rgba16_float);
    const auto result = f.read(*ui->outputTexture());
    for (unsigned p = 0; p < result.size(); ++p)
    {
        const unsigned x = p % W;
        CAPTURE(p, x);
        if (x < 2) CHECK((result[p] == Pixel{1, 1, 1, 1}));
        else if (x < 4)
            checkFloatPixel(result[p], {decodeSRGB(128.f / 255.f),
                decodeSRGB(64.f / 255.f), 1.f, 1.f});
        else if (x < 6)
            checkFloatPixel(result[p], {
                decodeSRGB(.5f) * .5f + background[p][0] * .5f,
                .5f + background[p][1] * .5f, background[p][2] * .5f,
                .25f + background[p][3] * .5f});
        else
        {
            CHECK(result[p] == background[p]);
            CHECK(result[p][0] > 1.f);
        }
    }
}

TEST_CASE("Disabled EDR keeps the normalized SDR transfer and cannot relabel it as HDR",
          "[almetal][edr-output][sdr-control]")
{
    Fixture f;
    auto source = f.source(Pixels(W * H, {.125f, .5f, 2.f, 1.f}));
    auto scene = f.display(*source, std::numeric_limits<float>::quiet_NaN());
    scene.edr_output = false; scene.tonemap_mix = 0.f;
    auto display = f.world->renderDisplayPost(scene, &f.error); INFO(f.error); REQUIRE(display);
    REQUIRE(display->descriptor().colors[0].format == ALMetalPixelFormat::rgb10a2_unorm);
    ALMetalWorldPresentationScene presentation;
    presentation.source = display.get();
    auto final = f.world->renderPresentationPost(presentation, &f.error); INFO(f.error); REQUIRE(final);
    REQUIRE(final->descriptor().colors[0].format == ALMetalPixelFormat::bgra8_unorm);
    const Pixel expected{encodeSRGB(.125f), encodeSRGB(.5f), 1.f, 1.f};
    for (const auto& pixel : f.read(*final->colorTexture(0)))
        for (unsigned c = 0; c < 4; ++c)
            CHECK(std::abs(pixel[c] - expected[c]) <= 1.f / 1023.f + 1.f / 255.f);

    const auto committed = ALMetalDevice::committedCommandBufferCount();
    auto invalid = f.presentation(*display, 4.f);
    CHECK_FALSE(f.world->renderPresentationPost(invalid, &f.error));
    CHECK(ALMetalDevice::committedCommandBufferCount() == committed);
}

TEST_CASE("EDR rejects invalid scene state and prepared formats before native submission",
          "[almetal][edr-output][preflight]")
{
    Fixture f;
    auto source = f.source(Pixels(W * H, {4, 2, 1, .5f}));
    const auto committed = ALMetalDevice::committedCommandBufferCount();
    for (float headroom : {0.f, .5f, 65.f,
         std::numeric_limits<float>::quiet_NaN(), std::numeric_limits<float>::infinity()})
    {
        auto scene = f.display(*source, headroom);
        CHECK_FALSE(f.world->renderDisplayPost(scene, &f.error));
    }
    auto scene = f.display(*source, 4.f);
    scene.source = nullptr;
    CHECK_FALSE(f.world->renderDisplayPost(scene, &f.error));
    scene = f.display(*source, 4.f); scene.static_exposure = -1.f;
    CHECK_FALSE(f.world->renderDisplayPost(scene, &f.error));
    scene = f.display(*source, 4.f); scene.tonemap_type = 7;
    CHECK_FALSE(f.world->renderDisplayPost(scene, &f.error));
    scene = f.display(*source, 4.f); scene.tonemap_mix = 1.01f;
    CHECK_FALSE(f.world->renderDisplayPost(scene, &f.error));
    scene = f.display(*source, 4.f); scene.color_grade.enabled = true;
    scene.color_grade.gain[0] = 2.f; // Outside the existing [0.5,1.5] contract.
    CHECK_FALSE(f.world->renderDisplayPost(scene, &f.error));
    scene = f.display(*source, 4.f);
    auto wrong = f.target(ALMetalPixelFormat::rgb10a2_unorm);
    CHECK_FALSE(f.world->renderDisplayPost(scene, &f.error, std::move(wrong)));
    CHECK(ALMetalDevice::committedCommandBufferCount() == committed);
}

TEST_CASE("EDR ignores inactive reference and CVD controls",
          "[almetal][edr-output][inactive-effects][ppd795]")
{
    Fixture f;
    auto source = f.source(Pixels(W * H, {4.f, 2.f, 1.f, .375f}));
    auto display = f.world->renderDisplayPost(f.display(*source, 4.f), &f.error);
    INFO(f.error); REQUIRE(display);
    auto neutral = f.world->renderPresentationPost(f.presentation(*display, 4.f), &f.error);
    INFO(f.error); REQUIRE(neutral);
    const auto expected = f.read(*neutral->colorTexture(0));
    // A cached SDR still survives leaving comparison mode. The EDR operation
    // must not read or reinterpret it while the comparison mode is zero.
    auto cached = f.target(ALMetalPixelFormat::rgb10a2_unorm);
    auto scene = f.presentation(*display, 4.f);
    SECTION("cached reference is inactive when comparison mode is zero")
    {
        scene.reference_texture = cached->colorTexture(0);
    }
    SECTION("saved CVD amount is inactive when CVD mode is zero")
    {
        scene.cvd_amount = .5f;
    }
    SECTION("both inactive controls coexist")
    {
        scene.reference_texture = cached->colorTexture(0);
        scene.cvd_amount = .5f;
    }
    auto result = f.world->renderPresentationPost(scene, &f.error);
    INFO(f.error); REQUIRE(result);
    REQUIRE(result->descriptor().colors[0].format == ALMetalPixelFormat::rgba16_float);
    CHECK(f.read(*result->colorTexture(0)) == expected);
}

TEST_CASE("EDR presentation retains active reference comparison and CVD effects",
          "[almetal][edr-output][presentation-effects]")
{
    Fixture f;
    auto source = f.source(Pixels(W * H, {4.f, 2.f, 1.f, .375f}));
    auto display_scene = f.display(*source, 4.f);
    auto display = f.world->renderDisplayPost(display_scene, &f.error);
    INFO(f.error); REQUIRE(display);
    auto neutral = f.world->renderPresentationPost(f.presentation(*display, 4.f), &f.error);
    INFO(f.error); REQUIRE(neutral);
    const auto baseline = f.read(*neutral->colorTexture(0));
    display_scene.edr_output = false;
    auto reference = f.world->renderDisplayPost(display_scene, &f.error);
    INFO(f.error); REQUIRE(reference);

    auto scene = f.presentation(*display, 4.f);
    scene.reference_texture = reference->colorTexture(0);
    scene.reference_mode = 1;
    auto compared = f.world->renderPresentationPost(scene, &f.error);
    INFO(f.error); REQUIRE(compared);
    const auto comparison = f.read(*compared->colorTexture(0));
    CHECK(std::abs(comparison[0][0] - 1.f) < .005f);
    CHECK(comparison[W - 1][0] > 1.f);

    scene = f.presentation(*display, 4.f);
    scene.cvd_mode = 1; scene.cvd_amount = .5f;
    auto corrected = f.world->renderPresentationPost(scene, &f.error);
    INFO(f.error); REQUIRE(corrected);
    const auto correction = f.read(*corrected->colorTexture(0));
    float change = 0.f;
    for (unsigned c = 0; c < 3; ++c)
    {
        change = std::max(change, std::abs(correction[0][c] - baseline[0][c]));
        CHECK(std::isfinite(correction[0][c]));
        CHECK(correction[0][c] >= 0.f); CHECK(correction[0][c] <= 4.f);
    }
    CHECK(change > .01f);
    CHECK(correction[0][3] == .375f);

    const auto committed = ALMetalDevice::committedCommandBufferCount();
    scene = f.presentation(*display, 4.f); scene.reference_mode = 1;
    CHECK_FALSE(f.world->renderPresentationPost(scene, &f.error));
    scene = f.presentation(*display, 4.f); scene.cvd_mode = 7;
    CHECK_FALSE(f.world->renderPresentationPost(scene, &f.error));
    scene = f.presentation(*display, 4.f); scene.grain_amount = -1.f;
    CHECK_FALSE(f.world->renderPresentationPost(scene, &f.error));
    CHECK(ALMetalDevice::committedCommandBufferCount() == committed);
}

TEST_CASE("EDR retains legacy clean-plate and non-HDR transfer semantics",
          "[almetal][edr-output][transfer-compatibility]")
{
    Fixture f;
    auto source = f.source(Pixels(W * H, {.125f, .5f, 2.f, .375f}));
    for (unsigned mode = 0; mode < 3; ++mode)
    {
        CAPTURE(mode);
        auto scene = f.display(*source, 4.f);
        scene.static_exposure = 2.f; scene.adapted_exposure = 3.f;
        scene.tonemap_mix = 1.f;
        if (mode == 0) { scene.legacy_gamma = true; scene.legacy_gamma_exponent = 1.6f; }
        if (mode == 1) scene.bypass_tonemap = true;
        if (mode == 2) scene.hdr = false;
        const auto expected = f.sdrReference(scene);
        auto result = f.world->renderDisplayPost(scene, &f.error);
        INFO(f.error); REQUIRE(result);
        const auto actual = f.read(*result->colorTexture(0));
        for (unsigned p = 0; p < actual.size(); ++p)
        {
            for (unsigned c = 0; c < 3; ++c)
                CHECK(std::abs(actual[p][c] - expected[p][c]) < .0045f);
            CHECK(actual[p][3] == .375f);
        }
    }
}

TEST_CASE("EDR cutout coverage remains separate from RGB highlight data",
          "[almetal][edr-output][coverage]")
{
    Fixture f;
    auto straight_source = f.source(Pixels(W * H, {.25f, .5f, 8.f, .5f}));
    auto premultiplied_source = f.source(Pixels(W * H, {.125f, .25f, 4.f, .5f}));
    auto straight = f.world->renderDisplayPost(f.display(*straight_source, 4.f), &f.error);
    INFO(f.error); REQUIRE(straight);
    auto scene = f.display(*premultiplied_source, 4.f);
    scene.cutout_premultiplied = true;
    auto cutout = f.world->renderDisplayPost(scene, &f.error);
    INFO(f.error); REQUIRE(cutout);
    const auto expected = f.read(*straight->colorTexture(0));
    const auto actual = f.read(*cutout->colorTexture(0));
    for (unsigned p = 0; p < actual.size(); ++p)
    {
        for (unsigned c = 0; c < 3; ++c)
            CHECK(std::abs(actual[p][c] - expected[p][c] * .5f) <=
                halfStoreTolerance(actual[p][c]));
        CHECK(actual[p][3] == .5f);
        CHECK(actual[p][2] > 1.f);
    }
}

TEST_CASE("EDR guards nonfinite radiance and abandons canceled output before a retry",
          "[almetal][edr-output][finite-cancellation]")
{
    Fixture f;
    const float inf = std::numeric_limits<float>::infinity();
    const float nan = std::numeric_limits<float>::quiet_NaN();
    const std::array<Pixel, W> row{{{nan, nan, nan, .5f}, {inf, 1, 0, .5f},
        {-inf, -.5f, -1, .5f}, {65024, 65024, 65024, .5f},
        {0, 0, 0, .5f}, {1, 1, 1, .5f}, {.25f, .5f, .75f, .5f}, {2, 1, .5f, .5f}}};
    Pixels values(W * H);
    for (unsigned p = 0; p < values.size(); ++p) values[p] = row[p % W];
    auto source = f.source(values);
    auto display = f.world->renderDisplayPost(f.display(*source, 4.f), &f.error);
    INFO(f.error); REQUIRE(display);
    unsigned extended = 0;
    for (const auto& pixel : f.read(*display->colorTexture(0)))
    {
        for (unsigned c = 0; c < 3; ++c)
        {
            CHECK(std::isfinite(pixel[c]));
            CHECK(pixel[c] >= 0.f); CHECK(pixel[c] <= 4.f);
            extended += pixel[c] > 1.f;
        }
        CHECK(pixel[3] == .5f);
    }
    CHECK(extended > 0);

    const auto committed = ALMetalDevice::committedCommandBufferCount();
    REQUIRE(f.world->beginCommandBatch("EDR display canceled before publication", &f.error));
    auto token = f.world->commandBatchCompletion(); REQUIRE(token);
    auto pending = f.world->renderDisplayPost(f.display(*source, 4.f), &f.error);
    INFO(f.error); REQUIRE(pending);
    auto pending_final = f.world->renderPresentationPost(f.presentation(*pending, 4.f), &f.error);
    INFO(f.error); REQUIRE(pending_final);
    CHECK(ALMetalDevice::committedCommandBufferCount() == committed);
    f.world->cancelCommandBatch();
    CHECK_FALSE(f.world->commandBatchActive()); CHECK(token->isComplete());
    CHECK(token->status() != ALMetalCommandStatus::completed);
    CHECK_FALSE(token->waitUntilCompleted(&f.error));
    CHECK(ALMetalDevice::committedCommandBufferCount() == committed);
    pending.reset(); pending_final.reset();

    REQUIRE(f.world->beginCommandBatch("EDR coherent retry after cancellation", &f.error));
    token = f.world->commandBatchCompletion(); REQUIRE(token);
    display = f.world->renderDisplayPost(f.display(*source, 4.f), &f.error);
    REQUIRE(display);
    auto final = f.world->renderPresentationPost(f.presentation(*display, 4.f), &f.error);
    REQUIRE(final);
    REQUIRE(f.world->commitCommandBatch(&f.error));
    REQUIRE(token->waitUntilCompleted(&f.error));
    CHECK(token->status() == ALMetalCommandStatus::completed);
    for (const auto& pixel : f.read(*final->colorTexture(0)))
        for (unsigned c = 0; c < 3; ++c)
            CHECK(std::isfinite(pixel[c]));
}
