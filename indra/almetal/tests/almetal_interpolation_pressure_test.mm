/**
 * @file almetal_interpolation_pressure_test.mm
 * @brief Actual bridge/deferred display overlap under optional generation pressure.
 * SPDX-License-Identifier: LGPL-2.1-only
 *
 * This exercises the production bridge and Surface; it does not measure pacing.
 */
#include "../almetaldevice.h"
#include "../almetalframeinterpolationbridge.h"
#include "../almetalpipeline.h"
#include "../almetalresource.h"
#include "../almetalsurface.h"

#import <AppKit/AppKit.h>
#import <Foundation/Foundation.h>
#import <Metal/Metal.h>
#import <QuartzCore/CAMetalLayer.h>
#import <QuartzCore/CATransaction.h>
#include <SDL3/SDL.h>
#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <algorithm>
#include <array>
#include <chrono>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <memory>
#include <mutex>
#include <sstream>
#include <string>
#include <thread>
#include <utility>
#include <vector>

namespace interpolation_pressure
{
using namespace std::chrono_literals;

template<class Predicate> bool eventually(Predicate predicate)
{
    const auto deadline = std::chrono::steady_clock::now() + 3s;
    while (!predicate())
    {
        if (std::chrono::steady_clock::now() >= deadline) return false;
        std::this_thread::sleep_for(1ms);
    }
    return true;
}

struct WindowDeleter
{
    void operator()(SDL_Window* window) const { if (window) SDL_DestroyWindow(window); }
};

// Match the existing surface-resource fixture's contained SDL/Cocoa lifetime.
// Only this fixture's window is shown; it never activates another application.
struct VideoScope
{
    bool owns_video = false;
    VideoScope()
    {
        REQUIRE([NSThread isMainThread]);
        if ((SDL_WasInit(SDL_INIT_VIDEO) & SDL_INIT_VIDEO) == 0)
        {
            if (!SDL_InitSubSystem(SDL_INIT_VIDEO))
                SKIP("Actual pressure Surface unavailable: SDL video: " << SDL_GetError());
            owns_video = true;
        }
    }
    ~VideoScope() { if (owns_video) SDL_QuitSubSystem(SDL_INIT_VIDEO); }
};

struct Fixture
{
    VideoScope video;
    std::string error;
    std::unique_ptr<ALMetalDevice> device;
    std::unique_ptr<SDL_Window, WindowDeleter> window;
    std::unique_ptr<ALMetalSurface> surface;
    std::unique_ptr<ALMetalTexture> ui;
    static constexpr std::uint32_t width = 256, height = 144;

    explicit Fixture(bool require_reference = true)
    {
        const char* api = std::getenv("MTL_DEBUG_LAYER");
        const char* shader = std::getenv("MTL_SHADER_VALIDATION");
        REQUIRE(api); REQUIRE(shader);
        REQUIRE(std::string(api) == "1"); REQUIRE(std::string(shader) == "1");
        device = ALMetalDevice::create(&error, ALMetalResourcePlanMode::enabled);
        INFO(error); REQUIRE(device);
        REQUIRE(device->resourcePlanningMode() == ALMetalResourcePlanMode::enabled);

        const auto properties = SDL_CreateProperties();
        REQUIRE(properties != 0);
        SDL_SetStringProperty(properties, SDL_PROP_WINDOW_CREATE_TITLE_STRING,
            "Alchemy contained interpolation pressure test");
        SDL_SetNumberProperty(properties, SDL_PROP_WINDOW_CREATE_WIDTH_NUMBER, width);
        SDL_SetNumberProperty(properties, SDL_PROP_WINDOW_CREATE_HEIGHT_NUMBER, height);
        SDL_SetBooleanProperty(properties, SDL_PROP_WINDOW_CREATE_HIGH_PIXEL_DENSITY_BOOLEAN, true);
        SDL_SetBooleanProperty(properties, SDL_PROP_WINDOW_CREATE_HIDDEN_BOOLEAN, true);
        window.reset(SDL_CreateWindowWithProperties(properties));
        SDL_DestroyProperties(properties);
        if (!window) SKIP("Actual pressure Surface unavailable: SDL window: " << SDL_GetError());
        surface = ALMetalSurface::create(window.get(), *device, {}, &error);
        INFO(error); REQUIRE(surface);
        REQUIRE(surface->resize(width, height, &error));
        CHECK((SDL_GetWindowFlags(window.get()) & SDL_WINDOW_OPENGL) == 0);
        REQUIRE(SDL_ShowWindow(window.get())); REQUIRE(SDL_SyncWindow(window.get()));
        if (!eventually([&] {
            pump();
            return surface->presentationVisibility().visible;
        })) SKIP("Contained pressure Surface is not actually visible");

        ALMetalTextureDescriptor texture;
        texture.width = width; texture.height = height;
        texture.format = ALMetalPixelFormat::bgra8_unorm;
        texture.storage = ALMetalStorageMode::private_gpu;
        texture.usage = ALMetalTextureUsage::shader_read |
            ALMetalTextureUsage::shader_write | ALMetalTextureUsage::render_target;
        texture.label = "Interpolation pressure mutable UI producer";
        ui = ALMetalTexture::create(*device, texture, &error);
        INFO(error); REQUIRE(ui);
        if (require_reference) presentReferenceFrame();
    }

    ~Fixture()
    {
        if (surface)
        {
            surface->stopDeferredPresentation();
            surface->cancelPendingPairs("contained pressure fixture cleanup");
        }
        surface.reset(); // Metal overlay must disappear before its SDL/Cocoa window.
        window.reset();
    }

    void writeUI(ALMetalCommandBuffer& command, unsigned frame)
    {
        std::vector<std::uint8_t> pixels(std::size_t(width) * height * 4);
        for (std::size_t index = 0; index != pixels.size(); index += 4)
        {
            pixels[index] = static_cast<std::uint8_t>(31 + frame);
            pixels[index + 1] = static_cast<std::uint8_t>(83 + frame);
            pixels[index + 2] = static_cast<std::uint8_t>(149 - frame);
            pixels[index + 3] = 255;
        }
        REQUIRE(ui->upload(command, 0, 0, {}, pixels.data(), width * 4, &error));
    }

    NSWindow* cocoaWindow() const
    {
        return (__bridge NSWindow*)SDL_GetPointerProperty(SDL_GetWindowProperties(window.get()),
            SDL_PROP_WINDOW_COCOA_WINDOW_POINTER, nullptr);
    }

    NSView* ownedOverlay(NSWindow* native) const
    {
        const auto layer = (__bridge CAMetalLayer*)surface->nativeLayer();
        for (NSView* child in native.contentView.subviews)
            if (child.layer == layer) return child;
        return nil;
    }

    void pump()
    {
        SDL_PumpEvents();
        NSWindow* native = cocoaWindow();
        [native.contentView layoutSubtreeIfNeeded];
        [native displayIfNeeded];
        // Catch's main does not run NSApplication's event loop. Input pumping
        // alone does not service that loop's layout/transaction lifecycle.
        // The SDK documents this as one immediate, nonblocking run-loop pass.
        [[NSRunLoop currentRunLoop] limitDateForMode:NSDefaultRunLoopMode];
        [CATransaction flush]; // Commit the test host's extant implicit changes.
        surface->presentationVisibility();
    }

    std::string windowMetadata(const char* stage) const
    {
        NSWindow* native = cocoaWindow();
        NSView* content = native.contentView;
        NSView* overlay = ownedOverlay(native);
        CAMetalLayer* layer = (__bridge CAMetalLayer*)surface->nativeLayer();
        int pixel_width = 0, pixel_height = 0;
        const bool pixels_known = SDL_GetWindowSizeInPixels(window.get(), &pixel_width, &pixel_height);
        std::ostringstream result;
        result << stage << " SDL-window=" << SDL_GetWindowID(window.get())
            << " flags=" << static_cast<std::uint64_t>(SDL_GetWindowFlags(window.get()))
            << " pixel-size-known=" << pixels_known << " pixels=" << pixel_width << 'x' << pixel_height
            << " Cocoa-window=" << bool(native) << " window-number=" << native.windowNumber
            << " visible=" << bool(native.visible) << " miniaturized=" << bool(native.miniaturized)
            << " occlusion=" << static_cast<std::uint64_t>(native.occlusionState)
            << " key=" << bool(native.keyWindow) << " main=" << bool(native.mainWindow)
            << " App-active=" << bool(NSApp.active) << " App-hidden=" << bool(NSApp.hidden)
            << " App-running=" << bool(NSApp.running) << " activation-policy=" << NSApp.activationPolicy
            << " backing-scale=" << native.backingScaleFactor
            << " window-frame=" << NSStringFromRect(native.frame).UTF8String
            << " content-bounds=" << NSStringFromRect(content.bounds).UTF8String
            << " owned-overlay=" << bool(overlay) << " overlay-hidden=" << bool(overlay.hiddenOrHasHiddenAncestor)
            << " overlay-frame=" << NSStringFromRect(overlay.frame).UTF8String
            << " overlay-bounds=" << NSStringFromRect(overlay.bounds).UTF8String
            << " overlay-window-matches=" << bool(overlay.window == native)
            << " layer-attached=" << bool(layer.superlayer)
            << " layer-frame=" << NSStringFromRect(layer.frame).UTF8String
            << " layer-bounds=" << NSStringFromRect(layer.bounds).UTF8String
            << " drawable-size=" << layer.drawableSize.width << 'x' << layer.drawableSize.height
            << " contents-scale=" << layer.contentsScale << " pixel-format=" << layer.pixelFormat
            << " presents-with-transaction=" << bool(layer.presentsWithTransaction);
        return result.str();
    }

    void presentReferenceFrame()
    {
        // Production On admission follows an actual reference native world;
        // a shown window and offscreen interpolation seeds do not establish
        // that baseline. Require this owned Surface's real Off presentation
        // before any Bridge seed or deferred pressure admission.
        struct ReferenceObservation
        {
            std::mutex mutex;
            unsigned callbacks = 0;
            double presented_time = 0.;
        };
        auto observed = std::make_shared<ReferenceObservation>();
        pump();
        INFO(windowMetadata("before-reference"));
        auto drawable = surface->nextDrawable(&error);
        INFO(error); REQUIRE(drawable);
        REQUIRE(drawable->prepareResourceUse(*device, &error));
        auto command = device->makeCommandBuffer("Pressure fixture reference Off world", &error);
        REQUIRE(command);
        const auto graph = command->resourceUsePlan(); REQUIRE(graph);
        ALMetalRenderPassColorConfig clear;
        clear.clear = {.12, .2, .3, 1.};
        auto pass = ALMetalRenderPass::createForColorAttachment(*device,
            drawable->nativeTexture(), ALMetalPixelFormat::bgra8_unorm,
            clear, drawable->resourceView(), &error);
        REQUIRE(pass);
        auto encoder = ALMetalRenderEncoder::begin(*command, *pass,
            "Pressure reference Off clear", &error);
        REQUIRE(encoder); REQUIRE(encoder->end(&error)); encoder.reset(); pass.reset();
        REQUIRE(surface->present(*command, *drawable, &error, 0.,
            [observed](double time) {
                std::lock_guard lock(observed->mutex);
                ++observed->callbacks; observed->presented_time = time;
            }));
        CHECK(graph->stats().valid); CHECK_FALSE(graph->stats().opaque);
        REQUIRE(command->commit(&error));
        REQUIRE(command->waitUntilCompleted(&error));
        REQUIRE(command->status() == ALMetalCommandStatus::completed);
        drawable.reset();
        REQUIRE(eventually([&] {
            pump();
            std::lock_guard lock(observed->mutex); return observed->callbacks == 1;
        }));
        INFO(windowMetadata("after-reference-callback"));
        std::lock_guard lock(observed->mutex);
        REQUIRE(observed->callbacks == 1);
        REQUIRE(std::isfinite(observed->presented_time));
        REQUIRE(observed->presented_time > 0.);
    }
};

// The real producer cannot complete before the next bridge packet is encoded.
// RAII always releases the GPU gate, including assertion/skip unwinding.
struct ProducerGate
{
    id<MTLSharedEvent> event = nil;
    explicit ProducerGate(const ALMetalDevice& device)
    {
        event = [(__bridge id<MTLDevice>)device.nativeHandle() newSharedEvent];
        REQUIRE(event);
    }
    ~ProducerGate() { release(); }
    void wait(ALMetalCommandBuffer& command)
    {
        // Test-only native escape, following deferred-presenter's existing
        // shared-event gate. nativeIdentity grants no GPU encoding permission.
        // This fixture accounts for its opaque scope; it makes no typed-only
        // production-resource claim and introduces no production encoding hook.
        const auto graph = command.resourceUsePlan(); REQUIRE(graph);
        CHECK(graph->stats().valid); CHECK_FALSE(graph->stats().opaque);
        [(__bridge id<MTLCommandBuffer>)command.nativeHandle() encodeWaitForEvent:event value:1];
        CHECK(graph->stats().valid); CHECK(graph->stats().opaque);
    }
    void release() { event.signaledValue = 1; }
};

struct Observation
{
    unsigned burst = 0, slot = 0;
    ALMetalSurfacePairEvent event;
};
struct Journal
{
    std::mutex mutex;
    std::vector<Observation> events;
    std::vector<Observation> snapshot()
    { std::lock_guard lock(mutex); return events; }
};

// Reuse the production input layouts and the existing interpolator fixture's
// 128x72 -> 256x144 camera convention. Immutable real backings are all prepared
// before any shared-event gate, avoiding a hidden wait behind a gated producer.
struct Worlds
{
    Fixture& f;
    ALMetalRetainedBackground::Context context;
    std::shared_ptr<const ALMetalRenderTarget> motion;
    std::vector<std::shared_ptr<const ALMetalRenderTarget>> targets;
    std::vector<ALMetalRetainedBackground::Lease> colors;

    explicit Worlds(Fixture& fixture, unsigned count) : f(fixture)
    {
        if (!ALMetalFrameInterpolator::supported(*f.device))
            SKIP("Classic MetalFX interpolation unsupported on this OS/device");
        auto requirements_owner = ALMetalFrameInterpolator::create(*f.device, &f.error);
        REQUIRE(requirements_owner);
        ALMetalFrameInterpolatorDescriptor descriptor;
        descriptor.input_width = Fixture::width / 2; descriptor.input_height = Fixture::height / 2;
        descriptor.output_width = Fixture::width; descriptor.output_height = Fixture::height;
        descriptor.color_format = descriptor.output_format = ALMetalPixelFormat::bgra8_unorm;
        ALMetalFrameInterpolatorRequirements requirements;
        REQUIRE(requirements_owner->prepare(descriptor, requirements, &f.error));
        context = {f.device.get(), f.surface.get(), f.surface->info().generation,
            Fixture::width, Fixture::height, false, ALMetalPixelFormat::bgra8_unorm, false, 1};
        auto command = f.device->makeCommandBuffer("Prepare coherent pressure input worlds", &f.error);
        REQUIRE(command);
        ALMetalRenderTargetDescriptor target;
        target.width = descriptor.input_width; target.height = descriptor.input_height;
        target.color_attachment_count = 3;
        target.colors[0].format = ALMetalPixelFormat::rg16_float;
        target.colors[0].shader_write = alMetalHasUsage(requirements.motion_usage, ALMetalTextureUsage::shader_write);
        target.colors[1].format = ALMetalPixelFormat::r8_unorm;
        target.colors[2].format = ALMetalPixelFormat::r32_float;
        target.colors[2].shader_write = alMetalHasUsage(requirements.depth_usage, ALMetalTextureUsage::shader_write);
        auto mutable_motion = ALMetalRenderTarget::create(*f.device, target, &f.error);
        REQUIRE(mutable_motion);
        ALMetalRenderPassConfig config;
        config.colors[0].clear = {0, 0, 0, 0};
        config.colors[1].clear = {0, 0, 0, 0};
        config.colors[2].clear = {.75, 0, 0, 0};
        auto pass = mutable_motion->makeRenderPass(config, &f.error); REQUIRE(pass);
        auto encoder = ALMetalRenderEncoder::begin(*command, *pass, "Pressure immutable zero motion/depth", &f.error);
        REQUIRE(encoder); REQUIRE(encoder->end(&f.error)); encoder.reset(); pass.reset();
        motion = std::move(mutable_motion);
        REQUIRE(command->retainUntilCompletion(motion, &f.error));

        target = {};
        target.width = Fixture::width; target.height = Fixture::height;
        target.colors[0].format = context.color_format;
        target.colors[0].shader_write = alMetalHasUsage(requirements.color_usage, ALMetalTextureUsage::shader_write);
        target.depth_stencil_format = ALMetalPixelFormat::depth32_float;
        target.depth_stencil_shader_read = true;
        for (unsigned source = 1; source <= count; ++source)
        {
            auto color = ALMetalRenderTarget::create(*f.device, target, &f.error); REQUIRE(color);
            config = {}; config.colors[0].clear = {.12, .2, .3, 1.};
            config.clear_depth = .75; config.depth_store = ALMetalStoreAction::store;
            pass = color->makeRenderPass(config, &f.error); REQUIRE(pass);
            encoder = ALMetalRenderEncoder::begin(*command, *pass, "Pressure immutable real color/depth", &f.error);
            REQUIRE(encoder); REQUIRE(encoder->end(&f.error)); encoder.reset(); pass.reset();
            targets.push_back(std::move(color));
            REQUIRE(command->retainUntilCompletion(targets.back(), &f.error));
        }
        REQUIRE(command->commitAndWait(&f.error));
        for (unsigned source = 1; source <= count; ++source)
        {
            ALMetalRetainedBackground backing;
            REQUIRE(backing.publish(context, source, targets[source - 1], targets[source - 1], &f.error));
            colors.push_back(backing.find(context)); REQUIRE(colors.back());
        }
    }

    ALMetalFrameInterpolationPacket packet(unsigned source, unsigned world, unsigned previous,
                                           double time, bool reset = false) const
    {
        ALMetalFrameInterpolationPacket packet;
        packet.requested = true; packet.source_frame = source;
        packet.world_time_seconds = time; packet.color_owner = colors.at(source - 1);
        packet.motion_owner = motion;
        // The backend accepts its caller's erased admitted lease. This token
        // tests Bridge retention, not ALNativeFrameBudget's admission policy.
        packet.generation_credit = std::make_shared<unsigned>(world);
        auto& camera = packet.camera;
        camera.context = {context.surface_identity, context.surface_generation,
            context.output_epoch, context.linear_display};
        camera.world_id = world; camera.previous_world_id = previous;
        camera.delta_seconds = .02f; camera.near_plane = .1f; camera.far_plane = 100.f;
        camera.vertical_fov_degrees = 60.f;
        camera.aspect_ratio = float(Fixture::width) / Fixture::height;
        camera.depth_reversed = false; camera.reset = reset;
        return packet;
    }
    ALMetalFrameInterpolationPacket pressure(unsigned source, unsigned previous, double time) const
    {
        auto result = packet(source, 0, previous, time);
        result.disposition = ALMetalFrameInterpolationDisposition::spatial_budget_skip;
        result.motion_owner.reset(); result.generation_credit.reset();
        // A generic suspension remains a hard failure. Only the typed caller
        // disposition represents a source-pinned transient budget omission.
        return result;
    }
    ALMetalRetainedBackground::Lease colorWithContext(unsigned source,
        const ALMetalRetainedBackground::Context& changed) const
    {
        ALMetalRetainedBackground backing;
        REQUIRE(backing.publish(changed, source, targets.at(source - 1), targets.at(source - 1), &f.error));
        auto result = backing.find(changed); REQUIRE(result); return result;
    }
    void seed(ALMetalFrameInterpolationBridge& bridge,
              ALMetalFrameInterpolationDisposition disposition = ALMetalFrameInterpolationDisposition::real_packet)
    {
        for (unsigned source = 1; source <= 2; ++source)
        {
            auto producer = f.device->makeCommandBuffer("Pressure bridge coherent native seed", &f.error);
            REQUIRE(producer); f.writeUI(*producer, source);
            auto real = packet(source, source, source - 1, 1. + source * .02, source == 1);
            real.disposition = disposition;
            REQUIRE(bridge.encode(*f.surface, *producer, *f.ui, &real, &f.error));
            CHECK(bridge.generated() == nullptr);
            REQUIRE(producer->commit(&f.error)); bridge.settle(true);
            REQUIRE(producer->waitUntilCompleted(&f.error));
        }
        CHECK(bridge.status().generated_encoded == 0);
        CHECK(bridge.status().generated_submitted == 0);
    }
};
}

TEST_CASE("Interpolation pressure cannot cancel compatible real display producers in flight",
          "[surface-resource-platform][interpolation-pressure]")
{
    @autoreleasepool
    {
        using namespace interpolation_pressure;
        Fixture f;
        constexpr unsigned bursts = 4;
        Worlds worlds(f, 2 + bursts * 5);
        ALMetalFrameInterpolationBridge bridge(*f.device);
        worlds.seed(bridge);
        auto journal = std::make_shared<Journal>();
        const auto generation = f.surface->info().generation;
        unsigned source = 2, motion_world = 2;
        double time = 1.04;
        for (unsigned burst = 0; burst != bursts; ++burst)
        {
            CAPTURE(burst);
            ProducerGate gate(*f.device);
            std::array<std::shared_ptr<const ALMetalCommandCompletion>, 3> completions;
            const auto prior = journal->snapshot().size();
            const auto stats = f.surface->deferredPresentationStats();

            // No producer/copy/callback wait occurs between these admissions.
            // First two immutable snapshots fill the fixed slots; the third
            // commits real production and explicitly skips display admission.
            for (unsigned slot = 0; slot != completions.size(); ++slot)
            {
                CAPTURE(slot);
                auto producer = f.device->makeCommandBuffer("Pressure-overlap real UI producer", &f.error);
                INFO(f.error); REQUIRE(producer);
                gate.wait(*producer);
                f.writeUI(*producer, ++source); time += .02;
                const auto packet = worlds.pressure(source, motion_world, time);
                REQUIRE(bridge.encode(*f.surface, *producer, *f.ui, &packet, &f.error));
                CHECK(bridge.generated() == nullptr);
                ALMetalDeferredPresenter::Ticket ticket;
                const auto result = f.surface->deferPresentation(*f.device, *producer, *f.ui,
                    {}, 0., [journal, burst, slot](const ALMetalSurfacePairEvent& event) {
                        std::lock_guard lock(journal->mutex);
                        journal->events.push_back({burst, slot, event});
                    }, bridge.presentedHandler(false), ticket, &f.error);
                REQUIRE(result == (slot < 2 ? ALMetalDeferredPresenter::Result::queued
                                            : ALMetalDeferredPresenter::Result::skipped));
                completions[slot] = producer->completionToken(); REQUIRE(completions[slot]);
                REQUIRE(producer->commit(&f.error)); ticket.submitted(); bridge.settle(true);
                CHECK_FALSE(completions[slot]->isComplete());
            }
            CHECK(f.surface->info().generation == generation);
            CHECK(f.surface->deferredPresentationStats().queued == stats.queued + 2);
            CHECK(f.surface->deferredPresentationStats().skipped == stats.skipped + 1);
            CHECK(f.surface->deferredPresentationStats().copy_submitted == stats.copy_submitted);
            CHECK(journal->snapshot().size() == prior);

            gate.release();
            for (const auto& completion : completions)
            {
                REQUIRE(eventually([&] { return completion->isComplete(); }));
                REQUIRE(completion->status() == ALMetalCommandStatus::completed);
            }
            // On the old source, the later Bridge pressure packets invalidate
            // both queued epochs. Their producers succeed, but copies stay at
            // zero and this unchanged production-path oracle fails.
            REQUIRE(eventually([&] {
                return f.surface->deferredPresentationStats().copy_completed == stats.copy_completed + 2;
            }));
            REQUIRE(eventually([&] {
                f.pump();
                const auto events = journal->snapshot();
                return std::count_if(events.begin() + prior, events.end(), [](const auto& item) {
                    return item.event.kind == ALMetalSurfacePairEventKind::realPresented;
                }) == 2;
            }));
            const auto events = journal->snapshot();
            unsigned scheduled = 0, real = 0, positive = 0;
            for (auto item = events.begin() + prior; item != events.end(); ++item)
            {
                CHECK(item->burst == burst); CHECK(item->slot < 2);
                const auto& event = item->event;
                CHECK_FALSE(event.old_epoch); CHECK(event.surface_generation == generation);
                CHECK(event.generated_drawable_id == 0);
                CHECK(event.kind != ALMetalSurfacePairEventKind::generatedPresented);
                CHECK(event.kind != ALMetalSurfacePairEventKind::cancelled);
                CHECK(event.kind != ALMetalSurfacePairEventKind::gpuFailed);
                CHECK(event.kind != ALMetalSurfacePairEventKind::skipped);
                if (event.kind == ALMetalSurfacePairEventKind::scheduled) ++scheduled;
                if (event.kind == ALMetalSurfacePairEventKind::realPresented)
                {
                    ++real;
                    if (std::isfinite(event.presented_time) && event.presented_time > 0.) ++positive;
                }
            }
            CHECK(scheduled == 2); CHECK(real == 2);
            // A compositor may skip the earlier real frame in this burst.
            // At least the final compatible update must actually present.
            CHECK(positive >= 1);

            // After displayed real-only worlds, the first admitted native
            // call ingests its true longer interval but withholds the midpoint
            // that would rewind behind already displayed real input. Only the
            // next consecutive admitted pair may expose generated output.
            for (unsigned recovery = 0; recovery != 2; ++recovery)
            {
                CAPTURE(recovery);
                const auto before = bridge.status();
                const auto copy_before = f.surface->deferredPresentationStats().copy_completed;
                const auto observation_before = journal->snapshot().size();
                auto producer = f.device->makeCommandBuffer("Pressure bridge ingest/resume producer", &f.error);
                REQUIRE(producer); f.writeUI(*producer, ++source); time += .02;
                const auto real = worlds.packet(source, motion_world + 1, motion_world, time);
                REQUIRE(bridge.encode(*f.surface, *producer, *f.ui, &real, &f.error));
                const bool expose_generated = recovery != 0;
                CHECK(bool(bridge.generated()) == expose_generated);
                auto generated = bridge.generatedOwner();
                CHECK(bool(generated) == expose_generated);
                const auto pair_observer = generated ? bridge.pairObserver() : ALMetalSurface::PairObserver{};
                ALMetalDeferredPresenter::Ticket ticket;
                REQUIRE(f.surface->deferPresentation(*f.device, *producer, *f.ui, generated,
                    generated ? bridge.halfInterval() : 0.,
                    [journal, pair_observer, burst, recovery](const ALMetalSurfacePairEvent& event) {
                        if (pair_observer) pair_observer(event);
                        std::lock_guard lock(journal->mutex);
                        journal->events.push_back({burst, recovery + 2, event});
                    }, generated ? std::function<void(double)>{} : bridge.presentedHandler(false),
                    ticket, &f.error) == ALMetalDeferredPresenter::Result::queued);
                REQUIRE(producer->commit(&f.error)); ticket.submitted(); bridge.settle(true); ++motion_world;
                REQUIRE(producer->waitUntilCompleted(&f.error));
                CHECK(bridge.status().generated_encoded == before.generated_encoded + 1);
                CHECK(bridge.status().generated_withheld == before.generated_withheld + (expose_generated ? 0 : 1));
                CHECK(bridge.status().generated_submitted == before.generated_submitted + (expose_generated ? 1 : 0));
                REQUIRE(eventually([&] {
                    return f.surface->deferredPresentationStats().copy_completed == copy_before + 1;
                }));
                REQUIRE(eventually([&] {
                    f.pump();
                    const auto observations = journal->snapshot();
                    const auto count = [&](ALMetalSurfacePairEventKind kind) {
                        return std::count_if(observations.begin() + observation_before, observations.end(),
                            [&](const auto& item) { return item.event.kind == kind; });
                    };
                    return count(ALMetalSurfacePairEventKind::scheduled) == 1 &&
                        count(ALMetalSurfacePairEventKind::realPresented) == 1 &&
                        count(ALMetalSurfacePairEventKind::generatedPresented) == (expose_generated ? 1 : 0);
                }));
                const auto observations = journal->snapshot();
                const auto scheduled_observation = std::find_if(observations.begin() + observation_before,
                    observations.end(), [](const auto& item) {
                        return item.event.kind == ALMetalSurfacePairEventKind::scheduled;
                    });
                REQUIRE(scheduled_observation != observations.end());
                for (auto item = observations.begin() + observation_before; item != observations.end(); ++item)
                {
                    CHECK_FALSE(item->event.old_epoch);
                    CHECK(item->event.kind != ALMetalSurfacePairEventKind::cancelled);
                    CHECK(item->event.kind != ALMetalSurfacePairEventKind::skipped);
                    CHECK(item->event.kind != ALMetalSurfacePairEventKind::gpuFailed);
                    CHECK(item->event.generated_drawable_id == scheduled_observation->event.generated_drawable_id);
                    CHECK(item->event.real_drawable_id == scheduled_observation->event.real_drawable_id);
                }
            }
        }
        CHECK(bridge.status().real_submitted == 2 + bursts * 5);
        CHECK(bridge.status().spatial_budget_skipped == bursts * 3);
        CHECK(bridge.status().generated_encoded == bursts * 2);
        CHECK(bridge.status().generated_withheld == bursts);
        CHECK(bridge.status().generated_submitted == bursts);
        CHECK(bridge.status().real_presented >= bursts);
        f.surface->stopDeferredPresentation();
    }
}

TEST_CASE("Hard Surface generations and explicit camera cuts still reject gated pressure snapshots",
          "[surface-resource-platform][interpolation-pressure]")
{
    @autoreleasepool
    {
        using namespace interpolation_pressure;
        const bool camera_cut = GENERATE(false, true);
        CAPTURE(camera_cut);
        Fixture f;
        Worlds worlds(f, 4);
        ALMetalFrameInterpolationBridge bridge(*f.device);
        worlds.seed(bridge);
        ProducerGate gate(*f.device);
        auto journal = std::make_shared<Journal>();
        auto marker = std::make_shared<unsigned>(1);
        std::weak_ptr<unsigned> retired = marker;
        auto producer = f.device->makeCommandBuffer("Hard-generation pressure producer", &f.error);
        REQUIRE(producer); gate.wait(*producer); f.writeUI(*producer, 1);
        const auto packet = worlds.pressure(3, 2, 1.06);
        REQUIRE(bridge.encode(*f.surface, *producer, *f.ui, &packet, &f.error));
        ALMetalDeferredPresenter::Ticket ticket;
        REQUIRE(f.surface->deferPresentation(*f.device, *producer, *f.ui, {}, 0.,
            [journal, marker](const ALMetalSurfacePairEvent& event) {
                std::lock_guard lock(journal->mutex); journal->events.push_back({0, 0, event});
            }, bridge.presentedHandler(false), ticket, &f.error) == ALMetalDeferredPresenter::Result::queued);
        marker.reset();
        auto completion = producer->completionToken(); REQUIRE(completion);
        REQUIRE(producer->commit(&f.error)); ticket.submitted(); bridge.settle(true);
        const auto generation = f.surface->info().generation;
        std::unique_ptr<ALMetalCommandBuffer> cut_producer;
        if (camera_cut)
        {
            cut_producer = f.device->makeCommandBuffer("Hard camera-cut producer", &f.error);
            REQUIRE(cut_producer); f.writeUI(*cut_producer, 4);
            const auto cut = worlds.packet(4, 3, 2, 1.08, true);
            REQUIRE(bridge.encode(*f.surface, *cut_producer, *f.ui, &cut, &f.error));
            CHECK(bridge.generated() == nullptr);
            REQUIRE(cut_producer->commit(&f.error)); bridge.settle(true);
            CHECK(f.surface->info().generation == generation);
        }
        else
        {
            REQUIRE(f.surface->resize(Fixture::width + 8, Fixture::height, &f.error));
            REQUIRE(f.surface->info().generation != generation);
        }
        CHECK_FALSE(retired.expired()); CHECK_FALSE(completion->isComplete());
        gate.release();
        REQUIRE(eventually([&] { return completion->isComplete(); }));
        REQUIRE(completion->status() == ALMetalCommandStatus::completed);
        if (cut_producer) REQUIRE(cut_producer->waitUntilCompleted(&f.error));
        REQUIRE(eventually([&] { return retired.expired(); }));
        f.pump();
        CHECK(f.surface->deferredPresentationStats().copy_submitted == 0);
        CHECK(journal->snapshot().empty());
        CHECK(bridge.status().real_presented == 0);
        f.surface->stopDeferredPresentation();
    }
}

TEST_CASE("Spatial generation history recovery preserves compatible real GPU copies",
          "[surface-resource-platform][interpolation-history-recovery]")
{
    @autoreleasepool
    {
        using namespace interpolation_pressure;
        enum class Boundary { compatible, camera_cut, output_context, surface_generation };
        const auto boundary = GENERATE(Boundary::compatible, Boundary::camera_cut,
            Boundary::output_context, Boundary::surface_generation);
        CAPTURE(static_cast<unsigned>(boundary));
        // This component control tests real Metal copy/history ownership.
        // It never requests the reference presentation or asserts scanout.
        // Existing pressure cases retain their required positive reference.
        Fixture f(false);
        Worlds worlds(f, 8);
        ALMetalFrameInterpolationBridge bridge(*f.device);
        worlds.seed(bridge, ALMetalFrameInterpolationDisposition::spatial_real_packet);
        const auto schedule_for = [&](std::uint64_t current, std::uint64_t previous, bool retained_ui = false) {
            const auto schedule = bridge.presentationSchedule();
            const auto visibility = f.surface->presentationVisibility();
            CHECK(std::isfinite(schedule.ready_host_time));
            CHECK(schedule.ready_host_time > 0.);
            CHECK(schedule.ready_host_time <= visibility.sampled_host_time);
            CHECK(schedule.content_epoch > 0);
            CHECK(schedule.current_source_frame == current);
            CHECK(schedule.previous_encoded_source_frame == previous);
            CHECK(schedule.retained_ui_redraw == retained_ui);
            return schedule;
        };
        const auto seeded_schedule = schedule_for(2, 1);
        auto changed_context = worlds.context;
        ++changed_context.output_epoch;
        const auto changed_color = worlds.colorWithContext(8, changed_context);

        ProducerGate gate(*f.device);
        std::vector<std::shared_ptr<const ALMetalCommandCompletion>> completions;
        const auto commit = [&](ALMetalCommandBuffer& command, bool display_admitted) {
            auto completion = command.completionToken(); REQUIRE(completion);
            REQUIRE(command.commit(&f.error));
            bridge.settle(true, nullptr, display_admitted);
            completions.push_back(std::move(completion));
        };
        // A retained world can receive a new outer UI frame ID without
        // becoming new content or a newly encoded generation predecessor.
        auto redraw = f.device->makeCommandBuffer("Retained UI schedule metadata", &f.error);
        REQUIRE(redraw); f.writeUI(*redraw, 2);
        auto redraw_packet = worlds.packet(2, 2, 1, 1.04);
        redraw_packet.source_frame = 1000;
        redraw_packet.retained_ui_redraw = true;
        redraw_packet.motion_owner.reset(); redraw_packet.generation_credit.reset();
        REQUIRE(bridge.encode(*f.surface, *redraw, *f.ui, &redraw_packet, &f.error));
        const auto redraw_schedule = schedule_for(2, 2, true);
        CHECK(redraw_schedule.content_epoch == seeded_schedule.content_epoch);
        CHECK(bridge.generated() == nullptr); CHECK_FALSE(bridge.presentationOwner());
        commit(*redraw, false);

        auto marker = std::make_shared<unsigned>(1);
        std::weak_ptr<unsigned> retired = marker;
        auto producer = f.device->makeCommandBuffer("Compatible real snapshot before generation expiry", &f.error);
        auto presentation_events = std::make_shared<std::atomic<unsigned>>(0);
        REQUIRE(producer); gate.wait(*producer); f.writeUI(*producer, 3);
        auto snapshot = worlds.pressure(3, 2, 1.06);
        snapshot.camera.delta_seconds = .02f; // 1.06 - last admitted pose time 1.04.
        REQUIRE(bridge.encode(*f.surface, *producer, *f.ui, &snapshot, &f.error));
        const auto snapshot_schedule = schedule_for(3, 2);
        CHECK(snapshot_schedule.content_epoch == seeded_schedule.content_epoch);
        ALMetalDeferredPresenter::Ticket ticket;
        REQUIRE(f.surface->deferPresentation(*f.device, *producer, *f.ui, {}, 0.,
            [marker, presentation_events](const ALMetalSurfacePairEvent& event) {
                (void)marker;
                if (event.kind == ALMetalSurfacePairEventKind::scheduled ||
                    event.kind == ALMetalSurfacePairEventKind::realPresented ||
                    event.kind == ALMetalSurfacePairEventKind::generatedPresented)
                    presentation_events->fetch_add(1);
            }, {}, ticket, &f.error,
            snapshot_schedule)
            == ALMetalDeferredPresenter::Result::queued);
        marker.reset();
        auto snapshot_completion = producer->completionToken(); REQUIRE(snapshot_completion);
        REQUIRE(producer->commit(&f.error)); ticket.submitted(); bridge.settle(true, nullptr, true);
        completions.push_back(snapshot_completion);
        CHECK_FALSE(snapshot_completion->isComplete()); CHECK_FALSE(retired.expired());

        for (unsigned source : {4u, 5u})
        {
            CAPTURE(source);
            auto omitted = f.device->makeCommandBuffer("Expired Spatial display omission", &f.error);
            REQUIRE(omitted); f.writeUI(*omitted, source);
            // These are actual elapsed times from the SAME admitted pose.
            // Neither age is clamped, and the second packet has no Bridge
            // generation predecessor after the first expires that history.
            const double time = source == 4 ? 1.30 : 1.32;
            auto pressure = worlds.pressure(source, 2, time);
            pressure.disposition = ALMetalFrameInterpolationDisposition::spatial_display_skip;
            pressure.camera.delta_seconds = static_cast<float>(time - 1.04);
            REQUIRE(pressure.camera.delta_seconds > .2f);
            REQUIRE(bridge.encode(*f.surface, *omitted, *f.ui, &pressure, &f.error));
            const auto omitted_schedule = schedule_for(source, source == 4 ? 2 : 0);
            CHECK(omitted_schedule.content_epoch > snapshot_schedule.content_epoch);
            CHECK(std::isfinite(bridge.status().last_actual_delta_seconds));
            CHECK(bridge.status().last_actual_delta_seconds > .2);
            CHECK(bridge.generated() == nullptr);
            CHECK_FALSE(bridge.presentationOwner());
            commit(*omitted, false); // Display admission was denied for these worlds.
        }

        // The first newly admitted pose is itself old relative to the prior
        // admitted pose. It must not be encoded by inventing a shorter delta.
        auto aged = f.device->makeCommandBuffer("Aged admitted Spatial pose", &f.error);
        REQUIRE(aged); f.writeUI(*aged, 6);
        auto aged_packet = worlds.packet(6, 3, 2, 1.34);
        aged_packet.disposition = ALMetalFrameInterpolationDisposition::spatial_real_packet;
        aged_packet.camera.delta_seconds = static_cast<float>(1.34 - 1.04);
        REQUIRE(aged_packet.camera.delta_seconds > .2f);
        REQUIRE(bridge.encode(*f.surface, *aged, *f.ui, &aged_packet, &f.error));
        CHECK(bridge.status().last_actual_delta_seconds == double(aged_packet.camera.delta_seconds));
        CHECK(bridge.generated() == nullptr); CHECK_FALSE(bridge.presentationOwner());
        commit(*aged, false);

        // Pose3 really committed at 1.34. This finite, genuinely fresh .02s
        // interval permits an internal generation seed; it is not a camera
        // cut and must not cancel the compatible real snapshot above.
        auto fresh = f.device->makeCommandBuffer("Fresh Spatial generation seed after expiry", &f.error);
        REQUIRE(fresh); f.writeUI(*fresh, 7);
        auto fresh_packet = worlds.packet(7, 4, 3, 1.36);
        fresh_packet.disposition = ALMetalFrameInterpolationDisposition::spatial_real_packet;
        fresh_packet.camera.delta_seconds = static_cast<float>(1.36 - 1.34);
        REQUIRE(fresh_packet.camera.delta_seconds > 0.f);
        REQUIRE(fresh_packet.camera.delta_seconds <= .2f);
        REQUIRE_FALSE(fresh_packet.camera.reset);
        const auto before_fx = f.surface->presentationVisibility().sampled_host_time;
        REQUIRE(bridge.encode(*f.surface, *fresh, *f.ui, &fresh_packet, &f.error));
        const auto fresh_schedule = schedule_for(7, 0);
        CHECK(fresh_schedule.ready_host_time >= before_fx);
        CHECK(bridge.status().last_actual_delta_seconds == double(fresh_packet.camera.delta_seconds));
        CHECK(bridge.generated() == nullptr);
        REQUIRE(bridge.presentationOwner()); // Actual native seed transaction, not a skipped packet.
        commit(*fresh, false);

        const auto generation = f.surface->info().generation;
        if (boundary == Boundary::surface_generation)
        {
            REQUIRE(f.surface->resize(Fixture::width + 8, Fixture::height, &f.error));
            REQUIRE(f.surface->info().generation != generation);
        }
        else if (boundary != Boundary::compatible)
        {
            auto unsafe = f.device->makeCommandBuffer("Hard Spatial cut/context control", &f.error);
            REQUIRE(unsafe); f.writeUI(*unsafe, 8);
            auto unsafe_packet = worlds.packet(8, 5, 4, 1.38, boundary == Boundary::camera_cut);
            unsafe_packet.disposition = ALMetalFrameInterpolationDisposition::spatial_real_packet;
            unsafe_packet.camera.delta_seconds = static_cast<float>(1.38 - 1.36);
            if (boundary == Boundary::output_context)
            {
                unsafe_packet.color_owner = changed_color;
                unsafe_packet.camera.context = {changed_context.surface_identity,
                    changed_context.surface_generation, changed_context.output_epoch, changed_context.linear_display};
            }
            REQUIRE(bridge.encode(*f.surface, *unsafe, *f.ui, &unsafe_packet, &f.error));
            CHECK(bridge.generated() == nullptr);
            commit(*unsafe, false);
            CHECK(f.surface->info().generation == generation);
        }
        CHECK_FALSE(snapshot_completion->isComplete());
        // Producer-order R may already be committed before a hard boundary.
        // The gated producer cannot have completed its R image or presented it.
        CHECK(f.surface->deferredPresentationStats().copy_submitted <= 1);
        CHECK(f.surface->deferredPresentationStats().real_copy_completed == 0);
        CHECK(presentation_events->load() == 0);
        gate.release();
        for (const auto& completion : completions)
        {
            REQUIRE(eventually([&] { return completion->isComplete(); }));
            REQUIRE(completion->status() == ALMetalCommandStatus::completed);
        }
        if (boundary == Boundary::compatible)
        {
            REQUIRE(eventually([&] { return f.surface->deferredPresentationStats().copy_completed == 1; }));
            CHECK(f.surface->deferredPresentationStats().copy_submitted == 1);
            CHECK(f.surface->info().generation == generation);
        }
        else
        {
            REQUIRE(eventually([&] { return retired.expired(); }));
            CHECK(f.surface->deferredPresentationStats().copy_submitted <= 1);
            CHECK(presentation_events->load() == 0);
        }
        CHECK(bridge.status().generated_encoded == 0);
        CHECK(bridge.status().generated_submitted == 0);
        CHECK(bridge.status().generated_presented == 0);
        // Do not pump or present the completed native drawables. These are
        // copy/cancellation assertions, not a substitute for the failed
        // standalone pressure suite's positive presentation gate.
        f.surface->cancelPendingPairs("History-recovery component completed without scanout");
        f.surface->stopDeferredPresentation();
        REQUIRE(eventually([&] { return retired.expired(); }));
        CHECK(presentation_events->load() == 0);
    }
}

TEST_CASE("Interpolation observer retires the frozen real-first callback population",
          "[surface-resource-platform][interpolation-history-recovery]")
{
    @autoreleasepool
    {
        using namespace interpolation_pressure;
        enum class Callbacks { real_before_schedule, real_after_schedule, generated_drop_first,
            generated_drop_last, paired, real_drop, gpu_failure, wrong_order,
            missing_generated, late_generated, superseded, superseded_before_schedule, deadline_not_due, missing_real,
            older_real_missing, real_only_drop, real_only_gpu, generation_gap_positive,
            generation_gap_gpu, generation_hard_old_gpu };
        const auto callbacks = GENERATE(Callbacks::real_before_schedule, Callbacks::real_after_schedule,
            Callbacks::generated_drop_first, Callbacks::generated_drop_last, Callbacks::paired,
            Callbacks::real_drop, Callbacks::gpu_failure, Callbacks::wrong_order,
            Callbacks::missing_generated, Callbacks::late_generated, Callbacks::superseded,
            Callbacks::superseded_before_schedule,
            Callbacks::deadline_not_due, Callbacks::missing_real, Callbacks::older_real_missing,
            Callbacks::real_only_drop, Callbacks::real_only_gpu, Callbacks::generation_gap_positive,
            Callbacks::generation_gap_gpu, Callbacks::generation_hard_old_gpu);
        CAPTURE(static_cast<unsigned>(callbacks));
        // Actual native seeds/ready encoding supply the Bridge observation.
        // Synthetic events test only callback retirement/recovery semantics;
        // they do not establish native scanout or weaken the host oracles.
        Fixture f(false);
        Worlds worlds(f, 6);
        ALMetalFrameInterpolationBridge bridge(*f.device);
        worlds.seed(bridge);
        auto producer = f.device->makeCommandBuffer("Ready Bridge callback component", &f.error);
        REQUIRE(producer); f.writeUI(*producer, 3);
        auto packet = worlds.packet(3, 3, 2, 1.06);
        REQUIRE(bridge.encode(*f.surface, *producer, *f.ui, &packet, &f.error));
        REQUIRE(bridge.generated());
        auto observer = bridge.pairObserver(); REQUIRE(observer);
        REQUIRE(producer->commit(&f.error)); bridge.settle(true);
        REQUIRE(producer->waitUntilCompleted(&f.error));

        ALMetalSurfacePairEvent event;
        event.pair_id = 1; event.surface_generation = f.surface->info().generation;
        const bool real_only = callbacks == Callbacks::real_before_schedule ||
            callbacks == Callbacks::real_after_schedule || callbacks == Callbacks::real_only_drop ||
            callbacks == Callbacks::real_only_gpu || callbacks == Callbacks::generation_gap_positive ||
            callbacks == Callbacks::generation_gap_gpu || callbacks == Callbacks::generation_hard_old_gpu;
        if (real_only) { observer = bridge.pairObserver(); REQUIRE(observer); } // No FX Consumers remain.
        event.expected_mask = real_only ? 2u : 3u;
        event.request_time = f.surface->presentationVisibility().sampled_host_time;
        REQUIRE(std::isfinite(event.request_time)); REQUIRE(event.request_time > 0.);
        event.generated_deadline = event.request_time + .03;
        event.real_deadline = event.request_time + .05;
        if (callbacks == Callbacks::missing_generated || callbacks == Callbacks::late_generated ||
            callbacks == Callbacks::missing_real || callbacks == Callbacks::older_real_missing ||
            callbacks == Callbacks::superseded || callbacks == Callbacks::superseded_before_schedule)
        {
            event.real_deadline = event.request_time - 1.;
            event.generated_deadline = event.real_deadline - .02;
        }
        if (callbacks == Callbacks::deadline_not_due)
        { event.request_time -= 2.; event.real_deadline += .25; }
        event.requested_real_deadline = event.real_deadline - .01;
        event.real_lateness = .01;
        event.reason = "Component callback observation; no native presentation claim";
        unsigned next_source = 4;
        const auto emit = [&](ALMetalSurfacePairEventKind kind, double presented = 0.) {
            event.kind = kind; event.presented_time = presented; observer(event);
        };
        using Kind = ALMetalSurfacePairEventKind;
        switch (callbacks)
        {
        case Callbacks::real_before_schedule:
            emit(Kind::realPresented, event.real_deadline); emit(Kind::scheduled); break;
        case Callbacks::real_after_schedule:
            emit(Kind::scheduled); emit(Kind::realPresented, event.real_deadline); break;
        case Callbacks::generated_drop_first:
            emit(Kind::generatedPresented); emit(Kind::realPresented, event.real_deadline);
            emit(Kind::scheduled); break;
        case Callbacks::generated_drop_last:
            emit(Kind::scheduled); emit(Kind::realPresented, event.real_deadline);
            emit(Kind::generatedPresented); break;
        case Callbacks::paired:
            emit(Kind::generatedPresented, event.generated_deadline);
            emit(Kind::realPresented, event.real_deadline); emit(Kind::scheduled); break;
        case Callbacks::real_drop:
            emit(Kind::scheduled); emit(Kind::generatedPresented, event.generated_deadline);
            emit(Kind::realPresented); break;
        case Callbacks::gpu_failure:
            emit(Kind::scheduled); emit(Kind::gpuFailed); break;
        case Callbacks::wrong_order:
            emit(Kind::scheduled); emit(Kind::realPresented, event.real_deadline);
            emit(Kind::generatedPresented, event.real_deadline + .01); break;
        case Callbacks::missing_generated:
        case Callbacks::late_generated:
            emit(Kind::scheduled); emit(Kind::realPresented, event.real_deadline);
            if (callbacks == Callbacks::late_generated)
            {
                event.observed_mask = 2u;
                emit(Kind::optionalExpired);
                emit(Kind::generatedPresented, event.generated_deadline);
            }
            break;
        case Callbacks::superseded:
            emit(Kind::scheduled); emit(Kind::skipped); break;
        case Callbacks::superseded_before_schedule:
            emit(Kind::skipped); emit(Kind::scheduled); break;
        case Callbacks::deadline_not_due:
        case Callbacks::missing_real:
            emit(Kind::scheduled); break;
        case Callbacks::older_real_missing:
        {
            emit(Kind::scheduled);
            auto newer_observer = bridge.pairObserver(); REQUIRE(newer_observer);
            auto newer = event; newer.pair_id = 2; newer.expected_mask = 2;
            newer.real_deadline = f.surface->presentationVisibility().sampled_host_time + .05;
            newer.kind = Kind::scheduled; newer_observer(newer);
            newer.kind = Kind::realPresented; newer.presented_time = newer.real_deadline;
            newer_observer(newer);
            break;
        }
        case Callbacks::real_only_drop:
            emit(Kind::realPresented); break; // Failure can precede scheduled.
        case Callbacks::real_only_gpu:
            emit(Kind::gpuFailed); break; // R-only copy failed before scheduling.
        case Callbacks::generation_gap_positive:
        case Callbacks::generation_gap_gpu:
        case Callbacks::generation_hard_old_gpu:
        {
            // Logical pending R is observed independently of FX Consumers.
            // Actual native history commits, but callbacks remain component
            // inputs; existing fenced-copy tests retain ownership coverage.
            event.real_deadline += .25;
            emit(Kind::scheduled);
            const auto prior = bridge.presentationSchedule();
            auto skipped = f.device->makeCommandBuffer("Display-denied generic B", &f.error);
            REQUIRE(skipped); f.writeUI(*skipped, 4);
            auto b_packet = worlds.packet(4, 4, 3, 1.08);
            REQUIRE(bridge.encode(*f.surface, *skipped, *f.ui, &b_packet, &f.error, false));
            CHECK_FALSE(bridge.presentationOwner()); CHECK(bridge.generated() == nullptr);
            CHECK(bridge.presentationSchedule().content_epoch == prior.content_epoch);
            REQUIRE(skipped->commit(&f.error)); bridge.settle(true, nullptr, false);
            REQUIRE(skipped->waitUntilCompleted(&f.error));
            auto reseed = f.device->makeCommandBuffer("Actual C motion after denied B", &f.error);
            REQUIRE(reseed); f.writeUI(*reseed, 5);
            auto c_packet = worlds.packet(5, 5, 4, 1.10,
                callbacks == Callbacks::generation_hard_old_gpu);
            REQUIRE(bridge.encode(*f.surface, *reseed, *f.ui, &c_packet, &f.error));
            REQUIRE(bridge.presentationOwner()); CHECK(bridge.generated() == nullptr);
            CHECK(bridge.presentationSchedule().previous_encoded_source_frame == 3);
            CHECK(bridge.presentationSchedule().content_epoch > prior.content_epoch);
            REQUIRE(reseed->commit(&f.error)); bridge.settle(true, nullptr, false);
            REQUIRE(reseed->waitUntilCompleted(&f.error));
            if (callbacks == Callbacks::generation_gap_positive)
                emit(Kind::realPresented, event.real_deadline);
            else emit(Kind::gpuFailed);
            CHECK(bridge.status().old_epoch_callbacks ==
                (callbacks == Callbacks::generation_hard_old_gpu ? 1u : 0u));
            next_source = 6;
            break;
        }
        }
        const bool hard_recovery = callbacks == Callbacks::real_drop ||
            callbacks == Callbacks::gpu_failure || callbacks == Callbacks::wrong_order ||
            callbacks == Callbacks::missing_real || callbacks == Callbacks::older_real_missing ||
            callbacks == Callbacks::real_only_drop || callbacks == Callbacks::real_only_gpu ||
            callbacks == Callbacks::generation_gap_gpu;
        const auto status = bridge.status();
        if (callbacks == Callbacks::real_only_drop || callbacks == Callbacks::real_only_gpu)
            CHECK(status.requested_real_deadline == 0.); // No scheduled event occurred.
        else
        {
            CHECK(status.requested_real_deadline == event.requested_real_deadline);
            CHECK(status.scheduled_real_lateness == event.real_lateness);
        }
        if (callbacks == Callbacks::generated_drop_first || callbacks == Callbacks::generated_drop_last)
        {
            CHECK(status.dropped == 1); CHECK(status.cancelled == 0);
            CHECK(status.last_failure.find("cause unknown") != std::string::npos);
            CHECK(status.real_presented == 1); CHECK(status.generated_presented == 0);
        }
        if (!hard_recovery && callbacks != Callbacks::deadline_not_due &&
            callbacks != Callbacks::superseded && callbacks != Callbacks::superseded_before_schedule &&
            callbacks != Callbacks::generation_hard_old_gpu)
        {
            CHECK(status.state != "awaiting presentation");
            CHECK(status.state != "suspended");
            CHECK(status.last_real_time == event.real_deadline);
            if (callbacks == Callbacks::paired || callbacks == Callbacks::late_generated)
            {
                CHECK(status.generated_presented == 1);
                CHECK(status.last_pair_interval > 0.);
            }
            else CHECK(status.last_pair_interval == 0.);
        }
        auto next = f.device->makeCommandBuffer("Observer recovery decision on next real packet", &f.error);
        REQUIRE(next); f.writeUI(*next, next_source);
        auto next_packet = worlds.packet(next_source, next_source, next_source - 1,
            1. + next_source * .02);
        REQUIRE(bridge.encode(*f.surface, *next, *f.ui, &next_packet, &f.error));
        CHECK(static_cast<bool>(bridge.presentationOwner()) == !hard_recovery);
        if (hard_recovery) CHECK(bridge.generated() == nullptr);
        REQUIRE(next->commit(&f.error)); bridge.settle(true);
        REQUIRE(next->waitUntilCompleted(&f.error));
    }
}

TEST_CASE("Pre-FX generated denial keeps the true predecessor and prepared real copy",
          "[surface-resource-platform][interpolation-history-recovery]")
{
    @autoreleasepool
    {
        using namespace interpolation_pressure;
        const bool motion_references_skipped = GENERATE(false, true);
        CAPTURE(motion_references_skipped);
        Fixture f(false);
        Worlds worlds(f, 4);
        ALMetalFrameInterpolationBridge bridge(*f.device);
        worlds.seed(bridge);
        const auto seeded = bridge.presentationSchedule();
        {
            ALMetalDeferredPresenter::Ticket warmup;
            REQUIRE(f.surface->reserveDeferredPresentation(*f.device, warmup, &f.error)
                == ALMetalDeferredPresenter::Result::queued);
        }
        REQUIRE(eventually([&] { return f.surface->deferredPresentationStats().prefetched_available >= 2; }));

        ProducerGate gate(*f.device);
        auto producer = f.device->makeCommandBuffer("Prepared R before known-ineligible FX", &f.error);
        REQUIRE(producer); gate.wait(*producer); f.writeUI(*producer, 3);
        ALMetalDeferredPresenter::Ticket ticket;
        REQUIRE(f.surface->prepareDeferredRealPresentation(*f.device, *producer, *f.ui, ticket, &f.error)
            == ALMetalDeferredPresenter::Result::queued);
        REQUIRE(ticket.producerRealCopyPrepared());
        const auto cancelled_before = f.surface->deferredPresentationStats().cancelled;
        const auto ready = ticket.readyHostTime();
        REQUIRE(std::isfinite(ready)); REQUIRE(ready > 0.);
        auto denied = worlds.packet(3, 3, 2, 1.20);
        denied.disposition = ALMetalFrameInterpolationDisposition::spatial_real_packet;
        denied.camera.delta_seconds = static_cast<float>(1.20 - 1.04);
        // Its true 160ms interval leaves no G lead in the fixed 50ms target.
        // No display-source certificate is fabricated for this component.
        REQUIRE(bridge.encode(*f.surface, *producer, *f.ui, &denied, &f.error, true, &ticket));
        CHECK(bridge.status().last_actual_delta_seconds > .098);
        CHECK(bridge.status().input_width == Fixture::width / 2);
        CHECK(bridge.status().input_height == Fixture::height / 2);
        CHECK(bridge.status().output_width == Fixture::width);
        CHECK(bridge.status().output_height == Fixture::height);
        CHECK_FALSE(bridge.presentationOwner()); CHECK(bridge.generated() == nullptr);
        const auto denied_schedule = bridge.presentationSchedule();
        CHECK(denied_schedule.ready_host_time == ready);
        CHECK(denied_schedule.content_epoch == seeded.content_epoch);
        CHECK(denied_schedule.current_source_frame == 3);
        CHECK(denied_schedule.previous_encoded_source_frame == 2);
        REQUIRE(f.surface->deferPresentation(*f.device, *producer, *f.ui, {}, 0., {}, {},
            ticket, &f.error, denied_schedule) == ALMetalDeferredPresenter::Result::queued);
        const auto real_completion = producer->completionToken(); REQUIRE(real_completion);
        REQUIRE(producer->commit(&f.error)); ticket.submitted(); bridge.settle(true, nullptr, true);

        auto next = f.device->makeCommandBuffer("Actual C motion after denied B generation", &f.error);
        REQUIRE(next); f.writeUI(*next, 4);
        ALMetalDeferredPresenter::Ticket next_ticket;
        REQUIRE(f.surface->prepareDeferredRealPresentation(*f.device, *next, *f.ui, next_ticket, &f.error)
            == ALMetalDeferredPresenter::Result::queued);
        REQUIRE(next_ticket.producerRealCopyPrepared());
        auto current = worlds.packet(4, 4, motion_references_skipped ? 3 : 2, 1.22);
        current.disposition = ALMetalFrameInterpolationDisposition::spatial_real_packet;
        current.camera.delta_seconds = static_cast<float>(1.22 - (motion_references_skipped ? 1.20 : 1.04));
        REQUIRE_FALSE(current.camera.reset);
        // C can retain actual A->C motion or reference skipped B. Neither
        // changes the last submitted FX color A. The admission gap seeds C
        // with that real interval; no older midpoint is ingested/displayed.
        REQUIRE(bridge.encode(*f.surface, *next, *f.ui, &current, &f.error, true, &next_ticket));
        REQUIRE(bridge.presentationOwner()); CHECK(bridge.generated() == nullptr);
        CHECK(bridge.status().last_actual_delta_seconds == double(current.camera.delta_seconds));
        CHECK(bridge.presentationSchedule().previous_encoded_source_frame == 2);
        CHECK(bridge.presentationSchedule().content_epoch > denied_schedule.content_epoch);
        REQUIRE(f.surface->deferPresentation(*f.device, *next, *f.ui, {}, 0., {}, {},
            next_ticket, &f.error, bridge.presentationSchedule()) == ALMetalDeferredPresenter::Result::queued);
        const auto next_completion = next->completionToken(); REQUIRE(next_completion);
        REQUIRE(next->commit(&f.error)); next_ticket.submitted(); bridge.settle(true, nullptr, true);
        CHECK_FALSE(real_completion->isComplete()); CHECK_FALSE(next_completion->isComplete());
        CHECK(f.surface->deferredPresentationStats().real_gpu_readiness == 0);
        CHECK(bridge.status().generated_encoded == 0);
        gate.release();
        REQUIRE(eventually([&] { return real_completion->isComplete() && next_completion->isComplete(); }));
        CHECK(real_completion->status() == ALMetalCommandStatus::completed);
        CHECK(next_completion->status() == ALMetalCommandStatus::completed);
        // Whole-command completion can retire these writes before the main
        // listener runs. Strict early event delivery is independently required
        // by the deferred A/B test with a gated post-R producer tail.
        REQUIRE(eventually([&] { return f.surface->deferredPresentationStats().real_copy_completed == 2; }));
        CHECK(f.surface->deferredPresentationStats().producer_real_copies == 2);
        CHECK(f.surface->deferredPresentationStats().generated_copy_submitted == 0);
        CHECK(f.surface->deferredPresentationStats().cancelled == cancelled_before);
        // Readiness and complete native commands are separate observations.
        // This component makes no presented-timestamp or visible-cadence claim.
        f.surface->cancelPendingPairs("Pre-FX admission component finished without scanout qualification");
        f.surface->stopDeferredPresentation();
    }
}
