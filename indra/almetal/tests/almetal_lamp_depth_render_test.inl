/**
 * @file almetal_lamp_depth_render_test.inl
 * @brief Actual main-encoder lamp experiments against their retained reference.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 * Included by almetal_main_lighting_renderpass_test.mm to share its real fixture.
 */
#include "../almetallampdepth.h"

namespace
{
std::unique_ptr<ALMetalRenderTarget> lampVariant(Inputs& inputs, bool depth_reject,
    bool specialized, bool compound = true)
{
    auto& f = inputs.f;
    auto local = inputs.local(inputs.point_recipe);
    auto projector = inputs.projector(inputs.projector_recipe);
    local.lamp_depth_reject = projector.lamp_depth_reject = depth_reject;
    projector.unshadowed_projector = specialized;
    REQUIRE(f.renderer->beginCommandBatch("Lamp experimental/reference equality", &f.error));
    std::unique_ptr<ALMetalRenderTarget> target;
    if (compound)
    {
        auto result = f.renderer->renderMainLightingChain(inputs.base, nullptr, local, projector, &f.error);
        INFO(f.error); REQUIRE(result.status == Status::encoded);
        target = std::move(result.target);
    }
    else
    {
        target = f.renderer->renderBaseLighting(inputs.base, &f.error);
        REQUIRE(target);
        REQUIRE(f.renderer->accumulateLocalLights(*target, local, &f.error));
        REQUIRE(f.renderer->accumulateProjectorLights(*target, projector, &f.error));
    }
    INFO(f.error); REQUIRE(target);
    REQUIRE(f.renderer->commitCommandBatch(&f.error)); REQUIRE(f.device->waitUntilIdle(&f.error));
    return target;
}
void perspectiveLampInputs(Inputs& inputs)
{
    // Same exact float inverse is passed to base, points and projectors.
    std::fill_n(inputs.base.constants.inverse_projection, 16, 0.f);
    inputs.base.constants.inverse_projection[0] = inputs.base.constants.inverse_projection[5] = 1.f;
    inputs.base.constants.inverse_projection[11] = 1.f;
    inputs.base.constants.inverse_projection[14] = -1.f;
    inputs.populate(19, 7); // bounded points and both full-screen packets
    for (unsigned i = 0; i < inputs.point_recipe.size(); ++i)
    {
        auto& light = inputs.point_recipe[i];
        if (i % 3 == 0) { light.position_radius[2] = -8.f; light.position_radius[3] = .125f; }
        if (i % 3 == 1) { light.position_radius[2] = 0.f; light.position_radius[3] = 2.f; }
    }
    for (unsigned i = 0; i < inputs.projector_recipe.size(); ++i)
    {
        auto& light = inputs.projector_recipe[i];
        if (i % 3 == 0) { light.position_radius[2] = -8.f; light.position_radius[3] = .125f; }
        if (i % 3 == 1) { light.position_radius[2] = 0.f; light.position_radius[3] = 2.f; }
    }
}
}

TEST_CASE("almetal: far-side lamp test preserves actual HDR depth and mixed lamp packets",
          "[almetal][main-lighting-renderpass][lamp-depth]")
{
    @autoreleasepool
    {
        sky_test::Fixture f;
        for (bool hdr : {false, true}) for (bool normal_hdr : {false, true})
        for (bool pbr : {false, true}) for (bool queries : {false, true})
        {
            CAPTURE(hdr, normal_hdr, pbr, queries);
            Inputs inputs(f, 31, 27, true, hdr, normal_hdr, pbr, queries);
            perspectiveLampInputs(inputs);
            REQUIRE(ALMetalLampDepth::certify(inputs.base.constants.inverse_projection, true).valid);
            const auto depth = f.read<std::uint32_t>(*inputs.gbuffer->depthStencilTexture());
            const auto stencil = f.stencil(*inputs.gbuffer->depthStencilTexture());
            for (unsigned mode = 0; mode < 4; ++mode)
            {
                // Eye crossing, no projector follow-up, all-fullscreen batch,
                // and reconstruction-clamp fallback.
                CAPTURE(mode);
                inputs.all_fullscreen_points = mode == 2;
                if (mode == 1) inputs.projector_recipe.clear();
                if (mode == 3)
                    for (auto& light : inputs.point_recipe)
                    { light.position_radius[2] = -2.e6f; light.position_radius[3] = 1.e6f; }
                auto reference = lampVariant(inputs, false, false);
                auto candidate = lampVariant(inputs, true, false);
                CHECK(inputs.pixels(*candidate) == inputs.pixels(*reference));
                CHECK(f.read<std::uint32_t>(*candidate->depthStencilTexture()) == depth);
                CHECK(f.stencil(*candidate->depthStencilTexture()) == stencil);
                inputs.checkQueries();
            }
        }
    }
}

TEST_CASE("almetal: unqualified lamp depth and unshadowed modes retain exact reference",
          "[almetal][main-lighting-renderpass][lamp-depth]")
{
    @autoreleasepool
    {
        sky_test::Fixture f;
        for (unsigned scenario = 0; scenario < 5; ++scenario)
        {
            CAPTURE(scenario);
            Inputs inputs(f, 29, 25, scenario != 0, true, true, false);
            if (scenario != 0) perspectiveLampInputs(inputs);
            if (scenario == 1) inputs.base.constants.inverse_projection[2] = .05f; // oblique Z
            if (scenario == 2) inputs.base.constants.inverse_projection[10] = .1f; // varying homogeneous Z
            if (scenario == 3) inputs.base.constants.inverse_projection[7] = .01f; // varying W
            auto reference = lampVariant(inputs, false, false, scenario != 4);
            auto candidate = lampVariant(inputs, true, true, scenario != 4);
            CHECK(inputs.pixels(*candidate) == inputs.pixels(*reference));
        }
    }
}

TEST_CASE("almetal: unshadowed projector specialization preserves mixed shadow output within Class2 gates",
          "[almetal][main-lighting-renderpass][lamp-depth][unshadowed-projector]")
{
    @autoreleasepool
    {
        sky_test::Fixture f;
        for (bool hdr : {false, true}) for (bool normal_hdr : {false, true})
        for (bool pbr : {false, true}) for (unsigned quality : {0u, 1u, 2u})
        {
            CAPTURE(hdr, normal_hdr, pbr, quality);
            Inputs inputs(f, 31, 27, true, hdr, normal_hdr, pbr);
            perspectiveLampInputs(inputs); inputs.enableShadows();
            // High quality mask lives in config.w bits 1..2; reverse-Z is bit0.
            inputs.shadows.constants.config[3] = 1u | (quality << 1u);
            for (unsigned i = 0; i < inputs.projector_recipe.size(); ++i)
                if (i % 2) inputs.projector_recipe[i].shadow_channel = -1;
            const auto depth = f.read<std::uint32_t>(*inputs.gbuffer->depthStencilTexture());
            const auto stencil = f.stencil(*inputs.gbuffer->depthStencilTexture());
            auto reference = lampVariant(inputs, false, false);
            const auto expected = inputs.pixels(*reference);
            for (bool depth_reject : {false, true})
            {
                auto candidate = lampVariant(inputs, depth_reject, true);
                const auto actual = inputs.pixels(*candidate);
                REQUIRE(actual.size() == expected.size());
                std::size_t changed_pixels = 0; float maximum = 0.f;
                for (std::size_t pixel = 0; pixel < actual.size(); ++pixel)
                {
                    bool changed = false;
                    for (unsigned channel = 0; channel < 4; ++channel)
                    {
                        const float a = sky_test::half(actual[pixel][channel]);
                        const float e = sky_test::half(expected[pixel][channel]);
                        REQUIRE(std::isfinite(a)); REQUIRE(std::isfinite(e));
                        const float difference = std::abs(a-e);
                        maximum = std::max(maximum, difference);
                        changed |= actual[pixel][channel] != expected[pixel][channel];
                        if (channel == 3) CHECK(actual[pixel][channel] == expected[pixel][channel]);
                        else CHECK(difference <= .01f * std::abs(e) + .0001f);
                    }
                    changed_pixels += changed;
                }
                std::cout << "unshadowed_projector_parity hdr=" << hdr << " normal_hdr=" << normal_hdr
                    << " pbr=" << pbr << " quality=" << quality << " depth=" << depth_reject
                    << " changed_pixels=" << changed_pixels << " max_HDR=" << maximum << '\n';
                CHECK(f.read<std::uint32_t>(*candidate->depthStencilTexture()) == depth);
                CHECK(f.stencil(*candidate->depthStencilTexture()) == stencil);
            }
        }
    }
}
