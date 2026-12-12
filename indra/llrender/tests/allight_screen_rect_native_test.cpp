/**
 * @file allight_screen_rect_native_test.cpp
 * @brief Actual light-bound producer versus unbounded native lighting.
 *
 * $LicenseInfo:firstyear=2026&license=viewerlgpl$
 * Copyright (C) 2026, Alchemy Viewer Project
 * Licensed under the GNU Lesser General Public License version 2.1 only.
 * $/LicenseInfo$
 */
#include "linden_common.h"
#include "llmath.h"
#include "llmatrix4a.h"
#include "almetalworld.h"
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
// This is the production CPU projection, not a mirrored test algorithm.
#include "../../newview/light_screen_rect_native.inl"

constexpr U32 size = 48;
using Pixels = std::vector<U16>;

LLMatrix4a projection(bool reverse)
{
    constexpr float near_plane = .05f, far_plane = 20.f;
    std::array<float, 16> values{};
    values[0] = values[5] = 1.f;
    values[11] = -1.f;
    values[10] = reverse ? near_plane / (far_plane - near_plane)
                        : -(far_plane + near_plane) / (far_plane - near_plane);
    values[14] = reverse ? far_plane * near_plane / (far_plane - near_plane)
                        : -2.f * far_plane * near_plane / (far_plane - near_plane);
    return LLMatrix4a(values.data());
}

struct Fixture
{
    std::string error;
    std::unique_ptr<ALMetalDevice> device;
    std::unique_ptr<ALMetalWorldGBufferRenderer> renderer;
    std::array<std::unique_ptr<ALMetalTexture>, 4> source;
    std::unique_ptr<ALMetalTexture> hdr_emissive;
    std::unique_ptr<ALMetalTexture> cookie;

    explicit Fixture(bool pbr = false)
    {
        device = ALMetalDevice::create(&error); INFO(error); REQUIRE(device);
        renderer = ALMetalWorldGBufferRenderer::create(*device, 1, &error);
        INFO(error); REQUIRE(renderer);
        auto frame = ALMetalWorldFrameData::create(*device, &error);
        INFO(error); REQUIRE(frame);
        frame->beginFrame(1); renderer->setFrameData(std::move(frame));
        const auto make = [&](ALMetalPixelFormat format)
        {
            ALMetalTextureDescriptor desc;
            desc.width = desc.height = 1; desc.format = format;
            desc.storage = ALMetalStorageMode::private_gpu;
            desc.usage = ALMetalTextureUsage::shader_read;
            auto texture = ALMetalTexture::create(*device, desc, &error);
            INFO(error); REQUIRE(texture); return texture;
        };
        source[0] = make(ALMetalPixelFormat::rgba8_unorm_srgb);
        source[1] = make(ALMetalPixelFormat::rgba8_unorm);
        source[2] = make(ALMetalPixelFormat::rgba16_unorm);
        source[3] = make(ALMetalPixelFormat::rgba8_unorm);
        hdr_emissive = make(ALMetalPixelFormat::rg11b10_float);
        cookie = make(ALMetalPixelFormat::rgba8_unorm);
        const std::array<U8, 4> albedo{128, 96, 64, 255}, black{0, 0, 0, 0};
        const std::array<U8, 4> white{255, 255, 255, 255};
        const std::array<U16, 4> normal{
            32768, 32768, 0, static_cast<U16>(pbr ? 43908 : 22282)};
        auto command = device->makeCommandBuffer("Authored local-light inputs", &error);
        REQUIRE(command);
        REQUIRE(source[0]->upload(*command, 0, 0, {}, albedo.data(), 4, &error));
        REQUIRE(source[1]->upload(*command, 0, 0, {}, black.data(), 4, &error));
        REQUIRE(source[2]->upload(*command, 0, 0, {}, normal.data(), 8, &error));
        REQUIRE(source[3]->upload(*command, 0, 0, {}, black.data(), 4, &error));
        REQUIRE(hdr_emissive->upload(*command, 0, 0, {}, black.data(), 4, &error));
        REQUIRE(cookie->upload(*command, 0, 0, {}, white.data(), 4, &error));
        REQUIRE(command->commitAndWait(&error));
    }
    ~Fixture()
    {
        CHECK(device->waitUntilIdle(&error));
    }

    std::unique_ptr<ALMetalRenderTarget> receiver(
        const LLMatrix4a& view, const LLMatrix4a& proj,
        bool reverse, bool hdr, float z)
    {
        // Named flat receiver and camera-height inputs, not a viewer/avatar.
        // The actual G-buffer billboard shader writes its real color/normal/depth.
        ALMetalWorldSimpleBatch batch;
        batch.impostor = true;
        for (U32 index = 0; index < 4; ++index)
            batch.impostor_textures[index] = source[index].get();
        batch.impostor_textures[3] = hdr ? hdr_emissive.get() : source[3].get();
        batch.impostor_center[2] = z;
        batch.impostor_left[0] = 3.f; batch.impostor_up[1] = 3.f;
        for (U32 axis = 0; axis < 3; ++axis)
            batch.impostor_normal_rotation[axis][axis] = 1.f;
        LLMatrix4a mvp; mvp.setMul(view, proj);
        std::memcpy(batch.modelview_projection, mvp.getF32ptr(), sizeof(batch.modelview_projection));
        ALMetalWorldGBufferScene scene;
        scene.batches = &batch; scene.batch_count = 1;
        scene.width = scene.height = size;
        scene.hdr = hdr; scene.normal_hdr = true; scene.reverse_z = reverse;
        std::fill(std::begin(scene.clear_color), std::end(scene.clear_color), 0.f);
        auto result = renderer->render(scene, &error); INFO(error); REQUIRE(result);
        return result;
    }

    std::unique_ptr<ALMetalRenderTarget> zero(
        const ALMetalRenderTarget* depth_owner = nullptr, bool seeded = false)
    {
        ALMetalRenderTargetDescriptor desc;
        desc.width = desc.height = size;
        desc.colors[0].format = ALMetalPixelFormat::rgba16_float;
        if (depth_owner)
        {
            desc.depth_stencil_texture = depth_owner->depthStencilTexture();
            desc.depth_stencil_format = ALMetalPixelFormat::depth32_float_stencil8;
            desc.depth_stencil_shader_read = true;
        }
        auto target = ALMetalRenderTarget::create(*device, desc, &error); REQUIRE(target);
        ALMetalRenderPassConfig clear;
        clear.colors[0].clear = seeded ? ALMetalClearColor{.25, .5, 2., .75}
                                      : ALMetalClearColor{0., 0., 0., 0.};
        clear.depth_load = clear.stencil_load = ALMetalLoadAction::load;
        clear.depth_store = clear.stencil_store = ALMetalStoreAction::store;
        auto pass = target->makeRenderPass(clear, &error); REQUIRE(pass);
        auto command = device->makeCommandBuffer("Zero local-light control", &error); REQUIRE(command);
        auto encoder = ALMetalRenderEncoder::begin(*command, *pass, "Clear control", &error);
        REQUIRE(encoder); REQUIRE(encoder->end(&error)); REQUIRE(command->commitAndWait(&error));
        return target;
    }

    Pixels read(const ALMetalRenderTarget& target)
    {
        const auto* texture = target.colorTexture(0); REQUIRE(texture);
        REQUIRE(texture->descriptor().format == ALMetalPixelFormat::rgba16_float);
        REQUIRE(texture->width() == size); REQUIRE(texture->height() == size);
        Pixels result(size * size * 4);
        REQUIRE(texture->readback(*device, 0, 0, {}, result.data(), size * 8, &error));
        return result;
    }

    void compare(const Pixels& bounded, const Pixels& control)
    {
        REQUIRE(bounded.size() == control.size());
        std::size_t positive_pixels = 0, different_channels = 0;
        for (std::size_t index = 0; index < control.size(); ++index)
        {
            if (index % 4 == 0 && control[index] != 0) ++positive_pixels;
            if (bounded[index] != control[index]) ++different_channels;
        }
        CAPTURE(positive_pixels, different_channels);
        REQUIRE(positive_pixels > 4);
        CHECK(different_channels == 0); // Exact native half-storage equality; no tolerance.
    }

    void exercise(bool reverse, bool hdr, float camera_height,
                  float light_y, bool eye_crossing)
    {
        CAPTURE(reverse, hdr, camera_height, light_y, eye_crossing);
        const auto proj = projection(reverse);
        LLMatrix4a inverse; REQUIRE(inverse.setInverse(proj));
        LLMatrix4a view; view.setIdentity();
        view.setTranslation(LLVector3(0.f, -camera_height, 0.f));
        auto gbuffer = receiver(view, proj, reverse, hdr, eye_crossing ? -.3f : -2.f);
        LLVector4a center;
        view.affineTransform(LLVector4a(0.f, light_y, eye_crossing ? -.1f : -1.9f, 1.f), center);
        ALMetalWorldLocalLight light;
        std::copy_n(center.getF32ptr(), 3, light.position_radius);
        light.position_radius[3] = eye_crossing ? .4f : .25f;
        light.color_falloff[0] = .8f; light.color_falloff[1] = .4f;
        light.color_falloff[2] = .3f; light.color_falloff[3] = .5f;
        setMetalLightScreenRect(light.position_radius, light.screen_rect, proj, size, size);
        CAPTURE(light.screen_rect[0], light.screen_rect[1], light.screen_rect[2], light.screen_rect[3]);
        if (eye_crossing)
        {
            CHECK(light.screen_rect[0] == 0); CHECK(light.screen_rect[1] == 0);
            CHECK(light.screen_rect[2] == size); CHECK(light.screen_rect[3] == size);
        }
        else
        {
            REQUIRE(light.screen_rect[3] > 0); REQUIRE(light.screen_rect[3] < size);
        }

        ALMetalWorldLocalLightingScene point;
        point.gbuffer = gbuffer.get(); point.lights = &light; point.light_count = 1;
        point.reverse_z = reverse; point.hdr = hdr;
        std::memcpy(point.inverse_projection, inverse.getF32ptr(), sizeof(point.inverse_projection));
        auto full = zero();
        REQUIRE(renderer->accumulateLocalLights(*full, point, &error));
        const auto full_pixels = read(*full);
        point.bounded_light_count = 1;
        auto bounded = zero();
        REQUIRE(renderer->accumulateLocalLights(*bounded, point, &error));
        compare(read(*bounded), full_pixels);

        ALMetalWorldProjectorLight projector;
        projector.cookie_texture = cookie.get();
        std::copy_n(light.position_radius, 4, projector.position_radius);
        std::copy_n(light.color_falloff, 4, projector.color_falloff);
        // Named white-cookie transform, kept away from original cookie hard edges.
        projector.projector_matrix[0] = projector.projector_matrix[5] = .1f;
        projector.projector_matrix[12] = projector.projector_matrix[13] = .5f;
        projector.projector_matrix[14] = projector.projector_matrix[15] = 1.f;
        projector.projector_normal[2] = -1.f; projector.projector_normal[3] = 2.f;
        std::copy_n(light.position_radius, 3, projector.projector_origin);
        projector.projector_origin[3] = 2.f; projector.sampling[0] = 1.f;
        ALMetalWorldProjectorLightingScene spot;
        spot.gbuffer = gbuffer.get(); spot.lights = &projector; spot.light_count = 1;
        spot.reverse_z = reverse; spot.hdr = hdr; spot.normal_hdr = true;
        std::memcpy(spot.inverse_projection, inverse.getF32ptr(), sizeof(spot.inverse_projection));
        auto full_spot = zero();
        REQUIRE(renderer->accumulateProjectorLights(*full_spot, spot, &error));
        const auto spot_pixels = read(*full_spot);
        setMetalLightScreenRect(projector.position_radius, projector.screen_rect, proj, size, size);
        auto bounded_spot = zero();
        REQUIRE(renderer->accumulateProjectorLights(*bounded_spot, spot, &error));
        compare(read(*bounded_spot), spot_pixels);
    }
};
}

TEST_CASE("Native behind-eye rejection certifies the actual receiver projection",
          "[almetal][native-light-screen-rect]")
{
    const auto certified = [](const LLMatrix4a& proj)
    {
        LLMatrix4a inverse;
        return inverse.setInverse(proj) &&
            metalLightReceiversAreInFront(proj, inverse);
    };
    for (bool reverse : {false, true})
    {
        auto proj = projection(reverse);
        CHECK(certified(proj));
        // Off-axis/jittered XY and an oblique depth plane preserve the
        // receiver-Z sign; do not assume a symmetric screen projection.
        proj.mMatrix[2].set(.125f, -.25f, proj.mMatrix[2][2], -1.f);
        CHECK(certified(proj));
        proj.mMatrix[0].set(1.f, 0.f, .125f, 0.f);
        CHECK(certified(proj));
    }
    auto infinite = projection(true);
    infinite.mMatrix[2].set(0.f, 0.f, 0.f, -1.f);
    infinite.mMatrix[3].set(0.f, 0.f, .1f, 0.f);
    CHECK(certified(infinite));

    LLMatrix4a identity; identity.setIdentity();
    CHECK_FALSE(certified(identity));
    auto noncanonical = projection(true);
    noncanonical.mMatrix[0].set(1.f, 0.f, 0.f, .125f);
    CHECK_FALSE(certified(noncanonical));
    auto singular = projection(true);
    singular.mMatrix[0].clear();
    CHECK_FALSE(certified(singular));
    for (F32 invalid : {std::numeric_limits<F32>::infinity(),
                        std::numeric_limits<F32>::quiet_NaN()})
    {
        auto proj = projection(true);
        proj.mMatrix[0].set(invalid, 0.f, 0.f, 0.f);
        CHECK_FALSE(certified(proj));
        LLMatrix4a inverse; inverse.setIdentity();
        inverse.mMatrix[3].set(0.f, 0.f, invalid, 0.f);
        CHECK_FALSE(metalLightReceiversAreInFront(projection(true), inverse));
    }
}

TEST_CASE("Native behind-eye rejection retains uncertain and contributing spheres",
          "[almetal][native-light-screen-rect]")
{
    for (const F32 z : {-10.f, -.5f, 0.f, .5f, 1.f,
                        std::nextafter(1.f, 2.f)})
    {
        const std::array<F32, 4> light{0.f, 0.f, z, 1.f};
        CHECK_FALSE(metalLightIsBehindEye(light.data(), true));
    }
    const std::array<F32, 4> behind{.25f, -.5f, 1.25f, 1.f};
    CHECK(metalLightIsBehindEye(behind.data(), true));
    CHECK_FALSE(metalLightIsBehindEye(behind.data(), false));
    for (U32 axis = 0; axis < 4; ++axis)
        for (const F32 invalid : {std::numeric_limits<F32>::infinity(),
                                 std::numeric_limits<F32>::quiet_NaN()})
        {
            auto light = behind; light[axis] = invalid;
            CHECK_FALSE(metalLightIsBehindEye(light.data(), true));
        }
    for (const F32 radius : {0.f, -1.f})
    {
        auto light = behind; light[3] = radius;
        CHECK_FALSE(metalLightIsBehindEye(light.data(), true));
    }
    // A real far-away light in front stays admitted regardless of distance.
    const std::array<F32, 4> far_front{0.f, 0.f, -10000.f, 1.f};
    CHECK_FALSE(metalLightIsBehindEye(far_front.data(), true));
}

TEST_CASE("Projected native light bounds cover asymmetric receivers exactly",
          "[almetal][native-light-screen-rect]")
{
    Fixture fixture;
    for (bool reverse : {false, true})
        for (bool hdr : {false, true})
            for (float camera_height : {0.f, .3f})
                for (float light_y : {-.75f, .75f})
                    fixture.exercise(reverse, hdr, camera_height, light_y, false);
}

TEST_CASE("Native light bounds retain fullscreen coverage across the eye plane",
          "[almetal][native-light-screen-rect]")
{
    Fixture fixture;
    for (bool reverse : {false, true})
        for (bool hdr : {false, true})
            fixture.exercise(reverse, hdr, 0.f, 0.f, true);
}

TEST_CASE("Native rejected behind-eye lights preserve stored HDR and receiver depth",
          "[almetal][native-light-screen-rect]")
{
    for (const bool pbr : {false, true})
    {
        Fixture fixture(pbr);
        for (const bool reverse : {false, true})
            for (const bool hdr : {false, true})
                for (const bool seeded : {false, true})
        {
            CAPTURE(pbr, reverse, hdr, seeded);
            const auto proj = projection(reverse);
            LLMatrix4a inverse; REQUIRE(inverse.setInverse(proj));
            REQUIRE(metalLightReceiversAreInFront(proj, inverse));
            LLMatrix4a view; view.setIdentity();
            auto gbuffer = fixture.receiver(view, proj, reverse, hdr, -.3f);
            std::vector<std::array<U16, 4>> normals(size * size);
            REQUIRE(gbuffer->colorTexture(2)->readback(*fixture.device,
                0, 0, {}, normals.data(), size * sizeof(normals[0]), &fixture.error));
            const float family = normals[size * (size / 2) + size / 2][3] / 65535.f;
            REQUIRE((std::abs(family - .67f) < .1f) == pbr);
            std::vector<U32> depth(size * size);
            REQUIRE(gbuffer->depthStencilTexture()->readback(*fixture.device,
                0, 0, {}, depth.data(), size * sizeof(U32), &fixture.error));
            auto control = fixture.zero(gbuffer.get(), seeded);
            const auto expected = fixture.read(*control);
            auto baseline = fixture.zero(gbuffer.get(), seeded);
            ALMetalWorldLocalLight point;
            const std::array<F32, 4> position{.25f, -.5f, 1.25f, 1.f};
            std::copy(position.begin(), position.end(), point.position_radius);
            point.color_falloff[0] = .8f; point.color_falloff[1] = .4f;
            point.color_falloff[2] = .3f; point.color_falloff[3] = .5f;
            setMetalLightScreenRect(point.position_radius, point.screen_rect, proj, size, size);
            CHECK(point.screen_rect[2] == size); // Previous fullscreen failure.
            CHECK(point.screen_rect[3] == size);
            REQUIRE(metalLightIsBehindEye(point.position_radius, true));
            ALMetalWorldLocalLightingScene local;
            local.gbuffer = gbuffer.get(); local.lights = &point; local.light_count = 1;
            local.bounded_light_count = 1; local.additive_pass_count = 2;
            local.hdr = hdr; local.reverse_z = reverse;
            std::copy_n(inverse.getF32ptr(), 16, local.inverse_projection);
            REQUIRE(fixture.renderer->accumulateLocalLights(*baseline, local, &fixture.error));
            CHECK(fixture.read(*baseline) == expected);

            ALMetalWorldProjectorLight spot;
            spot.cookie_texture = fixture.cookie.get();
            std::copy(position.begin(), position.end(), spot.position_radius);
            std::copy_n(point.color_falloff, 4, spot.color_falloff);
            spot.projector_matrix[0] = spot.projector_matrix[5] = .1f;
            spot.projector_matrix[12] = spot.projector_matrix[13] = .5f;
            spot.projector_matrix[14] = spot.projector_matrix[15] = 1.f;
            spot.projector_normal[2] = -1.f; spot.projector_normal[3] = 2.f;
            std::copy(position.begin(), position.begin() + 3, spot.projector_origin);
            spot.projector_origin[3] = 2.f; spot.sampling[0] = 1.f;
            setMetalLightScreenRect(spot.position_radius, spot.screen_rect, proj, size, size);
            REQUIRE(metalLightIsBehindEye(spot.position_radius, true));
            ALMetalWorldProjectorLightingScene projector;
            projector.gbuffer = gbuffer.get(); projector.lights = &spot; projector.light_count = 1;
            projector.additive_pass_count = 2; projector.hdr = hdr;
            projector.normal_hdr = true; projector.reverse_z = reverse;
            std::copy_n(inverse.getF32ptr(), 16, projector.inverse_projection);
            REQUIRE(fixture.renderer->accumulateProjectorLights(*baseline, projector, &fixture.error));
            CHECK(fixture.read(*baseline) == expected);
            std::vector<U32> after_depth(depth.size());
            REQUIRE(gbuffer->depthStencilTexture()->readback(*fixture.device,
                0, 0, {}, after_depth.data(), size * sizeof(U32), &fixture.error));
            CHECK(after_depth == depth);
        }
    }
}
