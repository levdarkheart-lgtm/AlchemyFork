/** Genuine pre-transparency capture used by the native Aurora component.
 * SPDX-License-Identifier: LGPL-2.1-only
 */
#include "almetal_world_inputs_fixture.h"
#include "../almetaltemporalworldhistory.h"
#include "../../newview/pipeline_lens_dirt_native.h"
#include "../../newview/pipeline_main_post_transaction_native.h"

#include <cmath>

namespace
{
using Pixel = std::array<float, 4>;
std::vector<Pixel> auroraPixels(const ALMetalTexture& texture, const ALMetalDevice& device, std::string& error)
{
    REQUIRE(texture.descriptor().format == ALMetalPixelFormat::rgba16_float);
    std::vector<std::array<__fp16, 4>> half(std::size_t(texture.width()) * texture.height());
    REQUIRE(texture.readback(device, 0, 0, {}, half.data(), texture.width() * 8, &error));
    INFO(error);
    std::vector<Pixel> out(half.size());
    for (std::size_t i = 0; i < out.size(); ++i)
        std::copy(half[i].begin(), half[i].end(), out[i].begin());
    return out;
}
std::vector<std::uint32_t> auroraPresentationBytes(const ALMetalTexture& texture, const ALMetalDevice& device, std::string& error)
{
    REQUIRE(texture.descriptor().format == ALMetalPixelFormat::bgra8_unorm);
    std::vector<std::uint32_t> bytes(std::size_t(texture.width()) * texture.height());
    REQUIRE(texture.readback(device, 0, 0, {}, bytes.data(), texture.width() * 4, &error));
    return bytes;
}

TEST_CASE("Aurora borrowed main transaction cancels before display and resets on recovery",
          "[metal][aurora-inputs][temporal-exposure]")
{
    Fixture            f;
    constexpr unsigned output_side = 48;
    auto               aurora      = ALMetalAuroraReconstructor::create(*f.device, &f.error);
    INFO(f.error);
    REQUIRE(aurora);
    aurora->setFrameData(f.data);
    ALMetalAuroraDescriptor descriptor{ side, side, output_side, output_side };
    REQUIRE(aurora->prepare(descriptor, &f.error));
    auto source = f.renderer->prepareTemporalTarget(side, side, false, &f.error);
    REQUIRE(source);
    auto opaque = f.renderer->prepareTemporalTarget(side, side, false, &f.error);
    REQUIRE(opaque);
    auto motion = f.renderer->prepareTemporalMotionTarget(side, side, &f.error);
    REQUIRE(motion);
    auto output = f.renderer->prepareTemporalTarget(output_side, output_side, false, &f.error);
    REQUIRE(output);
    ALMetalRenderTargetDescriptor depth_descriptor;
    depth_descriptor.width = depth_descriptor.height = side;
    depth_descriptor.color_attachment_count = 0;
    depth_descriptor.depth_stencil_format = ALMetalPixelFormat::depth32_float;
    depth_descriptor.depth_stencil_shader_read = true;
    auto scene_depth = ALMetalRenderTarget::create(*f.device, depth_descriptor, &f.error);
    INFO(f.error);
    REQUIRE(scene_depth);
    ALMetalRenderTargetDescriptor normals_descriptor;
    normals_descriptor.width = normals_descriptor.height = side;
    normals_descriptor.colors[0].format = ALMetalPixelFormat::rgb10a2_unorm;
    auto normals = ALMetalRenderTarget::create(*f.device, normals_descriptor, &f.error);
    INFO(f.error); REQUIRE(normals);
    auto upload = f.device->makeCommandBuffer("Aurora orchestration fixed HDR and motion inputs", &f.error);
    REQUIRE(upload);
    const std::array<__fp16, 4>        hdr{ .1f, .4f, .8f, .25f };
    std::vector<std::array<__fp16, 4>> colors(side * side, hdr);
    for (unsigned y = 0; y < side; ++y)
        for (unsigned x = side / 2; x < side; ++x)
            colors[y * side + x][0] = 1.2f;
    std::vector<std::array<__fp16, 2>> vectors(side * side);
    std::vector<std::uint8_t>          rejection(side * side, 0);
    constexpr float                    device_depth = .05f;
    std::vector<float>                 depth(side * side, device_depth);
    for (const auto* target : { source.get(), opaque.get() })
        REQUIRE(const_cast<ALMetalTexture*>(target->colorTexture(0))->upload(*upload, 0, 0, {}, colors.data(), side * 8, &f.error));
    REQUIRE(const_cast<ALMetalTexture*>(motion->colorTexture(0))->upload(*upload, 0, 0, {}, vectors.data(), side * 4, &f.error));
    REQUIRE(const_cast<ALMetalTexture*>(motion->colorTexture(1))->upload(*upload, 0, 0, {}, rejection.data(), side, &f.error));
    REQUIRE(const_cast<ALMetalTexture*>(motion->colorTexture(2))->upload(*upload, 0, 0, {}, depth.data(), side * 4, &f.error));
    ALMetalRenderPassConfig clear_depth;
    clear_depth.clear_depth = device_depth;
    clear_depth.depth_store = ALMetalStoreAction::store;
    auto depth_pass = scene_depth->makeRenderPass(clear_depth, &f.error);
    REQUIRE(depth_pass);
    auto depth_encoder = ALMetalRenderEncoder::begin(*upload, *depth_pass, "Aurora authored reversed scene depth", &f.error);
    REQUIRE(depth_encoder);
    REQUIRE(depth_encoder->end(&f.error));
    ALMetalRenderPassConfig clear_normals;
    clear_normals.colors[0].clear = {.5, .5, 0., 0.};
    auto normal_pass = normals->makeRenderPass(clear_normals, &f.error);
    REQUIRE(normal_pass);
    auto normal_encoder = ALMetalRenderEncoder::begin(*upload, *normal_pass,
        "Aurora exposure fixture normals", &f.error);
    REQUIRE(normal_encoder); REQUIRE(normal_encoder->end(&f.error));
    REQUIRE(upload->commitAndWait(&f.error));
    ALMetalWorldDepthOfFieldScene dof;
    dof.source = source.get();
    dof.depth_texture = scene_depth->depthStencilTexture();
    dof.output_width = dof.output_height = output_side;
    // Inverse of the fixed reverse-Z perspective projection below. A depth
    // of .05 is 2 m from the camera, behind the .5 m focal plane.
    dof.inverse_projection[0] = 2.f;
    dof.inverse_projection[5] = 1.f;
    dof.inverse_projection[11] = 10.f;
    dof.inverse_projection[14] = -1.f;
    dof.focal_distance = -.5f;
    dof.tan_pixel_angle = std::tan(1.f / float(output_side));
    dof.blur_constant = 4.f * dof.tan_pixel_angle / 1.414f;
    dof.magnification = 1.f;
    dof.max_cof = 4.f;
    dof.reverse_z = true;
    ALMetalTemporalWorldHistory history;
    auto                        pose = f.batch(0);
    pose.temporal_instance_id        = 917;
    pose.temporal_generation         = 3;
    auto scene                       = f.scene();
    scene.batches                    = &pose;
    scene.batch_count                = 1;
    std::shared_ptr<const ALMetalRenderTarget> last_presentation;
    std::unique_ptr<ALMetalRenderTarget>       latest_bloom;
    std::unique_ptr<ALMetalRenderTarget>       latest_dof;
    std::unique_ptr<ALMetalRenderTarget>       exposure_history;
    float first_adapted_ev = 0.f;
    unsigned                                   settled_true = 0, settled_false = 0, advanced = 0, canceled = 0;
    ALMetalLensDirtPlate                        dirt_cache;
    ALMetalWorldLensDirtScene                   dirt;
    const auto                                 world = [&](std::uint64_t id, bool prepare_dirt)
    {
        ALMetalTemporalWorldHistory::FrameInput input;
        input.world_id    = id;
        input.input_width = input.input_height = side;
        input.output_width = input.output_height = output_side;
        input.mode                               = 8;
        input.jitter_phase_count                 = 18;
        identity(input.camera_mvp);
        REQUIRE(history.beginFrame(input, &f.error));
        REQUIRE(history.stage(scene, nullptr, &f.error));
        f.data->beginFrame(id);
        const auto* display_source = alMetalDisplayPostSource(source.get(), output.get());
        REQUIRE(display_source == output.get());
        if (prepare_dirt)
        {
            const bool warm = dirt_cache.textureFor(dirt, *display_source) != nullptr;
            const auto before_prepare = ALMetalDevice::committedCommandBufferCount();
            REQUIRE(dirt_cache.prepare(*f.renderer, dirt, *display_source, &f.error));
            INFO(f.error);
            REQUIRE(ALMetalDevice::committedCommandBufferCount() == before_prepare + (warm ? 0 : 1));
        }
        else
        {
            // Lose a required plate before the display consumer; the retained
            // previous image and submitted history below must survive this.
            dirt_cache.reset();
        }
        ALMetalWorldTemporalPostConfig config;
        config.width = config.height = output_side;
        config.presentation_width = config.presentation_height = output_side;
        config.bloom_mip_count                                 = 3;
        auto targets                                           = f.renderer->prepareTemporalPostTargets(config, &f.error);
        INFO(f.error);
        REQUIRE(targets);
        REQUIRE(f.renderer->beginMainFrameBatch(id, "Aurora main transaction fixture", &f.error));
        const bool automatic = id != 1;
        const float static_exposure = automatic ? 2.f : .5f;
        ALMetalWorldExposureScene exposure;
        exposure.source = source.get();
        exposure.normal = normals->colorTexture(0);
        exposure.depth = scene_depth->depthStencilTexture();
        exposure.reverse_z = true;
        exposure.previous = automatic && exposure_history ? exposure_history->colorTexture(0) : nullptr;
        exposure.delta_seconds = automatic ? .25f : 0.f;
        exposure.compensation = id == 2 ? -1.f : id == 4 ? 1.f : 0.f;
        if (!automatic)
            exposure.min_ev = exposure.max_ev = 0.f;
        if (id == 3)
            CHECK_FALSE(exposure.previous);
        if (id == 4)
            REQUIRE(exposure.previous);
        auto adapted = f.renderer->renderExposure(exposure, &f.error);
        INFO(f.error); REQUIRE(adapted);
        const auto* adapted_scale = automatic ? adapted->colorTexture(0) : nullptr;
        auto hint = f.renderer->prepareTemporalExposure(static_exposure, adapted_scale, &f.error);
        INFO(f.error); REQUIRE(hint);
        latest_dof = f.renderer->renderDepthOfField(dof, &f.error);
        INFO(f.error);
        REQUIRE(latest_dof);
        REQUIRE(latest_dof->descriptor().width == side);
        REQUIRE(latest_dof->descriptor().height == side);
        ALMetalAuroraFrame frame;
        const auto         jitter                               = history.jitterPixels();
        frame.jitter_x                                          = jitter[0];
        frame.jitter_y                                          = jitter[1];
        frame.jitter_phase_count                                = 18;
        frame.reset                                             = history.resetRequired();
        frame.projection                                        = { .5f, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, -1, 0, 0, .1f, 0 };
        ALMetalAuroraReconstructor::Ticket ticket               = 0;
        bool                               current_presentation = false, post = true, opaque_active = true;
        // Keep the sharp opaque input used by Aurora's reactive comparison.
        REQUIRE(f.renderer->encodeAuroraUpscale(*aurora, descriptor, *latest_dof->colorTexture(0), *opaque->colorTexture(0), *motion, *output,
                                                frame, ticket, &f.error, hint->colorTexture(0)));
        INFO(f.error);
        REQUIRE(ticket);
        auto completion = f.renderer->commandBatchCompletion();
        REQUIRE(completion);
        REQUIRE(f.renderer->observeCommandBatchSettlement(
            [&](bool committed)
            {
                if (committed)
                {
                    ++settled_true;
                    REQUIRE(current_presentation);
                    REQUIRE(aurora->submitted(ticket, &f.error));
                    REQUIRE(history.commit(id, &f.error));
                    ++advanced;
                }
                else
                {
                    ++settled_false;
                    aurora->abandon(ticket);
                    history.abandon();
                    history.invalidate();
                    aurora->invalidate();
                }
                ticket = 0;
            },
            &f.error));
        const auto* plate = dirt_cache.textureFor(dirt, *output);
        ALMetalMainPostDisplayEligibility eligibility{ true, true, true, true, true, true, true, plate != nullptr, true, true };
        if (eligibility.ready())
        {
            ALMetalWorldBloomScene bloom;
            bloom.source    = output.get();
            bloom.mip_count = 3;
            bloom.threshold = 100.f;
            bloom.knee      = 0.f; // RGB below threshold: alpha alone supplies legacy glow.
            latest_bloom    = f.renderer->renderBloom(bloom, &f.error, nullptr, std::move(targets->bloom));
            INFO(f.error);
            REQUIRE(latest_bloom);
            ALMetalWorldDisplayPostScene display;
            display.source         = output.get();
            display.hdr            = true;
            display.static_exposure = static_exposure;
            display.adapted_exposure_texture = adapted_scale;
            display.bloom_texture  = latest_bloom->colorTexture(0);
            display.bloom_strength = .325f;
            display.lens_dirt_texture = plate;
            display.lens_dirt_strength = 1.f;
            REQUIRE(plate->width() == output_side);
            REQUIRE(plate->height() == output_side);
            auto displayed         = f.renderer->renderDisplayPost(display, &f.error, std::move(targets->display));
            INFO(f.error);
            REQUIRE(displayed);
            ALMetalWorldPresentationScene final;
            final.source       = displayed.get();
            final.output_width = final.output_height = output_side;
            auto presented = f.renderer->renderPresentationPost(final, &f.error, std::move(targets->presentation));
            INFO(f.error);
            REQUIRE(presented);
            last_presentation    = std::move(presented);
            current_presentation = true;
        }
        auto cancel = [&]
        {
            ++canceled;
            f.renderer->cancelCommandBatch();
            if (ticket)
            {
                aurora->abandon(ticket);
                ticket = 0;
                history.abandon();
                history.invalidate();
                aurora->invalidate();
            }
        };
        const bool rejected = alMetalCancelIncompleteTemporalPost(true, current_presentation, post, opaque_active, cancel);
        REQUIRE(rejected == !prepare_dirt);
        REQUIRE_FALSE(alMetalCancelIncompleteTemporalPost(true, current_presentation, post, opaque_active, cancel));
        if (post)
        {
            REQUIRE(f.renderer->commitCommandBatch(&f.error));
            const auto metered = auroraPixels(*adapted->colorTexture(0), *f.device, f.error).front();
            __fp16 effective{};
            REQUIRE(hint->colorTexture(0)->readback(*f.device, 0, 0, {},
                &effective, sizeof(effective), &f.error));
            CHECK(effective == static_cast<__fp16>(static_exposure * (automatic ? metered[0] : 1.f)));
            const auto diagnostic = aurora->diagnostics();
            REQUIRE(diagnostic.submitted);
            REQUIRE(diagnostic.exposure_parameters);
            float consumed = 0.f;
            REQUIRE(diagnostic.exposure_parameters->readback(*f.device, diagnostic.exposure_parameter_offset,
                &consumed, sizeof(consumed), &f.error));
            CAPTURE(id, float(effective), consumed);
            CHECK(consumed == float(effective));
            // Flat blue and green plateaus let us detect accidental HDR
            // multiplication even as the exposure varies and history grows.
            const auto hdr_output = auroraPixels(*output->colorTexture(0), *f.device, f.error);
            const auto& plateau = hdr_output[output_side * (output_side / 2) + output_side / 4];
            CHECK(std::abs(plateau[1] - float(hdr[1])) < .015f);
            CHECK(std::abs(plateau[2] - float(hdr[2])) < .015f);
            if (id == 3)
            {
                const auto expected = metered[2] * (1.f - std::exp(-exposure.speed_up * exposure.delta_seconds));
                CHECK(std::abs(metered[1] - expected) < .008f);
                first_adapted_ev = metered[1];
            }
            if (id == 4)
            {
                const auto rate = metered[2] > first_adapted_ev ? exposure.speed_up : exposure.speed_down;
                const auto expected = std::lerp(first_adapted_ev, metered[2],
                    1.f - std::exp(-rate * exposure.delta_seconds));
                CHECK(std::abs(metered[1] - expected) < .008f);
            }
            exposure_history = std::move(adapted);
        }
        if (!prepare_dirt)
        {
            REQUIRE(completion->status() == ALMetalCommandStatus::unknown);
            REQUIRE(completion->isComplete());
            // The viewer discards the abandoned exposure publication and
            // reboots from EV 0 rather than binding an unsubmitted texture.
            exposure_history.reset();
        }
        return frame.reset;
    };
    REQUIRE(world(1, true));
    REQUIRE(last_presentation);
    REQUIRE(last_presentation->descriptor().width == output_side);
    REQUIRE(last_presentation->descriptor().height == output_side);
    const auto sharp = auroraPixels(*source->colorTexture(0), *f.device, f.error);
    const auto defocused = auroraPixels(*latest_dof->colorTexture(0), *f.device, f.error);
    REQUIRE(defocused.size() == sharp.size());
    unsigned defocused_pixels = 0;
    for (std::size_t i = 0; i < sharp.size(); ++i)
    {
        REQUIRE(defocused[i][3] == sharp[i][3]);
        defocused_pixels += defocused[i][0] != sharp[i][0];
    }
    REQUIRE(defocused_pixels > 0);
    const auto previous = last_presentation;
    REQUIRE(latest_bloom);
    const auto* bloom_texture = latest_bloom->colorTexture(0);
    REQUIRE(bloom_texture->descriptor().format == ALMetalPixelFormat::rg11b10_float);
    std::vector<std::uint32_t> bloom_pixels(bloom_texture->width() * bloom_texture->height());
    REQUIRE(bloom_texture->readback(*f.device, 0, 0, {}, bloom_pixels.data(), bloom_texture->width() * 4, &f.error));
    REQUIRE(std::any_of(bloom_pixels.begin(), bloom_pixels.end(), [](auto p) { return p != 0; }));
    const auto before    = auroraPresentationBytes(*previous->colorTexture(0), *f.device, f.error);
    const auto submitted = ALMetalDevice::committedCommandBufferCount(), accepted = history.stats().submitted_worlds;
    const auto phase = history.stats().jitter_phase, parity = aurora->stats().parity;
    pose.modelview_projection[12] = .25f;
    REQUIRE_FALSE(world(2, false));
    REQUIRE(ALMetalDevice::committedCommandBufferCount() == submitted);
    REQUIRE(history.stats().submitted_worlds == accepted);
    REQUIRE(history.stats().jitter_phase == phase);
    REQUIRE(aurora->stats().parity == parity);
    REQUIRE_FALSE(aurora->stats().history_valid);
    REQUIRE(last_presentation == previous);
    REQUIRE(auroraPresentationBytes(*previous->colorTexture(0), *f.device, f.error) == before);
    REQUIRE(settled_true == 1);
    REQUIRE(settled_false == 1);
    REQUIRE(canceled == 1);
    REQUIRE(advanced == 1);
    REQUIRE(world(3, true));
    REQUIRE(last_presentation != previous);
    REQUIRE(history.stats().submitted_worlds == 2);
    REQUIRE(settled_true == 2);
    REQUIRE(settled_false == 1);
    REQUIRE(advanced == 2);
    REQUIRE(aurora->stats().submitted_calls == 2);
    REQUIRE(aurora->stats().abandoned_calls == 1);
    const auto recovered = last_presentation;
    REQUIRE_FALSE(world(4, true));
    REQUIRE(last_presentation != recovered);
    REQUIRE(history.stats().submitted_worlds == 3);
    REQUIRE(aurora->stats().submitted_calls == 3);
    REQUIRE(settled_true == 3);
    REQUIRE(settled_false == 1);
}
} // namespace

TEST_CASE("Aurora opaque input is captured before actual blended world color", "[metal][aurora-inputs]")
{
    Fixture f;
    auto    s     = f.scene();
    s.hdr         = true;
    s.reverse_z   = true;
    s.batch_count = 0;
    auto gbuffer  = f.renderer->render(s, &f.error);
    INFO(f.error);
    REQUIRE(gbuffer);
    auto hdr = f.renderer->prepareTemporalTarget(side, side, false, &f.error);
    REQUIRE(hdr);
    auto opaque = f.renderer->prepareTemporalTarget(side, side, false, &f.error);
    REQUIRE(opaque);
    const std::array<__fp16, 4>        blue{ .05f, .1f, .3f, .2f };
    std::vector<std::array<__fp16, 4>> background(side * side, blue);
    auto                               upload = f.device->makeCommandBuffer("Aurora pre-transparency input fixture", &f.error);
    REQUIRE(upload);
    REQUIRE(const_cast<ALMetalTexture*>(hdr->colorTexture(0))->upload(*upload, 0, 0, {}, background.data(), side * 8, &f.error));
    REQUIRE(upload->commitAndWait(&f.error));

    Fixture::Geometry geometry{};
    const float       positions[4][2]{ { -.7f, -.7f }, { .7f, -.7f }, { .7f, .7f }, { -.7f, .7f } };
    for (unsigned i = 0; i < 4; ++i)
    {
        std::copy_n(positions[i], 2, geometry.positions[i]);
        geometry.positions[i][2] = .3f;
        geometry.positions[i][3] = 1.f;
        geometry.normals[i][2]   = 1.f;
        std::fill_n(geometry.colors[i], 4, std::uint8_t(255));
    }
    const std::array<std::uint16_t, 6> indices{ 0, 1, 2, 0, 2, 3 };
    auto                               leaf = f.batch(0);
    leaf.vertices                           = f.buffer(&geometry, sizeof(geometry));
    leaf.indices                            = f.buffer(indices.data(), sizeof(indices));
    leaf.index_count                        = 6;
    leaf.vertex_count                       = 4;
    const std::array<__fp16, 4> green{ .1f, .8f, .1f, .75f };
    leaf.diffuse_textures[0]     = f.texture(ALMetalPixelFormat::rgba16_float, 1, green.data(), 8);
    leaf.post_water_alpha        = true;
    leaf.pre_water_fullbright    = true;
    leaf.pre_water_minimum_alpha = .004f;

    ALMetalWorldAlphaEnvironment environment;
    environment.water_plane[2] = 1.f;
    environment.water_plane[3] = -100.f;
    environment.water_fog[0] = environment.water_fog[2] = 1.f;
    environment.glow_max_y[0]                           = 1.f;
    environment.glow_max_y[2]                           = -1.f;
    environment.glow_max_y[3]                           = 1.f;
    environment.light_direction[2]                      = 1.f;
    environment.atmospheric[1] = environment.atmospheric[2] = environment.atmospheric[3] = 1.f;
    environment.atmos_sunlit[3] = environment.atmos_sunlit_linear[3] = 1.f;
    environment.environment[0]                                       = 1.f;
    for (unsigned i = 0; i < 3; ++i)
        environment.eye_to_sky[i][i] = 1.f;
    ALMetalWorldLegacyAlphaLighting lighting;
    lighting.sun_direction[2] = 1.f;
    lighting.parameters[0]    = 128.f;
    lighting.parameters[1]    = .004f;
    lighting.parameters[2]    = 1.f;
    ALMetalTextureDescriptor cube;
    cube.type   = ALMetalTextureType::texture_cube;
    cube.format = ALMetalPixelFormat::rgba8_unorm;
    cube.usage  = ALMetalTextureUsage::shader_read;
    auto black  = ALMetalTexture::create(*f.device, cube, &f.error);
    REQUIRE(black);
    auto cube_upload = f.device->makeCommandBuffer("Aurora neutral forward environment", &f.error);
    REQUIRE(cube_upload);
    const std::uint8_t zero[4]{ 0, 0, 0, 255 };
    for (unsigned face = 0; face < 6; ++face)
        REQUIRE(black->upload(*cube_upload, 0, face, {}, zero, 4, &f.error));
    REQUIRE(cube_upload->commitAndWait(&f.error));

    auto descriptor                      = hdr->descriptor();
    descriptor.colors[0].texture         = hdr->colorTexture(0);
    descriptor.depth_stencil_format      = gbuffer->descriptor().depth_stencil_format;
    descriptor.depth_stencil_shader_read = true;
    descriptor.depth_stencil_texture     = gbuffer->depthStencilTexture();
    auto continuation                    = ALMetalRenderTarget::create(*f.device, descriptor, &f.error);
    REQUIRE(continuation);
    ALMetalWorldOpaquePostDeferredScene forward;
    forward.width = forward.height = side;
    forward.hdr                    = true;
    forward.reverse_z              = true;
    forward.batches                = &leaf;
    forward.batch_count            = 1;
    forward.gbuffer                = gbuffer.get();
    forward.composed_lighting      = continuation.get();
    forward.alpha_environment      = &environment;
    forward.alpha_lighting         = &lighting;
    forward.legacy_environment     = black.get();
    forward.reconstruction_opaque  = opaque.get();
    REQUIRE(f.renderer->beginCommandBatch("Aurora actual color producer and pre-transparency capture", &f.error));
    auto final = f.renderer->renderOpaquePostDeferred(forward, std::move(continuation), &f.error);
    INFO(f.error);
    REQUIRE(final);
    REQUIRE(f.renderer->commitCommandBatch(&f.error));
    INFO(f.error);
    const auto before = auroraPixels(*opaque->colorTexture(0), *f.device, f.error),
               after  = auroraPixels(*final->colorTexture(0), *f.device, f.error);
    const auto center = (side / 2) * side + side / 2, corner = 1u;
    for (unsigned c = 0; c < 4; ++c)
    {
        REQUIRE(before[center][c] == float(blue[c]));
        REQUIRE(before[corner][c] == float(blue[c]));
    }
    REQUIRE(after[center][1] > before[center][1] + .1f);
    REQUIRE(after[center][0] != before[center][0]);
    for (unsigned c = 0; c < 3; ++c)
        REQUIRE(after[corner][c] == before[corner][c]);

    SECTION("Opaque-only path still initializes the genuine capture")
    {
        forward.batch_count               = 0;
        forward.composed_lighting         = final.get();
        auto next_descriptor              = final->descriptor();
        next_descriptor.colors[0].texture = final->colorTexture(0);
        auto borrowed                     = ALMetalRenderTarget::create(*f.device, next_descriptor, &f.error);
        REQUIRE(borrowed);
        forward.composed_lighting = borrowed.get();
        auto result               = f.renderer->renderOpaquePostDeferred(forward, std::move(borrowed), &f.error);
        INFO(f.error);
        REQUIRE(result);
        const auto captured = auroraPixels(*opaque->colorTexture(0), *f.device, f.error);
        REQUIRE(captured == after);
    }
}
