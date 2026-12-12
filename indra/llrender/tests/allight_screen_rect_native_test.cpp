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
    bool pbr_material;

    explicit Fixture(bool pbr = false, bool reflective = false) : pbr_material(pbr)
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
            32768, 32768, static_cast<U16>(reflective ? 32768 : 0),
            static_cast<U16>(pbr ? 43908 : 22282)};
        auto command = device->makeCommandBuffer("Authored local-light inputs", &error);
        REQUIRE(command);
        REQUIRE(source[0]->upload(*command, 0, 0, {}, albedo.data(), 4, &error));
        REQUIRE(source[1]->upload(*command, 0, 0, {},
            (reflective ? white : black).data(), 4, &error));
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
                  float light_y, bool eye_crossing, float light_x = 0.f,
                  bool bounded_crossing = false, bool reflected_cookie = false)
    {
        CAPTURE(reverse, hdr, camera_height, light_y, eye_crossing, light_x);
        const auto proj = projection(reverse);
        LLMatrix4a inverse; REQUIRE(inverse.setInverse(proj));
        LLMatrix4a view; view.setIdentity();
        view.setTranslation(LLVector3(0.f, -camera_height, 0.f));
        auto gbuffer = receiver(view, proj, reverse, hdr, eye_crossing ? -.3f : -2.f);
        std::vector<U32> original_depth;
        if (bounded_crossing)
        {
            original_depth.resize(size * size);
            REQUIRE(gbuffer->depthStencilTexture()->readback(*device, 0, 0, {},
                original_depth.data(), size * sizeof(U32), &error));
            std::vector<std::array<U16, 4>> normals(size * size);
            REQUIRE(gbuffer->colorTexture(2)->readback(*device, 0, 0, {},
                normals.data(), size * sizeof(normals[0]), &error));
            const float family = normals[size * (size / 2) + size / 2][3] / 65535.f;
            REQUIRE((std::abs(family - .67f) < .1f) == pbr_material);
            if (reflected_cookie) REQUIRE(normals[size * (size / 2) + size / 2][2] > 0);
        }
        LLVector4a center;
        view.affineTransform(LLVector4a(light_x, light_y, eye_crossing ? -.1f : -1.9f, 1.f), center);
        ALMetalWorldLocalLight light;
        std::copy_n(center.getF32ptr(), 3, light.position_radius);
        light.position_radius[3] = eye_crossing ? .4f : .25f;
        light.color_falloff[0] = .8f; light.color_falloff[1] = .4f;
        light.color_falloff[2] = .3f; light.color_falloff[3] = .5f;
        const bool receivers_are_in_front = metalLightReceiversAreInFront(proj, inverse);
        setMetalLightScreenRect(light.position_radius, light.screen_rect, proj, size, size,
            receivers_are_in_front);
        CAPTURE(light.screen_rect[0], light.screen_rect[1], light.screen_rect[2], light.screen_rect[3]);
        if (eye_crossing && !bounded_crossing)
        {
            CHECK(light.screen_rect[0] == 0); CHECK(light.screen_rect[1] == 0);
            CHECK(light.screen_rect[2] == size); CHECK(light.screen_rect[3] == size);
        }
        else
        {
            REQUIRE(light.screen_rect[2] > 0); REQUIRE(light.screen_rect[3] > 0);
            REQUIRE((light.screen_rect[2] < size || light.screen_rect[3] < size));
        }

        ALMetalWorldLocalLightingScene point;
        point.gbuffer = gbuffer.get(); point.lights = &light; point.light_count = 1;
        point.reverse_z = reverse; point.hdr = hdr;
        std::memcpy(point.inverse_projection, inverse.getF32ptr(), sizeof(point.inverse_projection));
        auto full = zero(bounded_crossing ? gbuffer.get() : nullptr);
        REQUIRE(renderer->accumulateLocalLights(*full, point, &error));
        const auto full_pixels = read(*full);
        point.bounded_light_count = 1;
        auto bounded = zero(bounded_crossing ? gbuffer.get() : nullptr);
        REQUIRE(renderer->accumulateLocalLights(*bounded, point, &error));
        compare(read(*bounded), full_pixels);

        ALMetalWorldProjectorLight projector;
        projector.cookie_texture = cookie.get();
        std::copy_n(light.position_radius, 4, projector.position_radius);
        std::copy_n(light.color_falloff, 4, projector.color_falloff);
        // Named white-cookie transform, kept away from original cookie hard edges.
        projector.projector_matrix[0] = projector.projector_matrix[5] = .1f;
        projector.projector_matrix[12] = reflected_cookie ? -.06f : .5f;
        projector.projector_matrix[13] = .5f;
        projector.projector_matrix[14] = projector.projector_matrix[15] = 1.f;
        projector.projector_plane[2] = reflected_cookie ? 3.f : 0.f;
        projector.projector_normal[2] = -1.f; projector.projector_normal[3] = 2.f;
        std::copy_n(light.position_radius, 3, projector.projector_origin);
        projector.projector_origin[3] = 2.f; projector.sampling[0] = 1.f;
        ALMetalWorldProjectorLightingScene spot;
        spot.gbuffer = gbuffer.get(); spot.lights = &projector; spot.light_count = 1;
        spot.reverse_z = reverse; spot.hdr = hdr; spot.normal_hdr = true;
        std::memcpy(spot.inverse_projection, inverse.getF32ptr(), sizeof(spot.inverse_projection));
        const auto compare_projector = [&]
        {
            std::fill_n(projector.screen_rect, 4, 0u);
            auto full_spot = zero(bounded_crossing ? gbuffer.get() : nullptr);
            REQUIRE(renderer->accumulateProjectorLights(*full_spot, spot, &error));
            const auto spot_pixels = read(*full_spot);
            setMetalLightScreenRect(projector.position_radius, projector.screen_rect, proj, size, size,
                receivers_are_in_front);
            auto bounded_spot = zero(bounded_crossing ? gbuffer.get() : nullptr);
            REQUIRE(renderer->accumulateProjectorLights(*bounded_spot, spot, &error));
            compare(read(*bounded_spot), spot_pixels);
            return spot_pixels;
        };
        if (reflected_cookie)
        {
            // This authored Z=-.3 receiver spans X=[-.3,.3]. Every direct
            // cookie X is negative; positive output must use the reflected ray.
            REQUIRE(.1f * .3f + projector.projector_matrix[12] < 0.f);
        }
        const auto unshadowed = compare_projector();
        if (reflected_cookie)
        {
            REQUIRE_FALSE(pbr_material);
            const std::array<U16, 4> no_environment{32768, 32768, 0, 22282};
            auto upload = device->makeCommandBuffer("Reflected-cookie negative control", &error);
            REQUIRE(upload);
            REQUIRE(source[2]->upload(*upload, 0, 0, {}, no_environment.data(), 8, &error));
            REQUIRE(upload->commitAndWait(&error));
            auto no_environment_gbuffer = receiver(view, proj, reverse, hdr, -.3f);
            spot.gbuffer = no_environment_gbuffer.get();
            std::fill_n(projector.screen_rect, 4, 0u);
            auto no_environment_target = zero();
            REQUIRE(renderer->accumulateProjectorLights(*no_environment_target, spot, &error));
            const auto no_environment_pixels = read(*no_environment_target);
            CHECK(std::all_of(no_environment_pixels.begin(), no_environment_pixels.end(),
                [](U16 value) { return value == 0; }));
            spot.gbuffer = gbuffer.get();
            const std::array<U16, 4> reflective{32768, 32768, 32768, 22282};
            auto restore = device->makeCommandBuffer("Restore authored reflected-cookie input", &error);
            REQUIRE(restore);
            REQUIRE(source[2]->upload(*restore, 0, 0, {}, reflective.data(), 8, &error));
            REQUIRE(restore->commitAndWait(&error));
        }
        std::unique_ptr<ALMetalTexture> shadow_texture;
        ALMetalWorldDirectionalShadows shadows;
        if (bounded_crossing)
        {
            ALMetalTextureDescriptor desc;
            desc.type = ALMetalTextureType::texture_2d_array;
            desc.format = ALMetalPixelFormat::r32_float;
            desc.width = desc.height = 8; desc.array_length = 2;
            desc.usage = ALMetalTextureUsage::shader_read;
            shadow_texture = ALMetalTexture::create(*device, desc, &error);
            REQUIRE(shadow_texture);
            auto upload = device->makeCommandBuffer("Crossing projector shadow control", &error);
            REQUIRE(upload);
            std::array<float, 64> depths;
            for (U32 y = 0; y < 8; ++y) for (U32 x = 0; x < 8; ++x)
                depths[y * 8 + x] = (x + y) % 2 ? .25f : .75f;
            for (U32 slice = 0; slice < 2; ++slice)
            {
                REQUIRE(shadow_texture->upload(*upload, 0, slice, {}, depths.data(), 8 * sizeof(float), &error));
                auto& matrix = shadows.constants.shadow_matrix[slice];
                matrix[0] = matrix[5] = .25f;
                matrix[12] = matrix[13] = matrix[14] = .5f; matrix[15] = 1.f;
            }
            REQUIRE(upload->commitAndWait(&error));
            shadows.depth_texture = shadow_texture.get();
            shadows.constants.shadow_clip[2] = 1.f; shadows.constants.shadow_clip[3] = 2.f;
            shadows.constants.resolution[0] = shadows.constants.resolution[1] = 8.f;
            shadows.constants.resolution[2] = shadows.constants.resolution[3] = F32(size);
            shadows.constants.parameters[2] = shadows.constants.parameters[3] = F32(size);
            shadows.constants.config[0] = 2; shadows.constants.config[3] = 1;
            projector.shadow_channel = 0; projector.sampling[1] = .25f;
            spot.projector_shadows = &shadows;
            const auto shadowed = compare_projector();
            CHECK(shadowed != unshadowed); // Proves the filter affected actual output.
        }
        if (bounded_crossing)
        {
            std::vector<U32> after_depth(original_depth.size());
            REQUIRE(gbuffer->depthStencilTexture()->readback(*device, 0, 0, {},
                after_depth.data(), size * sizeof(U32), &error));
            CHECK(after_depth == original_depth);
        }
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

TEST_CASE("Native camera-outside eye-crossing bounds retain positive lighting exactly",
          "[almetal][native-light-screen-rect]")
{
    for (const bool pbr : {false, true})
    {
        Fixture fixture(pbr);
        for (const bool reverse : {false, true})
            for (const bool hdr : {false, true})
                for (const std::array<float, 2> center : {
                    std::array<float, 2>{.55f, 0.f}, {-.55f, 0.f},
                    {0.f, .55f}, {0.f, -.55f}})
        {
            CAPTURE(pbr, center[0], center[1]);
            fixture.exercise(reverse, hdr, 0.f, center[1], true, center[0], true);
        }
    }
}

TEST_CASE("Native crossing bounds preserve reflected legacy cookies outside direct coverage",
          "[almetal][native-light-screen-rect]")
{
    Fixture fixture(false, true);
    for (const bool reverse : {false, true})
        for (const bool hdr : {false, true})
            fixture.exercise(reverse, hdr, 0.f, 0.f, true, .55f, true, true);
}

TEST_CASE("Native crossing light bounds conservatively contain projected cube witnesses",
          "[native-light-screen-rect]")
{
    constexpr U32 width = 3456, height = 2168;
    for (const bool reverse : {false, true})
        for (const bool off_axis : {false, true})
    {
        auto proj = projection(reverse);
        if (off_axis) proj.mMatrix[2].set(.125f, -.25f, proj.mMatrix[2][2], -1.f);
        for (const std::array<F32, 4> light : {
            std::array<F32, 4>{.8f, 0.f, -.15f, .7f}, {-.8f, 0.f, -.15f, .7f},
            {0.f, .8f, -.15f, .7f}, {0.f, -.8f, -.15f, .7f}})
        {
            CAPTURE(reverse, off_axis, light);
            std::array<U32, 4> rect{};
            LLMatrix4a inverse; REQUIRE(inverse.setInverse(proj));
            const bool certified = metalLightReceiversAreInFront(proj, inverse);
            REQUIRE(certified);
            setMetalLightScreenRect(light.data(), rect.data(), proj, width, height, certified);
            REQUIRE(rect[2] > 0); REQUIRE(rect[3] > 0);
            REQUIRE((rect[2] < width || rect[3] < height));
            std::size_t visible = 0, missed = 0;
            for (U32 ix = 0; ix <= 8; ++ix)
                for (U32 iy = 0; iy <= 8; ++iy)
                    for (const F32 z : {light[2] - light[3], -.1f, -.00001f, -1e-12f})
            {
                const F32 x = light[0] + light[3] * (F32(ix) * .25f - 1.f);
                const F32 y = light[1] + light[3] * (F32(iy) * .25f - 1.f);
                LLVector4a clip;
                proj.transform4(LLVector4a(x, y, z, 1.f), clip);
                if (clip[3] <= 0.f) continue;
                const double px = (double(clip[0]) / clip[3] * .5 + .5) * width;
                const double py = (double(clip[1]) / clip[3] * .5 + .5) * height;
                if (px < 0.0 || px >= width || py < 0.0 || py >= height) continue;
                ++visible;
                if (px < rect[0] || px > rect[0] + rect[2] ||
                    py < rect[1] || py > rect[1] + rect[3]) ++missed;
            }
            CHECK(visible > 0); CHECK(missed == 0);
        }
    }
    const auto full = [=](const std::array<F32, 4>& light, const LLMatrix4a& proj)
    {
        std::array<U32, 4> rect{0, 0, width, height};
        LLMatrix4a inverse;
        const bool certified = inverse.setInverse(proj) &&
            metalLightReceiversAreInFront(proj, inverse);
        CHECK_FALSE(setMetalEyeCrossingLightScreenRect(
            light.data(), rect.data(), proj, width, height, certified));
        CHECK((rect == std::array<U32, 4>{0, 0, width, height}));
    };
    const auto proj = projection(true);
    full({0.f, 0.f, -.1f, .4f}, proj); // Eye-containing cube.
    full({.4f, 0.f, -.1f, .4f}, proj); // Eye-plane/cube boundary.
    full({5.f, 0.f, -.1f, .4f}, proj); // Empty retains prior admission.
    full({0.f, 0.f, 2.f, .4f}, proj); // No positive-W portion.
    full({.8f, 0.f, -.1f, -1.f}, proj);
    full({1e-8f, 0.f, -1e-10f, 1e-8f}, proj); // Numerical uncertainty.
    LLMatrix4a identity; identity.setIdentity();
    full({.8f, 0.f, -.1f, .7f}, identity);
    auto noncanonical = proj;
    noncanonical.mMatrix[0].set(1.f, 0.f, 0.f, .125f);
    full({.8f, 0.f, -.1f, .7f}, noncanonical);
    auto singular = proj; singular.mMatrix[0].clear();
    full({0.f, .8f, -.1f, .7f}, singular);
    std::array<U32, 4> declined{0, 0, width, height};
    const std::array<F32, 4> side{.8f, 0.f, -.1f, .7f};
    CHECK_FALSE(setMetalEyeCrossingLightScreenRect(side.data(), declined.data(),
        proj, width, height, false));
    CHECK_FALSE(setMetalEyeCrossingLightScreenRect(side.data(), declined.data(),
        proj, 0, height, true));
    CHECK_FALSE(setMetalEyeCrossingLightScreenRect(side.data(), declined.data(),
        proj, width, std::numeric_limits<U32>::max(), true));
    const F32 large = std::numeric_limits<F32>::max();
    const std::array<F32, 4> huge{large * .2f, 0.f, -large * .1f, large * .15f};
    REQUIRE(setMetalEyeCrossingLightScreenRect(huge.data(), declined.data(),
        proj, width, height, true));
    CHECK(declined[0] < width); CHECK(declined[2] <= width - declined[0]);
    CHECK(declined[1] < height); CHECK(declined[3] <= height - declined[1]);
    for (F32 invalid : {std::numeric_limits<F32>::infinity(),
                        std::numeric_limits<F32>::quiet_NaN()})
    {
        full({invalid, 0.f, -.1f, .7f}, proj);
        auto bad = proj; bad.mMatrix[0].set(invalid, 0.f, 0.f, 0.f);
        full({.8f, 0.f, -.1f, .7f}, bad);
    }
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
