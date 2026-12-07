/**
 * @file almetal_edr_reconstruction_test.mm
 * @brief Joined reconstruction, EDR post ownership and independent SDR products.
 * SPDX-License-Identifier: LGPL-2.1-only
 */
#include "../almetalworld.h"
#include "../almetalsurface.h"
#include "../almetaluirenderer.h"
#include <SDL3/SDL.h>
#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <memory>
#include <vector>

namespace
{
using Pixel = std::array<float, 4>;
constexpr unsigned IW = 48, IH = 36, OW = 72, OH = 54;
struct Settlement { unsigned committed = 0, abandoned = 0; bool history = false; };

float peak(const std::vector<Pixel>& values)
{
    float result = 0.f;
    bool finite = true;
    for (const auto& value : values)
    {
        for (float channel : value) finite &= std::isfinite(channel);
        result = std::max({result, value[0], value[1], value[2]});
    }
    CHECK(finite);
    return result;
}

struct Fixture
{
    std::string error;
    std::unique_ptr<ALMetalDevice> device;
    std::unique_ptr<ALMetalWorldGBufferRenderer> world;
    std::shared_ptr<ALMetalWorldFrameData> frame_data;
    std::unique_ptr<ALMetalTemporalScaler> temporal;
    std::unique_ptr<ALMetalAuroraReconstructor> aurora;
    ALMetalTemporalScalerDescriptor temporal_descriptor{IW, IH, OW, OH};
    ALMetalAuroraDescriptor aurora_descriptor{IW, IH, OW, OH};
    std::unique_ptr<ALMetalRenderTarget> source, motion, raw, resolved;

    Fixture()
    {
        device = ALMetalDevice::create(&error, ALMetalResourcePlanMode::enabled);
        INFO(error); REQUIRE(device);
        world = ALMetalWorldGBufferRenderer::create(*device, 1, &error);
        INFO(error); REQUIRE(world);
        frame_data = ALMetalWorldFrameData::create(*device, &error); REQUIRE(frame_data);
        frame_data->beginFrame(1); world->setFrameData(frame_data);
        source = target(IW, IH, ALMetalPixelFormat::rgba16_float);
        auto upload = device->makeCommandBuffer("EDR reconstruction authored input", &error);
        REQUIRE(upload);
        std::vector<std::array<__fp16, 4>> pixels(IW * IH);
        for (auto& pixel : pixels) pixel = {4.f, 2.f, 1.f, .375f};
        REQUIRE(const_cast<ALMetalTexture*>(source->colorTexture(0))->upload(
            *upload, 0, 0, {}, pixels.data(), IW * 8, &error));
        REQUIRE(upload->commitAndWait(&error)); INFO(error);
    }
    ~Fixture()
    {
        // Settlement callbacks may still reference these owned reconstructors.
        if (world) world->cancelCommandBatch();
        if (device) device->waitUntilIdle();
    }
    std::unique_ptr<ALMetalRenderTarget> target(unsigned width, unsigned height,
        ALMetalPixelFormat format)
    {
        ALMetalRenderTargetDescriptor descriptor;
        descriptor.width = width; descriptor.height = height;
        descriptor.colors[0].format = format;
        descriptor.label = "EDR reconstruction fixture target";
        auto result = ALMetalRenderTarget::create(*device, descriptor, &error);
        INFO(error); REQUIRE(result); return result;
    }
    std::vector<Pixel> readFloat(const ALMetalTexture& texture)
    {
        REQUIRE(texture.descriptor().format == ALMetalPixelFormat::rgba16_float);
        std::vector<std::array<__fp16, 4>> bytes(texture.width() * texture.height());
        REQUIRE(texture.readback(*device, 0, 0, {}, bytes.data(), texture.width() * 8, &error));
        INFO(error);
        std::vector<Pixel> result(bytes.size());
        for (unsigned p = 0; p < result.size(); ++p)
            for (unsigned c = 0; c < 4; ++c) result[p][c] = bytes[p][c];
        return result;
    }
    std::vector<Pixel> readSDR(const ALMetalTexture& texture)
    {
        REQUIRE(texture.descriptor().format == ALMetalPixelFormat::bgra8_unorm);
        std::vector<std::array<std::uint8_t, 4>> bytes(texture.width() * texture.height());
        REQUIRE(texture.readback(*device, 0, 0, {}, bytes.data(), texture.width() * 4, &error));
        INFO(error);
        std::vector<Pixel> result(bytes.size());
        for (unsigned p = 0; p < result.size(); ++p)
            result[p] = {bytes[p][2] / 255.f, bytes[p][1] / 255.f,
                bytes[p][0] / 255.f, bytes[p][3] / 255.f};
        return result;
    }
    ALMetalWorldTemporalPostTargets post(bool edr, bool reference = false)
    {
        ALMetalWorldTemporalPostConfig config;
        config.width = config.presentation_width = OW;
        config.height = config.presentation_height = OH;
        config.hdr = true; config.edr_output = edr; config.reference_capture = reference;
        auto result = world->prepareTemporalPostTargets(config, &error);
        INFO(error); REQUIRE(result); return std::move(*result);
    }
    ALMetalWorldDisplayPostScene display(const ALMetalRenderTarget& input,
        bool edr, float headroom = 4.f)
    {
        ALMetalWorldDisplayPostScene scene;
        scene.source = &input; scene.hdr = true;
        scene.edr_output = edr; scene.edr_headroom = headroom;
        scene.static_exposure = .5f;
        return scene;
    }
    ALMetalWorldPresentationScene presentation(const ALMetalRenderTarget& input,
        bool edr, float headroom = 4.f)
    {
        ALMetalWorldPresentationScene scene;
        scene.source = &input; scene.edr_output = edr; scene.edr_headroom = headroom;
        scene.output_width = OW; scene.output_height = OH;
        return scene;
    }
    void prepareReconstruction(bool use_aurora)
    {
        if (use_aurora)
        {
            aurora = ALMetalAuroraReconstructor::create(*device, &error);
            INFO(error); REQUIRE(aurora);
            REQUIRE(aurora->prepare(aurora_descriptor, &error)); INFO(error);
            aurora->setFrameData(frame_data);
        }
        else
        {
            temporal = ALMetalTemporalScaler::create(*device, &error);
            INFO(error); REQUIRE(temporal);
            ALMetalTemporalScalerRequirements requirements;
            REQUIRE(temporal->prepare(temporal_descriptor, requirements, &error)); INFO(error);
            raw = world->prepareTemporalTarget(OW, OH,
                alMetalHasUsage(requirements.output_usage, ALMetalTextureUsage::shader_write), &error);
            INFO(error); REQUIRE(raw);
        }
        resolved = world->prepareTemporalTarget(OW, OH, false, &error);
        INFO(error); REQUIRE(resolved);
        motion = world->prepareTemporalMotionTarget(IW, IH, &error);
        INFO(error); REQUIRE(motion);
        auto upload = device->makeCommandBuffer("EDR authored static reconstruction motion", &error);
        REQUIRE(upload);
        std::vector<std::array<__fp16, 2>> vectors(IW * IH, {0, 0});
        std::vector<std::uint8_t> confidence(IW * IH, 0);
        std::vector<float> depth(IW * IH, .75f);
        REQUIRE(const_cast<ALMetalTexture*>(motion->colorTexture(0))->upload(
            *upload, 0, 0, {}, vectors.data(), IW * 4, &error));
        REQUIRE(const_cast<ALMetalTexture*>(motion->colorTexture(1))->upload(
            *upload, 0, 0, {}, confidence.data(), IW, &error));
        REQUIRE(const_cast<ALMetalTexture*>(motion->colorTexture(2))->upload(
            *upload, 0, 0, {}, depth.data(), IW * 4, &error));
        REQUIRE(upload->commitAndWait(&error)); INFO(error);
    }
    std::shared_ptr<Settlement> encodeReconstruction(const ALMetalTexture* exposure)
    {
        auto settlement = std::make_shared<Settlement>();
        if (aurora)
        {
            ALMetalAuroraFrame frame;
            frame.projection = {.5f, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, -1, 0, 0, .1f, 0};
            frame.reset = true; frame.jitter_phase_count = 18;
            ALMetalAuroraReconstructor::Ticket ticket = 0;
            REQUIRE(world->encodeAuroraUpscale(*aurora, aurora_descriptor,
                *source->colorTexture(0), *source->colorTexture(0), *motion,
                *resolved, frame, ticket, &error, exposure)); INFO(error); REQUIRE(ticket);
            REQUIRE(world->observeCommandBatchSettlement([this, ticket, settlement](bool committed)
            {
                if (committed)
                {
                    ++settlement->committed;
                    settlement->history = aurora->submitted(ticket, &error);
                }
                else { ++settlement->abandoned; aurora->abandon(ticket); }
            }, &error));
        }
        else
        {
            ALMetalTemporalScalerFrame frame; frame.reset = true;
            ALMetalTemporalScaler::Ticket ticket = 0;
            REQUIRE(world->encodeTemporalUpscale(*temporal, temporal_descriptor,
                *source->colorTexture(0), *motion, *raw, frame, ticket, &error, exposure));
            INFO(error); REQUIRE(ticket);
            REQUIRE(world->resolveTemporalColor(*source, *raw, *resolved, &error)); INFO(error);
            REQUIRE(world->observeCommandBatchSettlement([this, ticket, settlement](bool committed)
            {
                if (committed)
                {
                    ++settlement->committed;
                    settlement->history = temporal->submitted(ticket, &error);
                }
                else { ++settlement->abandoned; temporal->abandon(ticket); }
            }, &error));
        }
        return settlement;
    }
    unsigned encodedCalls() const
    {
        return aurora ? aurora->stats().encoded_calls : temporal->stats().encoded_calls;
    }
    bool historyValid() const
    {
        return aurora ? aurora->stats().history_valid : temporal->stats().history_valid;
    }
};

// A real isolated CAMetalLayer, not a fake capability result. No drawable is
// acquired or shown: this case tests output ownership and SDR bytes, not EDR
// screen brightness or the viewer's fullscreen snapshot UI policy.
struct Video
{
    bool owns_video = false;
    Video()
    {
        if ((SDL_WasInit(SDL_INIT_VIDEO) & SDL_INIT_VIDEO) == 0)
        {
            if (!SDL_InitSubSystem(SDL_INIT_VIDEO))
                SKIP("Actual EDR surface unavailable: " << SDL_GetError());
            owns_video = true;
        }
    }
    ~Video() { if (owns_video) SDL_QuitSubSystem(SDL_INIT_VIDEO); }
};
struct DestroyWindow
{
    void operator()(SDL_Window* window) const { if (window) SDL_DestroyWindow(window); }
};
struct Surface
{
    Video video;
    std::unique_ptr<SDL_Window, DestroyWindow> window;
    std::unique_ptr<ALMetalSurface> surface;
    explicit Surface(Fixture& f)
    {
        const auto properties = SDL_CreateProperties(); REQUIRE(properties);
        SDL_SetStringProperty(properties, SDL_PROP_WINDOW_CREATE_TITLE_STRING, "Alchemy EDR SDR-product test");
        SDL_SetNumberProperty(properties, SDL_PROP_WINDOW_CREATE_WIDTH_NUMBER, OW);
        SDL_SetNumberProperty(properties, SDL_PROP_WINDOW_CREATE_HEIGHT_NUMBER, OH);
        SDL_SetBooleanProperty(properties, SDL_PROP_WINDOW_CREATE_HIDDEN_BOOLEAN, true);
        window.reset(SDL_CreateWindowWithProperties(properties));
        SDL_DestroyProperties(properties);
        if (!window) SKIP("Actual EDR surface unavailable: " << SDL_GetError());
        surface = ALMetalSurface::create(window.get(), *f.device, {}, &f.error);
        INFO(f.error); REQUIRE(surface);
        REQUIRE(surface->resize(OW, OH, &f.error));
        REQUIRE(surface->setDisplayOutput(true, &f.error)); INFO(f.error);
        CHECK((SDL_GetWindowFlags(window.get()) & SDL_WINDOW_OPENGL) == 0);
    }
};
}

TEST_CASE("EDR Spatial joins float presentation or abandons its complete command",
          "[almetal][edr-reconstruction][spatial]")
{
    Fixture f;
    REQUIRE(f.world->prepareSpatialUpscale(*f.source, OW, OH, &f.error, true)); INFO(f.error);
    REQUIRE(f.world->beginCommandBatch("EDR Spatial complete output owner", &f.error));
    auto settlement = std::make_shared<Settlement>();
    REQUIRE(f.world->observeCommandBatchSettlement([settlement](bool committed)
    {
        if (committed) ++settlement->committed; else ++settlement->abandoned;
    }, &f.error));
    auto spatial = f.world->renderSpatialUpscale(*f.source, OW, OH, &f.error, true);
    INFO(f.error); REQUIRE(spatial);
    REQUIRE(spatial.color->descriptor().colors[0].format == ALMetalPixelFormat::rgba16_float);
    REQUIRE(spatial.presentation->descriptor().colors[0].format == ALMetalPixelFormat::rgba16_float);
    CHECK(spatial.color_scale == 64.f);
    auto scene = f.presentation(*f.source, true);
    scene.upscaled_color = spatial.color->colorTexture(0);
    scene.upscaled_color_scale = spatial.color_scale;
    SECTION("accepted float output is opaque and still carries highlights")
    {
        auto final = f.world->renderPresentationPost(scene, &f.error, std::move(spatial.presentation));
        INFO(f.error); REQUIRE(final);
        REQUIRE(f.world->commitCommandBatch(&f.error)); INFO(f.error);
        f.device->waitUntilIdle();
        const auto actual = f.readFloat(*final->colorTexture(0));
        CHECK(peak(actual) > 1.f); CHECK(peak(actual) <= 4.f);
        CHECK(std::all_of(actual.begin(), actual.end(), [](const Pixel& p) { return p[3] == 1.f; }));
        CHECK(settlement->committed == 1); CHECK(settlement->abandoned == 0);
    }
    SECTION("invalid downstream presentation cannot submit a partial Spatial result")
    {
        scene.edr_headroom = 0.f;
        const auto committed_before = ALMetalDevice::committedCommandBufferCount();
        CHECK_FALSE(f.world->renderPresentationPost(scene, &f.error, std::move(spatial.presentation)));
        // Validation poisons the borrowed transaction. Its owner still settles
        // it through the ordinary commit boundary, which rejects native commit.
        CHECK_FALSE(f.world->commitCommandBatch(&f.error));
        CHECK(ALMetalDevice::committedCommandBufferCount() == committed_before);
        CHECK_FALSE(f.world->commandBatchActive());
        CHECK(settlement->committed == 0); CHECK(settlement->abandoned == 1);
    }
}

TEST_CASE("Temporal and Aurora share one history commit across EDR headroom and SDR products",
          "[almetal][edr-reconstruction][temporal][aurora]")
{
    const bool use_aurora = GENERATE(false, true);
    CAPTURE(use_aurora);
    Fixture f;
    f.prepareReconstruction(use_aurora);
    REQUIRE(f.world->beginCommandBatch("EDR reconstruction downstream resource tuple", &f.error));
    // Every pooled post owner is acquired before the vendor command becomes
    // opaque. Headroom is display metadata, not scaler/exposure/history input.
    auto h1 = f.post(true);
    auto h4 = f.post(true, true);
    auto sdr = f.post(false);
    auto exposure = f.world->prepareTemporalExposure(.5f, nullptr, &f.error);
    INFO(f.error); REQUIRE(exposure);
    auto settlement = f.encodeReconstruction(exposure->colorTexture(0));
    REQUIRE(f.encodedCalls() == 1);
    SECTION("prepared outputs retain their color interpretation and one history settlement")
    {
        auto display1 = f.world->renderDisplayPost(f.display(*f.resolved, true, 1.f),
            &f.error, std::move(h1.display)); INFO(f.error); REQUIRE(display1);
        auto display4 = f.world->renderDisplayPost(f.display(*f.resolved, true, 4.f),
            &f.error, std::move(h4.display)); INFO(f.error); REQUIRE(display4);
        auto display_sdr = f.world->renderDisplayPost(f.display(*f.resolved, false),
            &f.error, std::move(sdr.display)); INFO(f.error); REQUIRE(display_sdr);
        auto reference = f.world->capturePresentationReference(*display4, &f.error,
            std::move(h4.reference)); INFO(f.error); REQUIRE(reference);
        auto final1 = f.world->renderPresentationPost(f.presentation(*display1, true, 1.f),
            &f.error, std::move(h1.presentation)); INFO(f.error); REQUIRE(final1);
        auto scene4 = f.presentation(*display4, true, 4.f);
        scene4.reference_texture = reference->colorTexture(0); scene4.reference_mode = 1;
        auto final4 = f.world->renderPresentationPost(scene4, &f.error,
            std::move(h4.presentation)); INFO(f.error); REQUIRE(final4);
        auto final_sdr = f.world->renderPresentationPost(f.presentation(*display_sdr, false),
            &f.error, std::move(sdr.presentation)); INFO(f.error); REQUIRE(final_sdr);
        REQUIRE(f.world->commitCommandBatch(&f.error)); INFO(f.error);
        f.device->waitUntilIdle();
        CHECK(settlement->committed == 1); CHECK(settlement->abandoned == 0);
        CHECK(settlement->history); CHECK(f.historyValid()); CHECK(f.encodedCalls() == 1);
        CHECK(final1->descriptor().colors[0].format == ALMetalPixelFormat::rgba16_float);
        CHECK(final4->descriptor().colors[0].format == ALMetalPixelFormat::rgba16_float);
        CHECK(final_sdr->descriptor().colors[0].format == ALMetalPixelFormat::bgra8_unorm);
        CHECK(reference->descriptor().colors[0].format == ALMetalPixelFormat::rgba16_float);
        CHECK(peak(f.readFloat(*f.resolved->colorTexture(0))) > 1.f);
        CHECK(peak(f.readFloat(*final1->colorTexture(0))) <= 1.f);
        CHECK(peak(f.readFloat(*final4->colorTexture(0))) > 1.f);
        CHECK(peak(f.readFloat(*final4->colorTexture(0))) <= 4.f);
        CHECK(f.readFloat(*reference->colorTexture(0)) == f.readFloat(*display4->colorTexture(0)));
        __fp16 hint = 0;
        REQUIRE(exposure->colorTexture(0)->readback(*f.device, 0, 0, {}, &hint, 2, &f.error));
        CHECK(float(hint) == .5f);
    }
    SECTION("wrong prepared output tuple abandons reconstructed history")
    {
        auto display = f.world->renderDisplayPost(f.display(*f.resolved, true),
            &f.error, std::move(h4.display)); INFO(f.error); REQUIRE(display);
        const auto committed_before = ALMetalDevice::committedCommandBufferCount();
        CHECK_FALSE(f.world->renderPresentationPost(f.presentation(*display, true),
            &f.error, std::move(sdr.presentation)));
        CHECK_FALSE(f.world->commitCommandBatch(&f.error));
        CHECK(ALMetalDevice::committedCommandBufferCount() == committed_before);
        CHECK_FALSE(f.world->commandBatchActive());
        CHECK(settlement->committed == 0); CHECK(settlement->abandoned == 1);
        CHECK_FALSE(settlement->history); CHECK_FALSE(f.historyValid());
    }
}

TEST_CASE("SDR snapshot color and UI remain encoded while an actual surface stays EDR",
          "[almetal][edr-reconstruction][snapshot][surface]")
{
    Fixture f;
    Surface platform(f);
    const auto before = platform.surface->info();
    REQUIRE(before.extended_dynamic_range);
    REQUIRE(before.format == ALMetalSurfaceFormat::rgba16_float);
    auto display = f.world->renderDisplayPost(f.display(*f.source, false), &f.error);
    INFO(f.error); REQUIRE(display);
    auto final = f.world->renderPresentationPost(f.presentation(*display, false), &f.error);
    INFO(f.error); REQUIRE(final);
    REQUIRE(final->descriptor().colors[0].format == ALMetalPixelFormat::bgra8_unorm);
    const auto background = f.readSDR(*final->colorTexture(0));
    auto scheduler = ALMetalFrameScheduler::create(*f.device, 2, &f.error);
    INFO(f.error); REQUIRE(scheduler);
    auto ui = ALMetalUIRenderer::createForTexture(*f.device, *scheduler,
        ALMetalPixelFormat::bgra8_unorm, &f.error, false, false);
    INFO(f.error); REQUIRE(ui);
    REQUIRE(ui->setFrameBackground(final->colorTexture(0), &f.error));

    const float positions[3][4] = {{-1,-1,0,1}, {3,-1,0,1}, {-1,3,0,1}};
    const float uv[3][2] = {{0,0}, {2,0}, {0,2}};
    std::array<std::uint8_t, 84> bytes{};
    std::memcpy(bytes.data(), positions, sizeof(positions));
    std::memcpy(bytes.data() + 48, uv, sizeof(uv));
    std::memset(bytes.data() + 72, 255, 12);
    ALMetalBufferDescriptor descriptor;
    descriptor.length = bytes.size(); descriptor.storage = ALMetalStorageMode::shared;
    auto vertices = ALMetalBuffer::create(*f.device, descriptor, &f.error); REQUIRE(vertices);
    REQUIRE(vertices->write(0, bytes.data(), bytes.size(), &f.error));
    ALMetalUIBatch batch;
    batch.vertices = vertices.get(); batch.vertex_count = 3;
    batch.texcoord_offset = 48; batch.color_offset = 72;
    batch.shader = ALMetalUIShader::uniform_color;
    batch.solid_color[0] = .5f; batch.solid_color[1] = .25f;
    batch.solid_color[2] = .125f; batch.solid_color[3] = .5f;
    batch.blend.enabled = true;
    batch.target_width = OW; batch.target_height = OH;
    batch.viewport = {0, 0, OW, OH, 0, 1}; batch.scissor = {0, 0, OW / 2, OH};
    for (unsigned i = 0; i < 4; ++i)
    {
        batch.matrices.modelview[i * 4 + i] = 1;
        batch.matrices.projection[i * 4 + i] = 1;
        batch.matrices.modelview_projection[i * 4 + i] = 1;
        batch.matrices.inverse_projection[i * 4 + i] = 1;
        batch.matrices.texture0[i * 4 + i] = 1;
    }
    REQUIRE(ui->draw(batch, &f.error)); REQUIRE(ui->endFrame(&f.error)); INFO(f.error);
    auto snapshot = ui->takeOutputTexture(); REQUIRE(snapshot);
    REQUIRE(snapshot->descriptor().format == ALMetalPixelFormat::bgra8_unorm);
    // The production ordinary snapshot uses exactly this encoded RGB8 export.
    std::vector<std::array<std::uint8_t, 3>> exported(OW * OH);
    REQUIRE(snapshot->readbackRGB8(*f.device, 0, 0, {}, exported.data(), OW * 3, &f.error));
    const unsigned panel = (OH / 2) * OW + OW / 4;
    const unsigned untouched = (OH / 2) * OW + 3 * OW / 4;
    const std::array<float, 3> authored{.5f, .25f, .125f};
    for (unsigned c = 0; c < 3; ++c)
    {
        CAPTURE(c);
        const int expected = std::lround((authored[c] * .5f + background[panel][c] * .5f) * 255.f);
        CHECK(std::abs(int(exported[panel][c]) - expected) <= 1);
        CHECK(exported[untouched][c] == std::lround(background[untouched][c] * 255.f));
    }
    const auto after = platform.surface->info();
    CHECK(after.generation == before.generation);
    CHECK(after.extended_dynamic_range); CHECK(after.format == before.format);
}
