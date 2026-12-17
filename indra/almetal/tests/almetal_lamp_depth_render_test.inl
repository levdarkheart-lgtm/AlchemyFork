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
    bool specialized, bool compound = true, bool projector_depth = true)
{
    auto& f = inputs.f;
    auto local = inputs.local(inputs.point_recipe);
    auto projector = inputs.projector(inputs.projector_recipe);
    local.lamp_depth_reject = depth_reject;
    projector.lamp_depth_reject = depth_reject && projector_depth;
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
std::vector<std::array<float, 4>> lampDisplayed(Inputs& inputs,
    const ALMetalRenderTarget& source, float exposure, bool edr)
{
    auto& f = inputs.f;
    ALMetalWorldDisplayPostScene post;
    post.source = &source; post.hdr = inputs.base.hdr;
    post.edr_output = edr; post.edr_headroom = 4.f;
    post.static_exposure = exposure; post.adapted_exposure = 1.f;
    post.tonemap_type = 1; post.tonemap_mix = .7f;
    post.dither_amount = 0.f; post.dither_animated = false;
    auto output = f.renderer->renderDisplayPost(post, &f.error); INFO(f.error); REQUIRE(output);
    const auto* texture = output->colorTexture(0); REQUIRE(texture);
    const auto format = texture->descriptor().format;
    const auto bytes = f.bytes(*texture);
    const auto count = source.descriptor().width * source.descriptor().height;
    std::vector<std::array<float,4>> pixels(count);
    for (unsigned i = 0; i < count; ++i)
    {
        if (format == ALMetalPixelFormat::rgba16_float)
        {
            for (unsigned c = 0; c < 4; ++c)
            {
                std::uint16_t bits; std::memcpy(&bits, bytes.data() + i*8 + c*2, 2);
                float linear = sky_test::half(bits); REQUIRE(std::isfinite(linear));
                // Extended-linear display output expressed in sRGB steps.
                pixels[i][c] = c == 3 ? linear : (linear <= .0031308f ? linear * 12.92f :
                    1.055f * std::pow(linear, 1.f/2.4f) - .055f);
            }
        }
        else if (format == ALMetalPixelFormat::rgb10a2_unorm)
        {
            std::uint32_t value; std::memcpy(&value, bytes.data()+i*4, 4);
            for (unsigned c = 0; c < 3; ++c) pixels[i][c] = float((value >> (c*10)) & 1023u)/1023.f;
            pixels[i][3] = float(value >> 30)/3.f;
        }
        else
        {
            REQUIRE(format == ALMetalPixelFormat::rgba8_unorm);
            for (unsigned c = 0; c < 4; ++c) pixels[i][c] = bytes[i*4+c]/255.f;
        }
    }
    return pixels;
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
        for (bool shadowed : {false, true})
        {
            CAPTURE(hdr, normal_hdr, pbr, queries, shadowed);
            Inputs inputs(f, 31, 27, true, hdr, normal_hdr, pbr, queries);
            perspectiveLampInputs(inputs);
            if (shadowed)
            {
                inputs.enableShadows();
                inputs.shadows.constants.config[3] = 2u;
                for (unsigned i = 0; i < inputs.projector_recipe.size(); ++i)
                    if (i % 2) inputs.projector_recipe[i].shadow_channel = -1;
            }
            const auto original_points = inputs.point_recipe;
            const auto original_projectors = inputs.projector_recipe;
            REQUIRE(ALMetalLampDepth::certify(inputs.base.constants.inverse_projection, true).valid);
            const auto depth = f.read<std::uint32_t>(*inputs.gbuffer->depthStencilTexture());
            const auto stencil = f.stencil(*inputs.gbuffer->depthStencilTexture());
            for (unsigned mode = 0; mode < 7; ++mode)
            {
                // Recreate both lists every time: a previous empty-projector
                // case must not silently erase the next case's projector work.
                inputs.point_recipe = original_points;
                inputs.projector_recipe = original_projectors;
                CAPTURE(mode);
                inputs.all_fullscreen_points = mode == 2;
                if (mode == 1) inputs.projector_recipe.clear();
                if (mode == 3)
                {
                    for (auto& light : inputs.point_recipe)
                    { light.position_radius[2] = -2.e6f; light.position_radius[3] = 1.e6f; }
                    for (auto& light : inputs.projector_recipe)
                    { light.position_radius[2] = -2.e6f; light.position_radius[3] = 1.e6f; }
                }
                if (mode == 4)
                {
                    for (auto& light : inputs.point_recipe)
                    { light.position_radius[2] = 2.f; light.position_radius[3] = .125f; }
                    for (auto& light : inputs.projector_recipe)
                    { light.position_radius[2] = 2.f; light.position_radius[3] = .125f; }
                }
                if (mode == 5)
                {
                    // Centre aligned to an actual covered fragment; the radius
                    // straddles the exact float Z-distance by adjacent values.
                    const float x = ((7.5f / 31.f) * 2.f - 1.f) / .75f;
                    for (unsigned i = 0; i < inputs.point_recipe.size(); ++i)
                    {
                        auto& light = inputs.point_recipe[i];
                        light.position_radius[0] = x; light.position_radius[1] = 0.f;
                        light.position_radius[2] = -1.f/.75f + 1.f;
                        light.position_radius[3] = i % 2 ? std::nextafter(1.f, 2.f) : std::nextafter(1.f, 0.f);
                    }
                    for (unsigned i = 0; i < inputs.projector_recipe.size(); ++i)
                    {
                        auto& light = inputs.projector_recipe[i];
                        std::copy_n(inputs.point_recipe[i].position_radius, 4, light.position_radius);
                    }
                }
                if (mode == 6)
                {
                    // Finite-far perspective still has constant homogeneous Z.
                    // Its W intercept participates in each light's certificate.
                    inputs.base.constants.inverse_projection[15] = .001f;
                }
                else inputs.base.constants.inverse_projection[15] = 0.f;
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

TEST_CASE("almetal: point lamp depth state is restored before a following ordinary projector draw",
          "[almetal][main-lighting-renderpass][lamp-depth]")
{
    @autoreleasepool
    {
        sky_test::Fixture f;
        Inputs inputs(f, 31, 27, true, true, true, false);
        perspectiveLampInputs(inputs);
        for (auto& light : inputs.point_recipe)
        {
            // Every point lies wholly in front of this receiver. Its admitted
            // D nearly1 rejects the geometry. A leaked depth state would also
            // reject the deliberately ordinary, visibly contributing projector.
            light.position_radius[2] = 0.f; light.position_radius[3] = .125f;
        }
        inputs.projector_recipe.resize(1);
        auto& projector = inputs.projector_recipe[0];
        projector.position_radius[2] = .5f; projector.position_radius[3] = 3.f;
        auto reference = lampVariant(inputs, false, false);
        auto restored = lampVariant(inputs, true, false, true, false);
        CHECK(inputs.pixels(*restored) == inputs.pixels(*reference));
        const auto lit = inputs.pixels(*reference);
        inputs.projector_recipe.clear();
        auto dark = lampVariant(inputs, false, false);
        REQUIRE(hasRGBIncrease(lit, inputs.pixels(*dark)));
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
            // Native quality is config.w's low two bits (reverse-Z is config.y).
            inputs.shadows.constants.config[3] = quality;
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
                for (float exposure : {.25f, 1.f, 4.f}) for (bool edr : {false, true})
                {
                    const auto reference_display = lampDisplayed(inputs, *reference, exposure, edr);
                    const auto candidate_display = lampDisplayed(inputs, *candidate, exposure, edr);
                    float max_steps = 0.f; std::size_t changed_display_pixels = 0;
                    for (std::size_t pixel = 0; pixel < reference_display.size(); ++pixel)
                    {
                        bool changed = false;
                        for (unsigned c = 0; c < 3; ++c)
                        {
                            const float steps = 255.f * std::abs(reference_display[pixel][c] -
                                candidate_display[pixel][c]);
                            max_steps = std::max(max_steps, steps); changed |= steps > 0.f;
                            CHECK(steps <= 1.f + 1.e-6f);
                        }
                        changed_display_pixels += changed;
                        CHECK(reference_display[pixel][3] == candidate_display[pixel][3]);
                    }
                    std::cout << "unshadowed_display_parity exposure=" << exposure << " edr=" << edr
                        << " changed_pixels=" << changed_display_pixels << " max_steps=" << max_steps << '\n';
                }
            }
        }
    }
}
