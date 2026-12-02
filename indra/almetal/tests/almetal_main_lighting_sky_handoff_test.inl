/** Actual viewer sky staging followed by native lighting and Temporal motion. */
namespace
{
struct SkyHandoffCapture
{
    struct { ALMetalWorldModernSkyScene scene; } modern_sky;
    const ALMetalRenderTarget* target = nullptr;
    bool modern_sky_valid = true;
    bool modern_sky_drawn = true;
};
struct SkyHandoffReady
{
    ALMetalWorldModernSkyScene sky;
    bool has_sky = false;
};
std::unique_ptr<SkyHandoffReady> stageViewerMainSky(SkyHandoffCapture& capture)
{
    const struct { bool mEmissive = true; } mResourceInputs;
    auto ready = std::make_unique<SkyHandoffReady>();
#include AL_METAL_MAIN_LIGHTING_SKY_STAGE
    return ready;
}
void bindViewerSerialSky(SkyHandoffCapture& capture)
{
    const struct { bool mEmissive = true; } mResourceInputs;
#include AL_METAL_SERIAL_LIGHTING_SKY_BINDING
}

struct SkyHandoffResult
{
    std::vector<std::array<std::uint16_t, 4>> lighting;
    std::vector<std::array<std::uint16_t, 2>> motion;
    std::vector<std::uint8_t> reactive;
    std::vector<float> depth;
};

SkyHandoffResult renderSkyHandoff(sky_test::Fixture& f, bool merged, bool bright)
{
    constexpr bool reverse = true;
    constexpr unsigned side = sky_test::SIDE;
    constexpr auto attachment = ALSkyLayers::starAttachment(true);
    Inputs inputs(f, side, side, reverse, true, true, false, false, attachment);
    inputs.populate(0, 0);
    const auto source_depth = f.read<float>(*inputs.gbuffer->depthStencilTexture());
    const auto source_stencil = f.stencil(*inputs.gbuffer->depthStencilTexture());

    if (bright)
    {
        // The real packed-star producer draws into the selected G-buffer slot.
        // One point is hidden by the left-half opaque geometry; one is sky.
        struct alignas(16) Star { float x, y, z; std::uint32_t rgba; };
        const std::array<Star, 2> stars{{{-.6f, 0.f, 1.f, 0x80ffffffu},
                                       {.6f, 0.f, 1.f, 0x80ffffffu}}};
        const ALMetalWorldModernSkyStarDraw draw{0, 2, false};
        ALMetalWorldModernSkyStars scene;
        scene.vertices = f.buffer(stars); scene.vertex_count = stars.size();
        scene.draws = &draw; scene.draw_count = 1;
        scene.width = scene.height = side;
        scene.star_alpha = 1.f; scene.time = 3.f;
        scene.emissive = scene.hdr = true; scene.reverse_z = reverse;
        sky_test::identity(scene.modelview_projection);
        REQUIRE(f.renderer->renderModernSkyStars(*inputs.gbuffer, scene, &f.error));
    }
    const auto star_bytes = f.bytes(*inputs.gbuffer->colorTexture(attachment));
    REQUIRE(std::any_of(source_depth.begin(), source_depth.end(), [](float d) { return d > 0.f; }));
    REQUIRE(std::any_of(source_depth.begin(), source_depth.end(), [](float d) { return d == 0.f; }));

    // Independent originals for every arm: a previous serial mutation must not
    // initialize the canonical scene later consumed by the merged arm.
    SkyHandoffCapture capture;
    capture.target = inputs.gbuffer.get();
    capture.modern_sky.scene = f.scene(ALSkyLayers::STARS, reverse);
    const float inverse_projection[16]{1,0,0,0, 0,1,0,0, 0,0,0,1, 0,0,-1,0};
    std::copy_n(inverse_projection, 16, capture.modern_sky.scene.constants.inverse_projection);
    REQUIRE(capture.modern_sky.scene.stars_texture == nullptr);
    const auto points = inputs.local(inputs.point_recipe);
    const auto projectors = inputs.projector(inputs.projector_recipe);
    REQUIRE(f.renderer->beginCommandBatch("Viewer sky handoff lighting", &f.error));
    std::unique_ptr<ALMetalRenderTarget> lighting;
    if (merged)
    {
        auto ready = stageViewerMainSky(capture);
        REQUIRE(ready->has_sky);
        REQUIRE(ready->sky.stars_texture == inputs.gbuffer->colorTexture(attachment));
        auto result = f.renderer->renderMainLightingChain(inputs.base, &ready->sky,
            points, projectors, &f.error);
        INFO(f.error);
        REQUIRE(result.status == ALMetalWorldLightingChainStatus::encoded);
        lighting = std::move(result.target);
        ready.reset(); // Later motion cannot borrow the private staged copy.
    }
    else
    {
        bindViewerSerialSky(capture);
        lighting = f.renderer->renderBaseLighting(inputs.base, &f.error);
        REQUIRE(lighting);
        REQUIRE(f.renderer->compositeModernSky(*lighting, *inputs.gbuffer->depthStencilTexture(),
            capture.modern_sky.scene, &f.error));
        REQUIRE(f.renderer->accumulateLocalLights(*lighting, points, &f.error));
        REQUIRE(f.renderer->accumulateProjectorLights(*lighting, projectors, &f.error));
    }
    INFO(f.error); REQUIRE(lighting);
    REQUIRE(f.renderer->commitCommandBatch(&f.error));
    REQUIRE(f.device->waitUntilIdle(&f.error));
    CHECK(f.bytes(*inputs.gbuffer->colorTexture(attachment)) == star_bytes);
    CHECK(f.read<float>(*inputs.gbuffer->depthStencilTexture()) == source_depth);
    CHECK(f.stencil(*inputs.gbuffer->depthStencilTexture()) == source_stencil);

    ALMetalWorldTemporalPreviousDraw previous;
    std::copy_n(inputs.batch.modelview_projection, 16, previous.modelview_projection);
    std::copy_n(inputs.batch.texture_matrix, 16, previous.texture_matrix);
    previous.valid = true;
    ALMetalWorldTemporalMotionScene motion;
    motion.width = motion.height = side;
    motion.opaque_scene = &inputs.opaque_scene;
    motion.depth = inputs.gbuffer->depthStencilTexture();
    motion.previous_opaque = &previous; motion.previous_opaque_count = 1;
    motion.modern_sky = &capture.modern_sky.scene; // Original viewer owner, deliberately.
    motion.reverse_z = reverse; motion.reset = false;
    sky_test::identity(motion.clip_to_previous_clip);
    std::copy_n(inverse_projection, 16, motion.inverse_projection);
    CHECK(motion.modern_sky->stars_texture == inputs.gbuffer->colorTexture(attachment));
    f.error.clear();
    auto output = f.renderer->renderTemporalMotion(motion, &f.error);
    INFO("merged=" << merged << " bright=" << bright << " motion_error=" << f.error);
    REQUIRE(output); // Old production staging fails here with missing canonical stars.
    SkyHandoffResult result;
    result.lighting = f.read<std::array<std::uint16_t, 4>>(*lighting->colorTexture(0));
    result.motion = f.read<std::array<std::uint16_t, 2>>(*output->colorTexture(0));
    result.reactive = f.read<std::uint8_t>(*output->colorTexture(1));
    result.depth = f.read<float>(*output->colorTexture(2));
    unsigned reactive_sky = 0;
    for (unsigned i = 0; i < side * side; ++i)
    {
        if (source_depth[i] > 0.f) CHECK(result.reactive[i] == 0);
        else reactive_sky += result.reactive[i] != 0;
    }
    if (bright) CHECK(reactive_sky > 0);
    else CHECK(reactive_sky == 0);
    return result;
}
}

TEST_CASE("Viewer main lighting publishes the stars attachment to later Temporal motion",
          "[almetal][main-lighting-sky-handoff][temporal][sky]")
{
    @autoreleasepool
    {
        sky_test::Fixture f;
        for (bool bright : {false, true})
        {
            CAPTURE(bright);
            const auto serial = renderSkyHandoff(f, false, bright);
            const auto merged = renderSkyHandoff(f, true, bright);
            CHECK(merged.lighting == serial.lighting);
            CHECK(merged.motion == serial.motion);
            CHECK(merged.reactive == serial.reactive);
            CHECK(merged.depth == serial.depth);
        }
    }
}
