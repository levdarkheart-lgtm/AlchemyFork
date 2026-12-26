/**
 * @file almetal_surface_resource_native_test.mm
 * @brief Actual CAMetalLayer and frame-scheduler typed backing ownership.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#include "../almetaldevice.h"
#include "../almetalframe.h"
#include "../almetalpipeline.h"
#include "../almetalresource.h"
#include "../almetalsurface.h"
#include "../almetalsurfacecallback.h"
#include "../almetaluirenderer.h"
#include "../almetalworld.h"
#include "../../llrender/llmetaluicaptureformat.h"

#import <AppKit/NSApplication.h>
#import <AppKit/NSWindow.h>
#import <AppKit/NSView.h>
#import <Foundation/Foundation.h>
#import <Metal/Metal.h>
#import <QuartzCore/CAMetalLayer.h>
#import <QuartzCore/CATransaction.h>
#include <SDL3/SDL.h>
#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <array>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <utility>
#include <vector>

// CPU-only timestamp object for the production callback factory. This does
// not create a Metal device, drawable allocation, Cocoa window or display.
@interface ALMetalSurfacePresentedTimestampStub : NSObject <MTLDrawable>
@property(nonatomic, readwrite) CFTimeInterval presentedTime;
@end

@implementation ALMetalSurfacePresentedTimestampStub
- (void)present {}
- (void)presentAtTime:(CFTimeInterval)time { (void)time; }
- (void)presentAfterMinimumDuration:(CFTimeInterval)duration { (void)duration; }
- (void)addPresentedHandler:(MTLDrawablePresentedHandler)handler { (void)handler; }
- (NSUInteger)drawableID { return 0; }
@end

namespace surface_resource
{
namespace RP = ALMetalResourcePlanning;

template<class Predicate> bool eventually(Predicate predicate)
{
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(2);
    while (!predicate())
    {
        if (std::chrono::steady_clock::now() >= deadline) return false;
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
    return true;
}

void requireValidation()
{
    const char* api = std::getenv("MTL_DEBUG_LAYER");
    const char* shader = std::getenv("MTL_SHADER_VALIDATION");
    REQUIRE(api);
    REQUIRE(shader);
    REQUIRE(std::string(api) == "1");
    REQUIRE(std::string(shader) == "1");
}

struct Fixture
{
    std::string error;
    std::unique_ptr<ALMetalDevice> device;
    std::unique_ptr<ALMetalFrameScheduler> scheduler;
    std::unique_ptr<ALMetalShaderLibrary> library;
    std::unique_ptr<ALMetalRenderPipeline> pipeline;

    Fixture()
    {
        requireValidation();
        device = ALMetalDevice::create(&error, ALMetalResourcePlanMode::enabled);
        INFO(error); REQUIRE(device);
        REQUIRE(device->resourcePlanningMode() == ALMetalResourcePlanMode::enabled);
        scheduler = ALMetalFrameScheduler::create(*device, 1, &error);
        INFO(error); REQUIRE(scheduler);
        library = ALMetalShaderLibrary::compileSource(*device, R"metal(
            #include <metal_stdlib>
            using namespace metal;
            struct Raster { float4 position [[position]]; };
            vertex Raster surface_resource_vertex(uint id [[vertex_id]])
            {
                const float2 p[3] = {float2(-1,-1), float2(3,-1), float2(-1,3)};
                return {float4(p[id], 0, 1)};
            }
            fragment float4 surface_resource_fragment(Raster input [[stage_in]])
            {
                return (uint(input.position.x) & 1u)
                    ? float4(0,1,1,1) : float4(1,0,1,1);
            }
        )metal", "Contained surface ownership test", &error);
        INFO(error); REQUIRE(library);
        ALMetalRenderPipelineDescriptor descriptor;
        descriptor.library = library.get();
        descriptor.vertex_function = "surface_resource_vertex";
        descriptor.fragment_function = "surface_resource_fragment";
        descriptor.colors[0].format = ALMetalPixelFormat::bgra8_unorm;
        descriptor.label = "Contained surface exact pattern";
        pipeline = ALMetalRenderPipeline::create(*device, descriptor, &error);
        INFO(error); REQUIRE(pipeline);
        std::cout << "surface_resource_shader_validation=" << pipeline->shaderValidationMode() << '\n';
        REQUIRE(pipeline->shaderValidationMode() == static_cast<int>(MTLShaderValidationEnabled));
    }

    void draw(ALMetalCommandBuffer& command, ALMetalRenderPass& pass,
              std::uint32_t width, std::uint32_t height)
    {
        auto encoder = ALMetalRenderEncoder::begin(command, pass, "Contained surface pattern", &error);
        INFO(error); REQUIRE(encoder);
        REQUIRE(encoder->setViewport({0, 0, static_cast<double>(width), static_cast<double>(height), 0, 1}, &error));
        REQUIRE(encoder->setPipeline(*pipeline, &error));
        REQUIRE(encoder->draw(ALMetalPrimitiveType::triangle, 0, 3, 1, &error));
        REQUIRE(encoder->end(&error));
    }

    void completed(ALMetalFrame& frame, const std::shared_ptr<RP::Command>& graph)
    {
        REQUIRE(graph);
        REQUIRE_FALSE(graph->stats().opaque);
        REQUIRE(scheduler->submit(frame, &error));
        INFO(error);
        // This catches the old FrameScheduler nativeHandle() observer: that
        // accessor made an otherwise completely typed command opaque.
        CHECK_FALSE(graph->stats().opaque);
        REQUIRE(scheduler->waitUntilIdle(2000, &error));
        INFO(error);
        REQUIRE(frame.commandBuffer().status() == ALMetalCommandStatus::completed);
        CHECK(eventually([&] { return graph->stats().retired; }));
        CHECK(device->uniqueResourceStats().uncommitted_uses == 0);
        CHECK(device->uniqueResourceStats().submitted_uses == 0);
        CHECK(scheduler->stats().failed == 0);
    }
};

void pattern(const std::uint8_t* data, std::size_t row_bytes,
             std::uint32_t width, std::uint32_t height)
{
    for (std::uint32_t y = 0; y < height; ++y)
        for (std::uint32_t x = 0; x < width; ++x)
        {
            const auto* pixel = data + y * row_bytes + x * 4;
            CHECK(pixel[0] == 255); // BGRA8: both authored colors contain blue.
            CHECK(pixel[1] == ((x & 1u) ? 255 : 0));
            CHECK(pixel[2] == ((x & 1u) ? 0 : 255));
            CHECK(pixel[3] == 255);
        }
}

struct WindowDeleter
{
    void operator()(SDL_Window* window) const { if (window) SDL_DestroyWindow(window); }
};

struct VideoScope
{
    bool owns_video = false;
    VideoScope()
    {
        REQUIRE([NSThread isMainThread]);
        if ((SDL_WasInit(SDL_INIT_VIDEO) & SDL_INIT_VIDEO) == 0)
        {
            if (!SDL_InitSubSystem(SDL_INIT_VIDEO))
                SKIP("Actual surface unavailable: SDL video initialization: " << SDL_GetError());
            owns_video = true;
        }
    }
    ~VideoScope() { if (owns_video) SDL_QuitSubSystem(SDL_INIT_VIDEO); }
};

struct Platform
{
    // Construct first/destruct last, including a constructor's skip/exception.
    VideoScope video;
    std::unique_ptr<SDL_Window, WindowDeleter> window;
    std::unique_ptr<ALMetalSurface> surface;

    explicit Platform(Fixture& f)
    {
        SDL_PropertiesID properties = SDL_CreateProperties();
        REQUIRE(properties != 0);
        SDL_SetStringProperty(properties, SDL_PROP_WINDOW_CREATE_TITLE_STRING, "Alchemy contained Metal ownership test");
        SDL_SetNumberProperty(properties, SDL_PROP_WINDOW_CREATE_WIDTH_NUMBER, 64);
        SDL_SetNumberProperty(properties, SDL_PROP_WINDOW_CREATE_HEIGHT_NUMBER, 48);
        SDL_SetBooleanProperty(properties, SDL_PROP_WINDOW_CREATE_HIGH_PIXEL_DENSITY_BOOLEAN, true);
        SDL_SetBooleanProperty(properties, SDL_PROP_WINDOW_CREATE_HIDDEN_BOOLEAN, true);
        window.reset(SDL_CreateWindowWithProperties(properties));
        SDL_DestroyProperties(properties);
        if (!window) SKIP("Actual surface unavailable: SDL window: " << SDL_GetError());
        ALMetalSurfaceConfig config;
        config.framebuffer_only = false; // Permit the independent GPU pixel readback below.
        surface = ALMetalSurface::create(window.get(), *f.device, config, &f.error);
        INFO(f.error); REQUIRE(surface);
        REQUIRE(surface->resize(64, 48, &f.error));
        CHECK((SDL_GetWindowFlags(window.get()) & SDL_WINDOW_OPENGL) == 0);
        CHECK_FALSE(surface->info().framebuffer_only);
    }
    ~Platform()
    {
        surface.reset(); // The Metal overlay must die before its SDL/Cocoa window.
        window.reset();
    }
    void pump()
    {
        SDL_PumpEvents();
        NSWindow* native = (__bridge NSWindow*)SDL_GetPointerProperty(
            SDL_GetWindowProperties(window.get()), SDL_PROP_WINDOW_COCOA_WINDOW_POINTER, nullptr);
        [native.contentView layoutSubtreeIfNeeded];
        [native displayIfNeeded];
        // Catch does not run NSApplication's event loop. Match the existing
        // interpolation-pressure fixture's bounded layout/transaction pump.
        [[NSRunLoop currentRunLoop] limitDateForMode:NSDefaultRunLoopMode];
        [CATransaction flush];
    }

    std::unique_ptr<ALMetalDrawable> acquire(Fixture& f)
    {
        auto drawable = surface->nextDrawable(&f.error);
        if (!drawable)
        {
            REQUIRE(SDL_ShowWindow(window.get()));
            REQUIRE(SDL_SyncWindow(window.get()));
            SDL_PumpEvents();
            drawable = surface->nextDrawable(&f.error);
        }
        if (!drawable) SKIP("Actual CAMetalLayer drawable unavailable after showing contained window: " << f.error);
        REQUIRE(drawable->width() == surface->info().width);
        REQUIRE(drawable->height() == surface->info().height);
        return drawable;
    }
};

std::unique_ptr<ALMetalBuffer> copyDrawable(
    Fixture& f, ALMetalCommandBuffer& command, ALMetalDrawable& drawable, std::size_t row_bytes)
{
    ALMetalBufferDescriptor descriptor;
    descriptor.length = row_bytes * drawable.height();
    descriptor.label = "Contained actual drawable readback";
    auto buffer = ALMetalBuffer::create(*f.device, descriptor, &f.error);
    INFO(f.error); REQUIRE(buffer);
    std::uint64_t pass = 0;
    REQUIRE(command.beginResourcePass(RP::Pass::blit, pass, &f.error));
    REQUIRE(command.useResource(drawable.resourceView(), RP::Access::read, &f.error));
    REQUIRE(command.useResource(buffer->resourceView(), RP::Access::write, &f.error));
    id<MTLCommandBuffer> native = (__bridge id<MTLCommandBuffer>)command.nativeHandleForDeclaredResources();
    REQUIRE(native);
    id<MTLBlitCommandEncoder> blit = [native blitCommandEncoder];
    REQUIRE(blit);
    [blit copyFromTexture:(__bridge id<MTLTexture>)drawable.nativeTexture()
             sourceSlice:0 sourceLevel:0 sourceOrigin:MTLOriginMake(0, 0, 0)
              sourceSize:MTLSizeMake(drawable.width(), drawable.height(), 1)
                toBuffer:(__bridge id<MTLBuffer>)buffer->nativeHandle()
       destinationOffset:0 destinationBytesPerRow:row_bytes
     destinationBytesPerImage:descriptor.length];
    [blit endEncoding];
    REQUIRE(command.endResourcePass(pass, &f.error));
    return buffer;
}

ALMetalUIBatch vertexColorBatch(ALMetalBuffer& vertices, std::uint32_t width, std::uint32_t height)
{
    ALMetalUIBatch batch;
    batch.vertices = &vertices;
    batch.vertex_count = 3;
    batch.texcoord_offset = 3 * 4 * sizeof(float);
    batch.color_offset = batch.texcoord_offset + 3 * 2 * sizeof(float);
    batch.shader = ALMetalUIShader::vertex_color;
    batch.blend.enabled = false;
    batch.target_width = width;
    batch.target_height = height;
    batch.viewport = {0, 0, static_cast<double>(width), static_cast<double>(height), 0, 1};
    batch.scissor = {0, 0, width, height};
    for (unsigned i : {0u, 5u, 10u, 15u})
        batch.matrices.modelview[i] = batch.matrices.projection[i] =
            batch.matrices.modelview_projection[i] = batch.matrices.inverse_projection[i] =
            batch.matrices.texture0[i] = 1.f;
    return batch;
}
}

TEST_CASE("Native frame scheduler preserves typed scope and retires real offscreen work",
          "[surface-resource][surface-resource-offscreen]")
{
    @autoreleasepool
    {
        using namespace surface_resource;
        Fixture f;
        ALMetalRenderTargetDescriptor descriptor;
        descriptor.width = descriptor.height = 8;
        descriptor.colors[0].format = ALMetalPixelFormat::bgra8_unorm;
        auto target = ALMetalRenderTarget::create(*f.device, descriptor, &f.error);
        INFO(f.error); REQUIRE(target);
        auto frame = f.scheduler->beginFrame("Contained typed frame", 1000, &f.error);
        INFO(f.error); REQUIRE(frame);
        auto graph = frame->commandBuffer().resourceUsePlan(); REQUIRE(graph);
        auto pass = target->makeRenderPass({}, &f.error); REQUIRE(pass);
        f.draw(frame->commandBuffer(), *pass, 8, 8);
        CHECK(graph->stats().resources == 1);
        CHECK(graph->stats().passes == 1);
        CHECK(f.device->uniqueResourceStats().uncommitted_uses == 1);
        f.completed(*frame, graph);
        std::array<std::uint8_t, 8 * 8 * 4> pixels{};
        REQUIRE(target->colorTexture(0)->readback(*f.device, 0, 0, {}, pixels.data(), 8 * 4, &f.error));
        pattern(pixels.data(), 8 * 4, 8, 8);

        frame.reset();
        auto abandoned = f.scheduler->beginFrame("Contained abandoned typed frame", 1000, &f.error);
        REQUIRE(abandoned);
        auto abandoned_graph = abandoned->commandBuffer().resourceUsePlan();
        f.draw(abandoned->commandBuffer(), *pass, 8, 8);
        CHECK_FALSE(abandoned_graph->stats().opaque);
        const auto before = f.device->uniqueResourceStats().abandoned_commands;
        abandoned.reset();
        CHECK(abandoned_graph->stats().retired);
        CHECK(f.device->uniqueResourceStats().abandoned_commands == before + 1);
        CHECK(f.device->uniqueResourceStats().uncommitted_uses == 0);
        auto next = f.scheduler->beginFrame("Contained slot after abandonment", 1000, &f.error);
        REQUIRE(next);
        auto next_graph = next->commandBuffer().resourceUsePlan();
        f.draw(next->commandBuffer(), *pass, 8, 8);
        f.completed(*next, next_graph);
        CHECK(f.scheduler->stats().submitted == 2);
        CHECK(f.scheduler->stats().completed == 2);
    }
}

TEST_CASE("Actual drawable rendering readback and presentation share one imported backing",
          "[surface-resource][surface-resource-platform]")
{
    @autoreleasepool
    {
        using namespace surface_resource;
        Fixture f;
        Platform platform(f);
        auto drawable = platform.acquire(f);
        REQUIRE(drawable->prepareResourceUse(*f.device, &f.error));
        const auto identity = drawable->resourceView().identity();
        REQUIRE(identity != 0);
        CHECK(drawable->resourceView().nativeIdentity() == drawable->nativeTexture());
        CHECK(f.device->uniqueResourceStats().external_unknown_records == 1);
        CHECK(f.device->uniqueResourceStats().owned_backings == 0);
        REQUIRE(drawable->prepareResourceUse(*f.device, &f.error));
        CHECK(drawable->resourceView().identity() == identity);
        CHECK(f.device->uniqueResourceStats().external_unknown_records == 1);
        // Wrappers of one native GPU and planning mode deliberately share the
        // canonical execution owner and registry. They are valid consumers.
        auto same_owner = ALMetalDevice::create(&f.error, ALMetalResourcePlanMode::enabled);
        REQUIRE(same_owner);
        REQUIRE(same_owner->resourcePlan() == f.device->resourcePlan());
        REQUIRE(drawable->prepareResourceUse(*same_owner, &f.error));
        // A different mode owns an independent registry. Keep the substantive
        // negative ownership check against that genuinely different plan.
        auto other_device = ALMetalDevice::create(&f.error, ALMetalResourcePlanMode::accounting_only);
        REQUIRE(other_device);
        REQUIRE(other_device->resourcePlan() != f.device->resourcePlan());
        CHECK_FALSE(drawable->prepareResourceUse(*other_device, &f.error));
        CHECK(drawable->resourceView().identity() == identity);
        f.error.clear();

        auto frame = f.scheduler->beginFrame("Contained actual drawable frame", 1000, &f.error);
        REQUIRE(frame);
        auto graph = frame->commandBuffer().resourceUsePlan(); REQUIRE(graph);
        auto pass = ALMetalRenderPass::createForColorAttachment(*f.device,
            drawable->nativeTexture(), ALMetalPixelFormat::bgra8_unorm,
            {}, drawable->resourceView(), &f.error);
        INFO(f.error); REQUIRE(pass);
        f.draw(frame->commandBuffer(), *pass, drawable->width(), drawable->height());
        const std::size_t row_bytes = (static_cast<std::size_t>(drawable->width()) * 4 + 255) & ~std::size_t(255);
        auto readback = copyDrawable(f, frame->commandBuffer(), *drawable, row_bytes);
        REQUIRE(platform.surface->present(frame->commandBuffer(), *drawable, &f.error));
        CHECK(drawable->wasPresented());
        CHECK_FALSE(platform.surface->present(frame->commandBuffer(), *drawable, &f.error));
        CHECK_FALSE(drawable->prepareResourceUse(*f.device, &f.error));
        CHECK(graph->stats().resources == 2); // One drawable identity plus readback buffer.
        CHECK(graph->stats().passes == 3); // Color, declared copy, present/read.
        CHECK(graph->stats().read_resources == 1);
        CHECK(graph->stats().write_resources == 2);
        CHECK(f.device->uniqueResourceStats().external_unknown_records == 1);
        f.completed(*frame, graph);
        std::vector<std::uint8_t> pixels(row_bytes * drawable->height());
        REQUIRE(readback->read(0, pixels.data(), pixels.size(), &f.error));
        pattern(pixels.data(), row_bytes, drawable->width(), drawable->height());
        pass.reset(); drawable.reset(); readback.reset(); frame.reset();
        CHECK(f.device->uniqueResourceStats().external_unknown_records == 0);
        CHECK(f.device->uniqueResourceStats().owned_backings == 0);
    }
}

TEST_CASE("Ordinary Surface FPS follows independently observed native presentations",
          "[surface-resource][surface-resource-platform][surface-resource-fps-native]")
{
    @autoreleasepool
    {
        using namespace surface_resource;
        Fixture f;
        Platform platform(f);
        REQUIRE(SDL_ShowWindow(platform.window.get()));
        REQUIRE(SDL_SyncWindow(platform.window.get()));
        const bool visible = eventually([&] {
            platform.pump();
            return platform.surface->presentationVisibility().visible;
        });
        if (!visible) SKIP("Ordinary presentation FPS is unproved: contained window is not visible: "
            << platform.surface->presentationVisibility().reason);
        // A newly mapped layer can return a zero presentedTime for its
        // first drawable. Check this warm-up against the independent witness,
        // then require three actual positive presentations in a fresh epoch.
        double enabled_before = CACurrentMediaTime();
        CHECK(platform.surface->presentationFPS(true) == 0.);
        auto times = std::make_shared<std::array<std::atomic<double>, 4>>();
        auto observed = std::make_shared<std::atomic<unsigned>>(0);
        for (unsigned index = 0; index != times->size(); ++index)
        {
            auto drawable = platform.acquire(f);
            REQUIRE(drawable->prepareResourceUse(*f.device, &f.error));
            CAPTURE(index);
            auto frame = f.scheduler->beginFrame("FPS native witness", 1000, &f.error);
            REQUIRE(frame);
            auto graph = frame->commandBuffer().resourceUsePlan();
            auto pass = ALMetalRenderPass::createForColorAttachment(*f.device,
                drawable->nativeTexture(), ALMetalPixelFormat::bgra8_unorm,
                {}, drawable->resourceView(), &f.error);
            REQUIRE(pass);
            f.draw(frame->commandBuffer(), *pass, drawable->width(), drawable->height());
            // Independent test-only witness. Shipping ordinary present() still
            // uses its precreated block and receives no functional observer.
            id<MTLDrawable> native = (__bridge id<MTLDrawable>)drawable->nativeHandle();
            [native addPresentedHandler:^(id<MTLDrawable> value) {
                (*times)[index].store(value.presentedTime);
                observed->fetch_add(1);
            }];
            REQUIRE(platform.surface->present(frame->commandBuffer(), *drawable, &f.error));
            f.completed(*frame, graph);
            REQUIRE(eventually([&] {
                platform.pump();
                return observed->load() == index + 1;
            }));
            if (index == 0)
            {
                const auto expected = (*times)[index].load() > 0. ? 1u : 0u;
                REQUIRE(eventually([&] {
                    const auto warm = platform.surface->presentationStats(true, true);
                    return warm.samples == expected && !warm.intervals_valid;
                }));
                platform.surface->presentationFPS(false);
                enabled_before = CACurrentMediaTime();
                REQUIRE(platform.surface->presentationFPS(true) == 0.);
            }
            else REQUIRE((*times)[index].load() > 0.);
        }
        REQUIRE(CACurrentMediaTime() - enabled_before < 1.);
        REQUIRE(eventually([&] {
            const double span = (*times)[3].load() - (*times)[1].load();
            const auto stats = platform.surface->presentationStats(true, true);
            return stats.samples == 3 && span > 0. && std::abs(stats.fps - 2. / span) < 1.e-6;
        }));
        CHECK(platform.surface->presentationFPS(false) == 0.);
        CHECK(platform.surface->presentationFPS(true) == 0.);
    }
}

TEST_CASE("Production presented blocks each own their shared owner beyond a reference caller",
          "[surface-resource-pair-owner]")
{
    struct Journal
    {
        std::vector<std::pair<bool, double>> observations;
        unsigned destructions = 0;
    };
    struct Owner
    {
        std::shared_ptr<Journal> journal;
        void presented(bool generated, double time)
        { journal->observations.emplace_back(generated, time); }
        ~Owner() { ++journal->destructions; }
    };
    for (bool generated_first : {false, true})
    {
        CAPTURE(generated_first);
        auto journal = std::make_shared<Journal>();
        std::weak_ptr<Owner> weak;
        MTLDrawablePresentedHandler generated = nil, real = nil;
        @autoreleasepool
        {
            auto owner = std::make_shared<Owner>(); owner->journal = journal;
            weak = owner;
            const std::shared_ptr<Owner>& reference_caller = owner;
            generated = ALMetalSurfaceCallbacks::makePresentedHandler(reference_caller, true);
            real = ALMetalSurfaceCallbacks::makePresentedHandler(reference_caller, false);
            REQUIRE(generated != nil); REQUIRE(real != nil);
            owner.reset();
            // If factory capture regresses to the reference, fail before any
            // callback invocation, avoiding a dangling-reference test crash.
            REQUIRE_FALSE(weak.expired());
        }
        // All caller shared_ptrs, their const-reference bindings and transient
        // returned-block autoreleases have ended. Only the two blocks remain.
        REQUIRE_FALSE(weak.expired()); CHECK(journal->destructions == 0);
        @autoreleasepool
        {
            auto drawable = [ALMetalSurfacePresentedTimestampStub new];
            drawable.presentedTime = generated_first ? 12.5 : 12.52;
            if (generated_first) { generated(drawable); generated = nil; }
            else { real(drawable); real = nil; }
            REQUIRE_FALSE(weak.expired()); CHECK(journal->destructions == 0);
            REQUIRE(journal->observations.size() == 1);
            CHECK(journal->observations[0].first == generated_first);
            CHECK(journal->observations[0].second == (generated_first ? 12.5 : 12.52));
            drawable.presentedTime = generated_first ? 12.52 : 12.5;
            if (generated_first) { real(drawable); real = nil; }
            else { generated(drawable); generated = nil; }
        }
        CHECK(weak.expired()); CHECK(journal->destructions == 1);
        REQUIRE(journal->observations.size() == 2);
        CHECK(journal->observations[1].first == !generated_first);
        CHECK(journal->observations[1].second == (generated_first ? 12.52 : 12.5));
    }
}

TEST_CASE("Ordinary presentation FPS reuses one owning heap block",
          "[surface-resource-fps-observer]")
{
    auto fps = std::make_shared<ALMetalPresentedFPS>();
    fps->setEnabled(true, 12.);
    std::weak_ptr<ALMetalPresentedFPS> weak = fps;
    auto observer = ALMetalSurfaceCallbacks::makeFPSPresentedHandler(fps);
    REQUIRE(observer != nil);
    // Copying an already heap-resident block retains that block. The Surface
    // does not construct an observer for each ordinary drawable registration.
    MTLDrawablePresentedHandler reused = [observer copy];
    CHECK(reused == observer);
    fps.reset();
    REQUIRE_FALSE(weak.expired());
    @autoreleasepool
    {
        auto first = [ALMetalSurfacePresentedTimestampStub new];
        first.presentedTime = 12.25;
        observer(first);
        auto second = [ALMetalSurfacePresentedTimestampStub new];
        second.presentedTime = 12.5;
        reused(second);
        second.presentedTime = 0.;
        reused(second); // A dropped/unpresented drawable adds nothing.
        auto sink = weak.lock();
        REQUIRE(sink);
        CHECK(sink->snapshot(13.).samples == 2);
        CHECK(sink->snapshot(13.).fps == 4.);
        CHECK(sink->snapshot(14.).fps == 0.); // A stalled display expires.
        sink->setEnabled(false, 14.);
        second.presentedTime = 14.25;
        reused(second);
        sink->setEnabled(true, 14.5);
        CHECK(sink->snapshot(15.).samples == 0);
    }
    observer = nil;
    REQUIRE_FALSE(weak.expired());
    reused = nil;
    CHECK(weak.expired());
}

TEST_CASE("Paired Surface registration preserves enabled resource scope before hidden cancellation",
          "[surface-resource][surface-resource-platform][surface-resource-pair]")
{
    @autoreleasepool
    {
        using namespace surface_resource;
        Fixture f;
        REQUIRE(f.device->resourcePlanningMode() == ALMetalResourcePlanMode::enabled);
        Platform platform(f);
        REQUIRE((SDL_GetWindowFlags(platform.window.get()) & SDL_WINDOW_HIDDEN) != 0);
        // Never use Platform::acquire(): its availability fallback may show a
        // window. This case must stay hidden, and absence is missing evidence.
        auto generated = platform.surface->nextDrawable(&f.error);
        if (!generated) SKIP("Hidden generated drawable unavailable; paired registration is unproved: " << f.error);
        auto real = platform.surface->nextDrawable(&f.error);
        if (!real) SKIP("Second hidden drawable unavailable; paired registration is unproved: " << f.error);
        REQUIRE(generated->nativeHandle() != real->nativeHandle());
        REQUIRE(generated->prepareResourceUse(*f.device, &f.error));
        REQUIRE(real->prepareResourceUse(*f.device, &f.error));
        const auto generated_id = (__bridge id<CAMetalDrawable>)generated->nativeHandle();
        const auto real_id = (__bridge id<CAMetalDrawable>)real->nativeHandle();
        const std::uint64_t expected_generated_id = generated_id.drawableID;
        const std::uint64_t expected_real_id = real_id.drawableID;
        const auto expected_generation = platform.surface->info().generation;
        auto frame = f.scheduler->beginFrame("Hidden paired resource-plan regression", 1000, &f.error);
        INFO(f.error); REQUIRE(frame);
        auto graph = frame->commandBuffer().resourceUsePlan(); REQUIRE(graph);
        std::array<std::unique_ptr<ALMetalRenderPass>, 2> passes;
        const std::array<ALMetalDrawable*, 2> drawables{generated.get(), real.get()};
        for (std::size_t index = 0; index != drawables.size(); ++index)
        {
            auto& drawable = *drawables[index];
            passes[index] = ALMetalRenderPass::createForColorAttachment(*f.device,
                drawable.nativeTexture(), ALMetalPixelFormat::bgra8_unorm,
                {}, drawable.resourceView(), &f.error);
            INFO(f.error); REQUIRE(passes[index]);
            f.draw(frame->commandBuffer(), *passes[index], drawable.width(), drawable.height());
        }
        struct Journal
        {
            std::mutex mutex;
            std::vector<ALMetalSurfacePairEvent> events;
        };
        auto journal = std::make_shared<Journal>();
        auto sentinel = std::make_shared<int>(42);
        std::weak_ptr<int> retired = sentinel;
        // The observer deliberately retains no sentinel/source owner, allowing
        // this check to catch hidden heavy observer captures at this boundary.
        const auto observer = [journal](const ALMetalSurfacePairEvent& event)
        {
            std::lock_guard lock(journal->mutex);
            journal->events.push_back(event);
        };
        // Original ordering closed the resource pass before asking for the
        // declared native handle, making this exact production call fail even
        // though compilation and the disabled-planner path succeeded.
        REQUIRE(platform.surface->presentPair(frame->commandBuffer(), *generated, *real,
            .02, sentinel, observer, &f.error));
        INFO(f.error);
        CHECK(graph->stats().valid); CHECK(graph->stats().active_pass == 0);
        CHECK_FALSE(graph->stats().opaque);
        CHECK(graph->stats().resources == 2);
        CHECK(graph->stats().passes == 3); // Two color passes and one present/read pass.
        CHECK(generated->wasPresented()); CHECK(real->wasPresented());
        CHECK_FALSE(frame->commandBuffer().isCommitted());
        {
            std::lock_guard lock(journal->mutex);
            CHECK(journal->events.empty());
        }
        sentinel.reset(); CHECK_FALSE(retired.expired());
        platform.surface->cancelPendingPairs("regression cancellation before submit");
        CHECK_FALSE(retired.expired()); // GPU-incomplete cancellation must retain the owner.
        f.completed(*frame, graph);
        REQUIRE(eventually([&] {
            std::lock_guard lock(journal->mutex);
            return !journal->events.empty();
        }));
        {
            std::lock_guard lock(journal->mutex);
            REQUIRE(journal->events.size() == 1);
            const auto& event = journal->events.front();
            CHECK(event.kind == ALMetalSurfacePairEventKind::cancelled);
            CHECK(event.old_epoch);
            CHECK(event.reason == "regression cancellation before submit");
            CHECK(event.native_command_status == static_cast<std::uint32_t>(MTLCommandBufferStatusCompleted));
            CHECK(event.native_error_code == 0);
            CHECK(event.pair_id != 0);
            CHECK(event.surface_generation == expected_generation);
            CHECK(event.generated_drawable_id == expected_generated_id);
            CHECK(event.real_drawable_id == expected_real_id);
            CHECK(event.gpu_completion_time > 0.);
            CHECK(event.request_time == 0.);
            CHECK(event.generated_deadline == 0.); CHECK(event.real_deadline == 0.);
        }
        CHECK(eventually([&] { return retired.expired(); }));
        CHECK(platform.surface->lastPairedPresentationDeadline() == 0.);
        CHECK(platform.surface->pairedPresentationTailSeconds() == 0.);
        CHECK((SDL_GetWindowFlags(platform.window.get()) & SDL_WINDOW_HIDDEN) != 0);
        // The successful GPU command and cancellation prove registration and
        // retirement only. Neither drawable is sent to native presentation.
    }
}

TEST_CASE("Actual drawable abandonment and resize do not retain a reader or exhaust frame slots",
          "[surface-resource][surface-resource-platform]")
{
    @autoreleasepool
    {
        using namespace surface_resource;
        Fixture f;
        Platform platform(f);
        auto drawable = platform.acquire(f);
        REQUIRE(drawable->prepareResourceUse(*f.device, &f.error));
        auto frame = f.scheduler->beginFrame("Contained unpresented abandonment", 1000, &f.error);
        REQUIRE(frame);
        auto graph = frame->commandBuffer().resourceUsePlan();
        auto pass = ALMetalRenderPass::createForColorAttachment(*f.device,
            drawable->nativeTexture(), ALMetalPixelFormat::bgra8_unorm,
            {}, drawable->resourceView(), &f.error);
        REQUIRE(pass);
        f.draw(frame->commandBuffer(), *pass, drawable->width(), drawable->height());
        CHECK_FALSE(drawable->wasPresented());
        CHECK(f.device->uniqueResourceStats().uncommitted_uses == 1);
        frame.reset();
        CHECK(graph->stats().retired);
        CHECK(f.device->uniqueResourceStats().uncommitted_uses == 0);
        pass.reset(); drawable.reset();
        CHECK(f.device->uniqueResourceStats().external_unknown_records == 0);

        auto old = platform.acquire(f);
        const auto old_generation = old->generation();
        REQUIRE(platform.surface->resize(80, 52, &f.error));
        CHECK(platform.surface->info().generation == old_generation + 1);
        auto next_frame = f.scheduler->beginFrame("Contained resized drawable frame", 1000, &f.error);
        REQUIRE(next_frame);
        auto next_graph = next_frame->commandBuffer().resourceUsePlan();
        CHECK_FALSE(platform.surface->present(next_frame->commandBuffer(), *old, &f.error));
        CHECK(next_graph->stats().resources == 0);
        CHECK(next_graph->stats().passes == 0);
        CHECK_FALSE(next_graph->stats().opaque);
        old.reset();
        auto next = platform.acquire(f);
        REQUIRE(next->generation() == platform.surface->info().generation);
        REQUIRE(next->prepareResourceUse(*f.device, &f.error));
        auto next_pass = ALMetalRenderPass::createForColorAttachment(*f.device,
            next->nativeTexture(), ALMetalPixelFormat::bgra8_unorm,
            {}, next->resourceView(), &f.error);
        REQUIRE(next_pass);
        f.draw(next_frame->commandBuffer(), *next_pass, next->width(), next->height());
        REQUIRE(platform.surface->present(next_frame->commandBuffer(), *next, &f.error));
        f.completed(*next_frame, next_graph);
        CHECK(next_graph->stats().resources == 1);
        CHECK(next_graph->stats().passes == 2);
        CHECK(f.scheduler->stats().submitted == 1);
        next_pass.reset(); next.reset(); next_frame.reset();
        CHECK(f.device->uniqueResourceStats().external_unknown_records == 0);
    }
}

TEST_CASE("Completed paired copies release source owners before main presentation drains",
          "[surface-resource][surface-resource-platform][surface-resource-pair-source]")
{
    @autoreleasepool
    {
        using namespace surface_resource;
        for (unsigned producer_case = 0; producer_case != 3; ++producer_case)
        {
            CAPTURE(producer_case); // Existing unsplit, successful split, abandoned producer.
            Fixture f;
            Platform platform(f);
            REQUIRE((SDL_GetWindowFlags(platform.window.get()) & SDL_WINDOW_HIDDEN) != 0);
            auto generated = platform.surface->nextDrawable(&f.error);
            if (!generated) SKIP("Hidden generated drawable unavailable: " << f.error);
            auto real = platform.surface->nextDrawable(&f.error);
            if (!real) SKIP("Second hidden drawable unavailable: " << f.error);
            auto frame = f.scheduler->beginFrame("Paired source retirement before main drain", 1000, &f.error);
            INFO(f.error); REQUIRE(frame);
            auto graph = frame->commandBuffer().resourceUsePlan(); REQUIRE(graph);
            std::array<std::unique_ptr<ALMetalRenderPass>, 2> passes;
            const std::array<ALMetalDrawable*, 2> drawables{generated.get(), real.get()};
            for (std::size_t index = 0; index != drawables.size(); ++index)
            {
                auto& drawable = *drawables[index];
                REQUIRE(drawable.prepareResourceUse(*f.device, &f.error));
                passes[index] = ALMetalRenderPass::createForColorAttachment(*f.device,
                    drawable.nativeTexture(), ALMetalPixelFormat::bgra8_unorm,
                    {}, drawable.resourceView(), &f.error);
                INFO(f.error); REQUIRE(passes[index]);
                f.draw(frame->commandBuffer(), *passes[index], drawable.width(), drawable.height());
            }
            struct Journal { std::mutex mutex; std::vector<ALMetalSurfacePairEvent> events; };
            auto journal = std::make_shared<Journal>();
            auto destructions = std::make_shared<std::atomic<unsigned>>(0);
            auto consumers = std::shared_ptr<int>(new int(42), [destructions](int* value) {
                delete value; ++*destructions;
            });
            std::weak_ptr<int> source_owner = consumers;
            const auto observer = [journal](const ALMetalSurfacePairEvent& event) {
                std::lock_guard lock(journal->mutex); journal->events.push_back(event);
            };
            std::shared_ptr<const ALMetalCommandCompletion> producer_completion;
            auto producer = f.device->makeCommandBuffer("Surface producer completion control", &f.error);
            REQUIRE(producer);
            if (producer_case != 0)
            {
                producer_completion = producer->completionToken(); REQUIRE(producer_completion);
                if (producer_case == 1) REQUIRE(producer->commit(&f.error));
                else producer.reset(); // Unknown/abandoned output is never a successful producer.
            }
            REQUIRE(platform.surface->presentPair(frame->commandBuffer(), *generated, *real,
                .02, consumers, observer, &f.error, producer_completion));
            consumers.reset();
            CHECK_FALSE(source_owner.expired()); // Unsubmitted GPU reads still own the source.
            CHECK(destructions->load() == 0);
            f.completed(*frame, graph);
            // No main runloop/presentation pump and no cancellation has occurred.
            // Display dwell must not keep the source's admission credit alive.
            CHECK(eventually([&] { return source_owner.expired(); }));
            CHECK(destructions->load() == 1);
            {
                std::lock_guard lock(journal->mutex);
                if (producer_case != 2) CHECK(journal->events.empty());
                else
                {
                    REQUIRE(journal->events.size() == 1);
                    CHECK(journal->events.front().kind == ALMetalSurfacePairEventKind::gpuFailed);
                    CHECK(journal->events.front().request_time == 0.);
                    CHECK(journal->events.front().generated_deadline == 0.);
                    CHECK(journal->events.front().real_deadline == 0.);
                }
            }
            platform.surface->cancelPendingPairs("retire queued source-complete pair");
            platform.surface->cancelPendingPairs("duplicate cancellation must not retire twice");
            CHECK(destructions->load() == 1);
            {
                std::lock_guard lock(journal->mutex);
                REQUIRE(journal->events.size() == 1);
                CHECK(journal->events.front().kind == (producer_case == 2
                    ? ALMetalSurfacePairEventKind::gpuFailed : ALMetalSurfacePairEventKind::cancelled));
                if (producer_case != 2) CHECK(journal->events.front().old_epoch);
            }
            CHECK(platform.surface->lastPairedPresentationDeadline() == 0.);
        }
    }
}

TEST_CASE("Actual deferred Surface adapts real-only and generated copies to main presentation",
          "[surface-resource][surface-resource-platform][surface-resource-deferred]")
{
    const bool paired = GENERATE(false, true);
    CAPTURE(paired);
    @autoreleasepool
    {
        using namespace surface_resource;
        Fixture f;
        Platform platform(f);
        // This is the fixture's own contained window. Do not activate/focus a
        // user window or invent visibility merely because a drawable exists.
        REQUIRE(SDL_ShowWindow(platform.window.get()));
        REQUIRE(SDL_SyncWindow(platform.window.get()));
        if (!eventually([&] {
            platform.pump();
            return platform.surface->presentationVisibility().visible;
        })) SKIP("Contained deferred Surface is not actually visible; native issue is unproved");
        const auto generation = platform.surface->info().generation;
        const auto width = platform.surface->info().width;
        const auto height = platform.surface->info().height;
        struct Journal
        {
            std::mutex mutex;
            std::vector<ALMetalSurfacePairEvent> events;
            std::vector<double> real_only_callbacks;
        };
        auto journal = std::make_shared<Journal>();
        const auto observer = [journal](const ALMetalSurfacePairEvent& event) {
            std::lock_guard lock(journal->mutex); journal->events.push_back(event);
        };
        const auto real_observer = [journal](double time) {
            std::lock_guard lock(journal->mutex); journal->real_only_callbacks.push_back(time);
        };
        const auto snapshots = [&] {
            std::lock_guard lock(journal->mutex); return journal->events;
        };
        const auto make_target = [&] {
            ALMetalRenderTargetDescriptor descriptor;
            descriptor.width = width; descriptor.height = height;
            descriptor.colors[0].format = ALMetalPixelFormat::bgra8_unorm;
            descriptor.colors[0].shader_read = true;
            return std::shared_ptr<const ALMetalRenderTarget>(ALMetalRenderTarget::create(*f.device, descriptor, &f.error));
        };
        double first_real_deadline = 0.;
        unsigned observed_positive = 0;
        // Three sequential admissions exercise expected_mask=2 retirement:
        // leaving a real-only transaction waiting for a nonexistent generated
        // callback would exhaust the Surface's two pending-pair slots.
        for (unsigned round = 0; round != (paired ? 4u : 3u); ++round)
        {
            CAPTURE(round);
            // A genuine R-only first world establishes the irreversibly issued
            // predecessor before the paired arm can certify its midpoint.
            const bool present_generated = paired && round != 0;
            platform.surface->presentationFPS(false);
            const double enabled_before = CACurrentMediaTime();
            CHECK(platform.surface->presentationFPS(true) == 0.);
            if (round == 2 && CACurrentMediaTime() >= first_real_deadline + .4)
                SKIP("Native callbacks exceeded the pre-timeout retirement window; do not infer one-callback retirement");
            const auto prior = snapshots().size();
            std::size_t prior_real_only;
            { std::lock_guard lock(journal->mutex); prior_real_only = journal->real_only_callbacks.size(); }
            auto real = make_target(); INFO(f.error); REQUIRE(real);
            auto frame = f.scheduler->beginFrame("Contained deferred Surface producer", 1000, &f.error);
            REQUIRE(frame);
            auto graph = frame->commandBuffer().resourceUsePlan(); REQUIRE(graph);
            auto real_pass = real->makeRenderPass({}, &f.error); REQUIRE(real_pass);
            f.draw(frame->commandBuffer(), *real_pass, width, height);
            REQUIRE(frame->commandBuffer().retainUntilCompletion(real, &f.error));
            ALMetalDeferredPresenter::Ticket ticket;
            REQUIRE(platform.surface->reserveDeferredPresentation(*f.device, ticket, &f.error)
                == ALMetalDeferredPresenter::Result::queued);
            if (round == 0)
            {
                // Both existing bounds are reserved before optional work. A
                // compatible Bridge reset may rebind the unencoded ticket.
                ALMetalDeferredPresenter::Ticket second, excess;
                REQUIRE(platform.surface->reserveDeferredPresentation(*f.device, second, &f.error)
                    == ALMetalDeferredPresenter::Result::queued);
                CHECK_FALSE(platform.surface->deferredPresentationHasCapacity());
                CHECK(platform.surface->reserveDeferredPresentation(*f.device, excess, &f.error)
                    == ALMetalDeferredPresenter::Result::skipped);
                platform.surface->cancelPendingPairs("contained unbound deferred reservation reset");
            }
            REQUIRE(platform.surface->prepareDeferredRealPresentation(*f.device, frame->commandBuffer(),
                *real->colorTexture(0), ticket, &f.error) == ALMetalDeferredPresenter::Result::queued);
            ALMetalRealPresentationSchedule schedule;
            schedule.ready_host_time = ticket.readyHostTime();
            schedule.content_epoch = 1; schedule.current_source_frame = round + 1;
            schedule.previous_encoded_source_frame = round;
            std::shared_ptr<const ALMetalRenderTarget> generated;
            if (present_generated)
            {
                generated = make_target(); REQUIRE(generated);
                auto generated_pass = generated->makeRenderPass({}, &f.error); REQUIRE(generated_pass);
                f.draw(frame->commandBuffer(), *generated_pass, width, height);
            }
            std::weak_ptr<const ALMetalRenderTarget> generated_lease = generated;
            REQUIRE(platform.surface->deferPresentation(*f.device, frame->commandBuffer(),
                *real->colorTexture(0), generated, present_generated ? .02 : 0., observer,
                present_generated ? std::function<void(double)>{} : real_observer, ticket, &f.error, schedule)
                == ALMetalDeferredPresenter::Result::queued);
            CHECK(graph->stats().valid); CHECK_FALSE(graph->stats().opaque);
            REQUIRE(f.scheduler->submit(*frame, &f.error)); ticket.submitted();
            generated.reset(); real.reset(); real_pass.reset(); frame.reset();
            // No main presentation pump yet. Copy completion alone must retire
            // the generated target lease before display dwell/callbacks.
            REQUIRE(eventually([&] { return platform.surface->deferredPresentationStats().copy_completed == round + 1; }));
            if (present_generated) REQUIRE(eventually([&] { return generated_lease.expired(); }));
            CHECK(snapshots().size() == prior);
            REQUIRE(eventually([&] {
                platform.pump(); platform.surface->presentationVisibility();
                const auto events = snapshots();
                const auto count = [&](ALMetalSurfacePairEventKind kind) {
                    return std::count_if(events.begin() + prior, events.end(),
                        [&](const auto& event) { return event.kind == kind; });
                };
                bool real_observed;
                { std::lock_guard lock(journal->mutex);
                  real_observed = journal->real_only_callbacks.size() - prior_real_only == (present_generated ? 0u : 1u); }
                return (count(ALMetalSurfacePairEventKind::scheduled) == 1 &&
                        count(ALMetalSurfacePairEventKind::realPresented) == 1 &&
                        count(ALMetalSurfacePairEventKind::generatedPresented) == (present_generated ? 1 : 0) && real_observed) ||
                    count(ALMetalSurfacePairEventKind::cancelled) != 0 ||
                    count(ALMetalSurfacePairEventKind::gpuFailed) != 0 ||
                    count(ALMetalSurfacePairEventKind::skipped) != 0;
            }));
            const auto events = snapshots();
            std::vector<ALMetalSurfacePairEvent> current(events.begin() + prior, events.end());
            if (std::any_of(current.begin(), current.end(), [](const auto& event) {
                return event.kind == ALMetalSurfacePairEventKind::cancelled &&
                    event.visibility.known && !event.visibility.visible;
            })) SKIP("Contained Surface lost observed visibility; native display request is unproved");
            const auto scheduled = std::find_if(current.begin(), current.end(), [](const auto& event) {
                return event.kind == ALMetalSurfacePairEventKind::scheduled;
            });
            INFO(f.error); REQUIRE(scheduled != current.end());
            REQUIRE(scheduled->pair_id != 0); CHECK(scheduled->surface_generation == generation);
            CHECK(scheduled->expected_mask == (present_generated ? 3u : 2u));
            if (present_generated) CHECK(scheduled->generated_drawable_id != scheduled->real_drawable_id);
            else CHECK(scheduled->generated_drawable_id == 0);
            CHECK(scheduled->native_error_code == 0);
            CHECK(scheduled->gpu_completion_time > 0.);
            if (scheduled->gpu_readiness_proven)
            {
                CHECK(scheduled->native_command_status >= static_cast<std::uint32_t>(MTLCommandBufferStatusCommitted));
                CHECK(scheduled->native_command_status <= static_cast<std::uint32_t>(MTLCommandBufferStatusCompleted));
                CHECK(scheduled->gpu_end_time == 0.); // Event proof has no isolated copy GPU timestamps.
            }
            else
            {
                REQUIRE(scheduled->producer_complete);
                CHECK(scheduled->native_command_status == static_cast<std::uint32_t>(MTLCommandBufferStatusCompleted));
                CHECK(scheduled->gpu_end_time > scheduled->gpu_start_time);
            }
            CHECK(scheduled->request_time > 0.); CHECK(scheduled->real_deadline > scheduled->request_time);
            if (present_generated) CHECK(std::abs(scheduled->real_deadline - scheduled->generated_deadline - .02) < 1.e-9);
            else CHECK(scheduled->generated_deadline == 0.);
            if (round == 0) first_real_deadline = scheduled->real_deadline;
            unsigned real_count = 0, generated_count = 0, round_positive = 0;
            double first_time = 0., last_time = 0.;
            for (const auto& event : current)
            {
                CHECK(event.pair_id == scheduled->pair_id);
                CHECK(event.surface_generation == generation);
                CHECK(event.real_drawable_id == scheduled->real_drawable_id);
                CHECK(event.generated_drawable_id == scheduled->generated_drawable_id);
                CHECK_FALSE(event.old_epoch);
                CHECK(event.kind != ALMetalSurfacePairEventKind::cancelled);
                CHECK(event.kind != ALMetalSurfacePairEventKind::gpuFailed);
                CHECK(event.kind != ALMetalSurfacePairEventKind::skipped);
                if (event.kind == ALMetalSurfacePairEventKind::realPresented) ++real_count;
                if (event.kind == ALMetalSurfacePairEventKind::generatedPresented) ++generated_count;
                if ((event.kind == ALMetalSurfacePairEventKind::realPresented ||
                     event.kind == ALMetalSurfacePairEventKind::generatedPresented) &&
                    std::isfinite(event.presented_time) && event.presented_time > 0.)
                {
                    if (!round_positive || event.presented_time < first_time) first_time = event.presented_time;
                    last_time = std::max(last_time, event.presented_time);
                    ++observed_positive;
                    ++round_positive;
                }
            }
            CHECK(real_count == 1); CHECK(generated_count == (present_generated ? 1u : 0u));
            // Compare the shipping sink against the existing independent
            // R/G event journal, including the functional R-only callback.
            const auto observed = platform.surface->presentationStats(true, true);
            REQUIRE(CACurrentMediaTime() - enabled_before < 1.);
            const double expected = last_time > first_time ? 1. / (last_time - first_time) : 0.;
            CHECK(observed.samples == (expected ? 2u : std::min(round_positive, 1u)));
            CHECK(std::abs(observed.fps - expected) < 1.e-6);
            { std::lock_guard lock(journal->mutex);
              CHECK(journal->real_only_callbacks.size() - prior_real_only == (present_generated ? 0u : 1u)); }
            CHECK(platform.surface->deferredPresentationStats().copy_submitted == round + 1);
        }
        // Cancellation after snapshot capture but before producer submission
        // must never rebind this source to the Surface's new epoch.
        const auto before_cancel = snapshots().size();
        const auto copied = platform.surface->deferredPresentationStats().copy_submitted;
        auto real = make_target(); REQUIRE(real);
        auto generated = make_target(); REQUIRE(generated);
        std::weak_ptr<const ALMetalRenderTarget> cancelled_lease = generated;
        auto producer = f.device->makeCommandBuffer("Deferred Surface old-epoch control", &f.error); REQUIRE(producer);
        auto pass = real->makeRenderPass({}, &f.error); REQUIRE(pass);
        f.draw(*producer, *pass, width, height);
        ALMetalDeferredPresenter::Ticket ticket;
        REQUIRE(platform.surface->deferPresentation(*f.device, *producer, *real->colorTexture(0),
            generated, .02, observer, {}, ticket, &f.error) == ALMetalDeferredPresenter::Result::queued);
        platform.surface->cancelPendingPairs("contained deferred epoch cancellation");
        REQUIRE(producer->commit(&f.error)); ticket.submitted(); generated.reset();
        REQUIRE(eventually([&] { return cancelled_lease.expired(); }));
        CHECK(platform.surface->deferredPresentationStats().copy_submitted == copied);
        CHECK(snapshots().size() == before_cancel);
        platform.surface->stopDeferredPresentation();
        platform.surface->stopDeferredPresentation(); // Repeated stop is harmless.
        REQUIRE(f.scheduler->waitUntilIdle(2000, &f.error));
        CHECK(f.scheduler->stats().failed == 0);
        CHECK(f.device->uniqueResourceStats().opaque_uncommitted_commands == 0);
        CHECK(eventually([&] { return f.device->uniqueResourceStats().submitted_uses == 0; }));
        std::cout << "actual_deferred_surface_paired=" << paired
                  << " positive_callbacks=" << observed_positive << '\n';
        // Positive callbacks are reported only when observed. A scheduled
        // request or zero timestamp is not physical cadence/visibility proof.
    }
}

TEST_CASE("Production UI direct and fused surface paths complete typed backing ownership",
          "[surface-resource][surface-resource-platform][surface-resource-ui]")
{
    @autoreleasepool
    {
        using namespace surface_resource;
        Fixture f;
        Platform platform(f);
        // Force the same hidden-window availability check used by the direct
        // drawable tests before production UI owns acquisition internally.
        platform.acquire(f).reset();
        constexpr std::size_t uv_offset = 3 * 4 * sizeof(float);
        constexpr std::size_t color_offset = uv_offset + 3 * 2 * sizeof(float);
        std::array<std::uint8_t, color_offset + 3 * 4> bytes{};
        const std::array<float, 12> positions{-1,-1,0,1, 3,-1,0,1, -1,3,0,1};
        std::memcpy(bytes.data(), positions.data(), sizeof(positions));
        for (unsigned i = 0; i < 3; ++i)
        { bytes[color_offset + i * 4 + 1] = 255; bytes[color_offset + i * 4 + 3] = 255; }
        ALMetalBufferDescriptor descriptor;
        descriptor.length = bytes.size();
        auto vertices = ALMetalBuffer::create(*f.device, descriptor, &f.error);
        REQUIRE(vertices);
        REQUIRE(vertices->write(0, bytes.data(), bytes.size(), &f.error));
        auto batch = vertexColorBatch(*vertices, platform.surface->info().width, platform.surface->info().height);
        auto direct = ALMetalUIRenderer::createForSurface(*f.device, *f.scheduler, *platform.surface, &f.error);
        INFO(f.error); REQUIRE(direct);
        REQUIRE(direct->draw(batch, &f.error));
        REQUIRE(direct->endFrame(&f.error));
        REQUIRE(f.scheduler->waitUntilIdle(2000, &f.error));
        CHECK(direct->stats().frames == 1);
        CHECK(direct->stats().batches == 1);
        CHECK(f.scheduler->stats().submitted == 1);
        CHECK(f.scheduler->stats().failed == 0);
        CHECK(f.device->uniqueResourceStats().opaque_uncommitted_commands == 0);
        CHECK(eventually([&] { return f.device->uniqueResourceStats().submitted_uses == 0; }));

        REQUIRE(platform.surface->setDisplayOutput(true, &f.error));
        REQUIRE(direct->reconfigureSurfaceOutput(&f.error));
        REQUIRE(direct->draw(batch, &f.error));
        CHECK(direct->hasOpenFrame());
        CHECK_FALSE(direct->reconfigureSurfaceOutput(&f.error));
        f.error.clear();
        REQUIRE(direct->endFrame(&f.error));
        REQUIRE(f.scheduler->waitUntilIdle(2000, &f.error));
        REQUIRE(platform.surface->setDisplayOutput(false, &f.error));
        REQUIRE(direct->reconfigureSurfaceOutput(&f.error));
        REQUIRE(direct->draw(batch, &f.error));
        REQUIRE(direct->endFrame(&f.error));
        REQUIRE(f.scheduler->waitUntilIdle(2000, &f.error));
        CHECK(direct->stats().frames == 3);
        CHECK(direct->stats().batches == 3);
        CHECK(f.scheduler->stats().submitted == 3);
        CHECK(f.scheduler->stats().failed == 0);
        direct.reset();
        CHECK(f.device->uniqueResourceStats().external_unknown_records == 0);

        auto fused = ALMetalUIRenderer::createForTexture(*f.device, *f.scheduler, ALMetalPixelFormat::bgra8_unorm, &f.error);
        INFO(f.error); REQUIRE(fused);
        REQUIRE(fused->draw(batch, &f.error));
        const auto submissions = ALMetalDevice::committedCommandBufferCount();
        REQUIRE(fused->endFrameAndPresent(*platform.surface, &f.error));
        CHECK(ALMetalDevice::committedCommandBufferCount() == submissions + 1);
        auto output = fused->takeOutputTexture(); REQUIRE(output);
        REQUIRE(f.scheduler->waitUntilIdle(2000, &f.error));
        CHECK(f.scheduler->stats().submitted == 4);
        CHECK(f.scheduler->stats().failed == 0);
        std::vector<std::uint8_t> pixels(static_cast<std::size_t>(batch.target_width) * batch.target_height * 4);
        REQUIRE(output->readback(*f.device, 0, 0, {}, pixels.data(), batch.target_width * 4, &f.error));
        for (std::size_t i = 0; i < pixels.size(); i += 4)
        { CHECK(pixels[i] == 0); CHECK(pixels[i + 1] == 255); CHECK(pixels[i + 2] == 0); CHECK(pixels[i + 3] == 255); }
        fused.reset();
        CHECK(eventually([&] { return f.device->uniqueResourceStats().submitted_uses == 0; }));
        CHECK(f.device->uniqueResourceStats().external_unknown_records == 0);
        CHECK(f.device->uniqueResourceStats().uncommitted_uses == 0);
    }
}

TEST_CASE("Display output transitions preserve coherent drawable generations and float values",
          "[surface-resource][surface-resource-platform][surface-resource-edr]")
{
    @autoreleasepool
    {
        using namespace surface_resource;
        Fixture f;
        Platform platform(f);
        const auto capabilities = platform.surface->displayCapabilities();
        INFO("surface_display_id=" << capabilities.display_id
             << " known=" << capabilities.known
             << " application_suppressed=" << capabilities.application_suppressed
             << " current_headroom=" << capabilities.current_headroom
             << " potential_headroom=" << capabilities.potential_headroom);
        REQUIRE(NSApp);
        // A float surface request must not hide AppKit's current policy, even
        // on a capable display whose available headroom is presently one.
        CHECK(capabilities.application_suppressed ==
              static_cast<bool>([NSApp applicationShouldSuppressHighDynamicRangeContent]));
        CHECK(std::isfinite(capabilities.current_headroom));
        CHECK(std::isfinite(capabilities.potential_headroom));
        CHECK(capabilities.current_headroom >= 1.f);
        CHECK(capabilities.potential_headroom >= capabilities.current_headroom);
        if (capabilities.known) CHECK(capabilities.display_id != 0);

        auto* layer = (__bridge CAMetalLayer*)platform.surface->nativeLayer();
        REQUIRE(layer);
        CHECK(layer.pixelFormat == MTLPixelFormatBGRA8Unorm);
        CHECK_FALSE(layer.wantsExtendedDynamicRangeContent);
        CHECK([layer.toneMapMode isEqualToString:CAToneMapModeAutomatic]);
        REQUIRE(layer.colorspace);
        REQUIRE(CGColorSpaceGetName(layer.colorspace));
        CHECK(CFEqual(CGColorSpaceGetName(layer.colorspace), kCGColorSpaceSRGB));
        auto old_sdr = platform.acquire(f);
        const auto sdr_generation = old_sdr->generation();
        REQUIRE(platform.surface->setDisplayOutput(true, &f.error));
        CHECK(platform.surface->info().generation == sdr_generation + 1);
        CHECK(platform.surface->info().format == ALMetalSurfaceFormat::rgba16_float);
        CHECK(platform.surface->info().extended_dynamic_range);
        CHECK(layer.pixelFormat == MTLPixelFormatRGBA16Float);
        CHECK(layer.wantsExtendedDynamicRangeContent);
        CHECK([layer.toneMapMode isEqualToString:CAToneMapModeNever]);
        REQUIRE(layer.colorspace);
        REQUIRE(CGColorSpaceGetName(layer.colorspace));
        CHECK(CFEqual(CGColorSpaceGetName(layer.colorspace), kCGColorSpaceExtendedLinearSRGB));
        CHECK(layer.EDRMetadata == nil);
        REQUIRE(platform.surface->setDisplayOutput(true, &f.error));
        CHECK(platform.surface->info().generation == sdr_generation + 1);

        auto frame = f.scheduler->beginFrame("Contained EDR drawable frame", 1000, &f.error);
        REQUIRE(frame);
        const auto graph = frame->commandBuffer().resourceUsePlan();
        REQUIRE(graph);
        CHECK_FALSE(platform.surface->present(frame->commandBuffer(), *old_sdr, &f.error));
        CHECK(graph->stats().resources == 0);
        CHECK(graph->stats().passes == 0);
        old_sdr.reset();
        f.error.clear();

        auto drawable = platform.acquire(f);
        CHECK(drawable->generation() == sdr_generation + 1);
        CHECK(((__bridge id<MTLTexture>)drawable->nativeTexture()).pixelFormat == MTLPixelFormatRGBA16Float);
        REQUIRE(drawable->prepareResourceUse(*f.device, &f.error));
        ALMetalRenderPassColorConfig clear;
        clear.clear = {2.0, 1.25, 0.5, 0.75};
        auto pass = ALMetalRenderPass::createForColorAttachment(*f.device,
            drawable->nativeTexture(), ALMetalPixelFormat::rgba16_float,
            clear, drawable->resourceView(), &f.error);
        INFO(f.error); REQUIRE(pass);
        auto encoder = ALMetalRenderEncoder::begin(frame->commandBuffer(), *pass,
            "Contained EDR float drawable clear", &f.error);
        REQUIRE(encoder);
        REQUIRE(encoder->end(&f.error));
        const std::size_t row_bytes = (static_cast<std::size_t>(drawable->width()) * 8 + 255) & ~std::size_t(255);
        auto readback = copyDrawable(f, frame->commandBuffer(), *drawable, row_bytes);
        REQUIRE(platform.surface->present(frame->commandBuffer(), *drawable, &f.error));
        f.completed(*frame, graph);
        CHECK(graph->stats().resources == 2);
        CHECK(graph->stats().passes == 3);
        CHECK_FALSE(graph->stats().opaque);
        std::vector<std::uint8_t> pixels(row_bytes * drawable->height());
        REQUIRE(readback->read(0, pixels.data(), pixels.size(), &f.error));
        const std::array<std::uint16_t, 4> expected{0x4000, 0x3d00, 0x3800, 0x3a00};
        for (std::uint32_t y = 0; y < drawable->height(); ++y)
            for (std::uint32_t x = 0; x < drawable->width(); ++x)
            {
                std::array<std::uint16_t, 4> pixel{};
                std::memcpy(pixel.data(), pixels.data() + y * row_bytes + x * 8, 8);
                CHECK(pixel == expected);
            }
        encoder.reset(); pass.reset(); drawable.reset(); readback.reset(); frame.reset();
        CHECK(f.device->uniqueResourceStats().external_unknown_records == 0);

        auto obsolete_edr = platform.acquire(f);
        REQUIRE(platform.surface->setDisplayOutput(false, &f.error));
        CHECK(platform.surface->info().generation == sdr_generation + 2);
        CHECK(platform.surface->info().format == ALMetalSurfaceFormat::bgra8_unorm);
        CHECK_FALSE(platform.surface->info().extended_dynamic_range);
        CHECK(layer.pixelFormat == MTLPixelFormatBGRA8Unorm);
        CHECK_FALSE(layer.wantsExtendedDynamicRangeContent);
        CHECK([layer.toneMapMode isEqualToString:CAToneMapModeAutomatic]);
        REQUIRE(layer.colorspace);
        REQUIRE(CGColorSpaceGetName(layer.colorspace));
        CHECK(CFEqual(CGColorSpaceGetName(layer.colorspace), kCGColorSpaceSRGB));
        REQUIRE(platform.surface->setDisplayOutput(false, &f.error));
        CHECK(platform.surface->info().generation == sdr_generation + 2);
        auto sdr_frame = f.scheduler->beginFrame("Contained SDR output restoration", 1000, &f.error);
        REQUIRE(sdr_frame);
        auto sdr_graph = sdr_frame->commandBuffer().resourceUsePlan();
        REQUIRE(sdr_graph);
        CHECK_FALSE(platform.surface->present(sdr_frame->commandBuffer(), *obsolete_edr, &f.error));
        CHECK(sdr_graph->stats().resources == 0);
        CHECK(sdr_graph->stats().passes == 0);
        obsolete_edr.reset();
        f.error.clear();
        auto sdr = platform.acquire(f);
        REQUIRE(sdr->prepareResourceUse(*f.device, &f.error));
        auto sdr_pass = ALMetalRenderPass::createForColorAttachment(*f.device,
            sdr->nativeTexture(), ALMetalPixelFormat::bgra8_unorm,
            {}, sdr->resourceView(), &f.error);
        REQUIRE(sdr_pass);
        f.draw(sdr_frame->commandBuffer(), *sdr_pass, sdr->width(), sdr->height());
        REQUIRE(platform.surface->present(sdr_frame->commandBuffer(), *sdr, &f.error));
        f.completed(*sdr_frame, sdr_graph);
        sdr_pass.reset(); sdr.reset(); sdr_frame.reset();
        CHECK(f.device->uniqueResourceStats().external_unknown_records == 0);
        CHECK(f.device->uniqueResourceStats().uncommitted_uses == 0);

        bool off_thread_result = true;
        ALMetalDisplayCapabilities off_thread_capabilities;
        std::string off_thread_error;
        std::thread other([&] {
            off_thread_capabilities = platform.surface->displayCapabilities();
            off_thread_result = platform.surface->setDisplayOutput(true, &off_thread_error);
        });
        other.join();
        CHECK_FALSE(off_thread_result);
        CHECK_FALSE(off_thread_capabilities.known);
        CHECK_FALSE(off_thread_capabilities.application_suppressed);
        CHECK(off_thread_capabilities.display_id == 0);
        CHECK(off_thread_capabilities.current_headroom == 1.f);
        CHECK(off_thread_capabilities.potential_headroom == 1.f);
        CHECK_FALSE(off_thread_error.empty());
        CHECK(platform.surface->info().generation == sdr_generation + 2);
    }
}

TEST_CASE("World EDR and reference-white UI reach a real float drawable without an SDR boundary",
          "[surface-resource][surface-resource-platform][surface-resource-edr][surface-resource-edr-chain]")
{
    @autoreleasepool
    {
        using namespace surface_resource;
        Fixture f;
        Platform platform(f);
        REQUIRE(platform.surface->setDisplayOutput(true, &f.error));
        const auto width = platform.surface->info().width;
        const auto height = platform.surface->info().height;
        REQUIRE(width >= 4);
        REQUIRE(height >= 2);

        auto world = ALMetalWorldGBufferRenderer::create(*f.device, 1, &f.error);
        INFO(f.error); REQUIRE(world);
        auto data = ALMetalWorldFrameData::create(*f.device, &f.error);
        REQUIRE(data);
        data->beginFrame(1);
        world->setFrameData(data);
        ALMetalRenderTargetDescriptor source_descriptor;
        source_descriptor.width = width;
        source_descriptor.height = height;
        source_descriptor.colors[0].format = ALMetalPixelFormat::rgba16_float;
        source_descriptor.label = "Joined EDR authored world HDR source";
        auto source = ALMetalRenderTarget::create(*f.device, source_descriptor, &f.error);
        INFO(f.error); REQUIRE(source);
        std::vector<std::array<__fp16, 4>> authored(std::size_t(width) * height);
        for (std::uint32_t y = 0; y < height; ++y)
            for (std::uint32_t x = 0; x < width; ++x)
                authored[std::size_t(y) * width + x] = {
                    __fp16(8.f), __fp16(2.f + 2.f * x / (width - 1)),
                    __fp16(.5f + 1.5f * y / (height - 1)), __fp16(.375f)};
        auto upload = f.device->makeCommandBuffer("Joined EDR world HDR upload", &f.error);
        REQUIRE(upload);
        REQUIRE(const_cast<ALMetalTexture*>(source->colorTexture(0))->upload(
            *upload, 0, 0, {}, authored.data(), std::size_t(width) * 8, &f.error));
        REQUIRE(upload->commitAndWait(&f.error));

        ALMetalWorldDisplayPostScene display_scene;
        display_scene.source = source.get();
        display_scene.hdr = true;
        display_scene.edr_output = true;
        display_scene.edr_headroom = 4.f;
        auto display = world->renderDisplayPost(display_scene, &f.error);
        INFO(f.error); REQUIRE(display);
        REQUIRE(display->descriptor().colors[0].format == ALMetalPixelFormat::rgba16_float);
        ALMetalWorldPresentationScene presentation_scene;
        presentation_scene.source = display.get();
        presentation_scene.output_width = width;
        presentation_scene.output_height = height;
        presentation_scene.edr_output = true;
        presentation_scene.edr_headroom = 4.f;
        auto presentation = world->renderPresentationPost(presentation_scene, &f.error);
        INFO(f.error); REQUIRE(presentation);
        REQUIRE(presentation->descriptor().colors[0].format == ALMetalPixelFormat::rgba16_float);

        constexpr std::size_t uv_offset = 3 * 4 * sizeof(float);
        constexpr std::size_t color_offset = uv_offset + 3 * 2 * sizeof(float);
        std::array<std::uint8_t, color_offset + 3 * 4> bytes{};
        const std::array<float, 12> positions{-1,-1,0,1, 3,-1,0,1, -1,3,0,1};
        std::memcpy(bytes.data(), positions.data(), sizeof(positions));
        std::memset(bytes.data() + color_offset, 255, 3 * 4);
        ALMetalBufferDescriptor vertex_descriptor;
        vertex_descriptor.length = bytes.size();
        auto vertices = ALMetalBuffer::create(*f.device, vertex_descriptor, &f.error);
        REQUIRE(vertices);
        REQUIRE(vertices->write(0, bytes.data(), bytes.size(), &f.error));
        auto ui = ALMetalUIRenderer::createForTexture(*f.device, *f.scheduler,
            ALMetalPixelFormat::rgba16_float, &f.error, false, true);
        INFO(f.error); REQUIRE(ui);
        REQUIRE(ui->setFrameBackground(presentation->colorTexture(0), &f.error));
        auto white = vertexColorBatch(*vertices, width, height);
        const auto white_width = width / 4;
        white.scissor = {width - white_width, 0, white_width, height};
        REQUIRE(ui->draw(white, &f.error));
        REQUIRE(ui->endFrame(&f.error));
        auto composite = ui->takeOutputTexture();
        REQUIRE(composite);
        REQUIRE(composite->descriptor().format == ALMetalPixelFormat::rgba16_float);
        REQUIRE(f.scheduler->waitUntilIdle(2000, &f.error));
        std::vector<std::array<std::uint16_t, 4>> before_present(std::size_t(width) * height);
        REQUIRE(composite->readback(*f.device, 0, 0, {}, before_present.data(),
            std::size_t(width) * 8, &f.error));

        // Use the exact production append-copy shader. This typed equivalent
        // lets the test insert a declared readback before presentation without
        // introducing a shipping-only test callback into the UI owner.
        auto library = ALMetalShaderLibrary::loadBuiltin(*f.device, &f.error);
        INFO(f.error); REQUIRE(library);
        ALMetalRenderPipelineDescriptor pipeline_descriptor;
        pipeline_descriptor.library = library.get();
        pipeline_descriptor.vertex_function = "almetal_resample_vertex";
        pipeline_descriptor.fragment_function = "almetal_present_gl_rows_fragment";
        pipeline_descriptor.colors[0].format = ALMetalPixelFormat::rgba16_float;
        pipeline_descriptor.label = "Joined production EDR drawable copy";
        auto pipeline = ALMetalRenderPipeline::create(*f.device, pipeline_descriptor, &f.error);
        INFO(f.error); REQUIRE(pipeline);
        REQUIRE(pipeline->shaderValidationMode() == static_cast<int>(MTLShaderValidationEnabled));
        ALMetalSamplerDescriptor sampler_descriptor;
        sampler_descriptor.min_filter = ALMetalSamplerFilter::nearest;
        sampler_descriptor.mag_filter = ALMetalSamplerFilter::nearest;
        sampler_descriptor.mip_filter = ALMetalSamplerMipFilter::none;
        sampler_descriptor.address_s = ALMetalSamplerAddressMode::clamp_to_edge;
        sampler_descriptor.address_t = ALMetalSamplerAddressMode::clamp_to_edge;
        auto sampler = ALMetalSamplerState::create(*f.device, sampler_descriptor, &f.error);
        REQUIRE(sampler);
        auto drawable = platform.acquire(f);
        REQUIRE(drawable->prepareResourceUse(*f.device, &f.error));
        auto frame = f.scheduler->beginFrame("Joined EDR drawable and ordered readback", 1000, &f.error);
        REQUIRE(frame);
        auto graph = frame->commandBuffer().resourceUsePlan();
        REQUIRE(graph);
        auto pass = ALMetalRenderPass::createForColorAttachment(*f.device,
            drawable->nativeTexture(), ALMetalPixelFormat::rgba16_float,
            {}, drawable->resourceView(), &f.error);
        REQUIRE(pass);
        auto encoder = ALMetalRenderEncoder::begin(frame->commandBuffer(), *pass,
            "Joined production EDR drawable copy", &f.error);
        REQUIRE(encoder);
        REQUIRE(encoder->setViewport({0, 0, double(width), double(height), 0, 1}, &f.error));
        REQUIRE(encoder->setCullMode(ALMetalCullMode::none, &f.error));
        REQUIRE(encoder->setScissor({0, 0, width, height}, &f.error));
        REQUIRE(encoder->setPipeline(*pipeline, &f.error));
        REQUIRE(encoder->setFragmentTexture(0, composite.get(), &f.error));
        REQUIRE(encoder->setFragmentSampler(0, sampler.get(), &f.error));
        REQUIRE(encoder->draw(ALMetalPrimitiveType::triangle, 0, 3, 1, &f.error));
        REQUIRE(encoder->end(&f.error));
        const std::size_t row_bytes = (std::size_t(width) * 8 + 255) & ~std::size_t(255);
        auto readback = copyDrawable(f, frame->commandBuffer(), *drawable, row_bytes);
        REQUIRE(platform.surface->present(frame->commandBuffer(), *drawable, &f.error));
        f.completed(*frame, graph);
        CHECK(graph->stats().resources == 3); // UI source, drawable, readback.
        CHECK(graph->stats().passes == 3); // Typed render, declared copy, present.
        CHECK_FALSE(graph->stats().opaque);
        std::vector<std::uint8_t> pixels(row_bytes * height);
        REQUIRE(readback->read(0, pixels.data(), pixels.size(), &f.error));
        std::uint32_t highlights = 0, whites = 0;
        for (std::uint32_t y = 0; y < height; ++y)
            for (std::uint32_t x = 0; x < width; ++x)
            {
                std::array<std::uint16_t, 4> pixel{};
                std::memcpy(pixel.data(), pixels.data() + std::size_t(y) * row_bytes + x * 8, 8);
                const auto& original = before_present[std::size_t(height - 1 - y) * width + x];
                CAPTURE(x, y);
                for (unsigned c = 0; c < 3; ++c) CHECK(pixel[c] == original[c]);
                CHECK(pixel[3] == 0x3c00); // Final drawable is opaque, not scene glow alpha.
                if (x >= width - white_width)
                {
                    CHECK(pixel[0] == 0x3c00);
                    CHECK(pixel[1] == 0x3c00);
                    CHECK(pixel[2] == 0x3c00);
                    ++whites;
                }
                else
                {
                    const auto red = LLMetalUICaptureFormat::halfValue(pixel[0]);
                    CHECK(std::isfinite(red));
                    CHECK(red > 1.f);
                    CHECK(red <= 4.f);
                    ++highlights;
                }
            }
        CHECK(whites == white_width * height);
        CHECK(highlights == (width - white_width) * height);
        auto* layer = (__bridge CAMetalLayer*)platform.surface->nativeLayer();
        REQUIRE(layer);
        CHECK(layer.pixelFormat == MTLPixelFormatRGBA16Float);
        CHECK(layer.wantsExtendedDynamicRangeContent);
        REQUIRE(layer.colorspace);
        REQUIRE(CGColorSpaceGetName(layer.colorspace));
        CHECK(CFEqual(CGColorSpaceGetName(layer.colorspace), kCGColorSpaceExtendedLinearSRGB));
        CHECK([layer.toneMapMode isEqualToString:CAToneMapModeNever]);
        CHECK(layer.EDRMetadata == nil);
    }
}

TEST_CASE("Capture format keys keep encoded storage distinct from linear display",
          "[surface-resource][surface-resource-edr][surface-resource-cpu]")
{
    using namespace LLMetalUICaptureFormat;
    const std::array formats{ALMetalPixelFormat::rgba8_unorm,
        ALMetalPixelFormat::rgba8_unorm_srgb, ALMetalPixelFormat::bgra8_unorm,
        ALMetalPixelFormat::bgra8_unorm_srgb};
    for (std::uint32_t index = 0; index < formats.size(); ++index)
    {
        CHECK(cacheIndex(formats[index], false, false) == index);
        CHECK(cacheIndex(formats[index], true, false) == index + 4);
        CHECK(cacheIndex(formats[index], false, true) == cache_size);
    }
    CHECK(cacheIndex(ALMetalPixelFormat::rgba16_float, false, true) == 8);
    CHECK(cacheIndex(ALMetalPixelFormat::rgba16_float, false, false) == cache_size);
    CHECK(cacheIndex(ALMetalPixelFormat::rgba16_float, true, true) == cache_size);
    CHECK(cacheIndex(ALMetalPixelFormat::invalid, false, false) == cache_size);
}

TEST_CASE("Linear display pixel consumers return finite SDR bytes with independent alpha",
          "[surface-resource][surface-resource-edr][surface-resource-cpu]")
{
    using namespace LLMetalUICaptureFormat;
    const std::array<std::uint16_t, 4> extended{0x4000, 0x3800, 0x3400, 0x3800};
    const std::array<std::uint8_t, 4> expected{255, 188, 137, 128};
    CHECK(linearDisplayHalfToRGBA8(extended) == expected);
    const std::array<std::uint16_t, 4> invalid{0x7c00, 0x7e00, 0xb800, 0x7c00};
    const std::array<std::uint8_t, 4> black{};
    CHECK(linearDisplayHalfToRGBA8(invalid) == black);
    const std::array<std::uint16_t, 4> tiny{0x0001, 0x8000, 0x3c00, 0x3e00};
    const std::array<std::uint8_t, 4> tiny_expected{0, 0, 255, 255};
    CHECK(linearDisplayHalfToRGBA8(tiny) == tiny_expected);

    // Exhaust the storage representation against the native half decoder;
    // NaN payload canonicalization is irrelevant to the finite SDR boundary.
    for (std::uint32_t value = 0; value <= 0xffffu; ++value)
    {
        const auto bits = static_cast<std::uint16_t>(value);
        __fp16 native{};
        std::memcpy(&native, &bits, sizeof(bits));
        const float expected_value = static_cast<float>(native);
        const float actual = halfValue(bits);
        if (std::isnan(expected_value)) CHECK(std::isnan(actual));
        else CHECK(std::bit_cast<std::uint32_t>(actual) ==
                   std::bit_cast<std::uint32_t>(expected_value));
    }
}
