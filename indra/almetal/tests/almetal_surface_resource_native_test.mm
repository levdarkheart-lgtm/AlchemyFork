/**
 * @file almetal_surface_resource_native_test.mm
 * @brief Actual CAMetalLayer and frame-scheduler typed backing ownership.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#include "../almetaldevice.h"
#include "../almetaldiagnostictelemetry.h"
#include "../almetalframe.h"
#include "../almetalpipeline.h"
#include "../almetalresource.h"
#include "../almetalsurface.h"
#include "../almetaluirenderer.h"
#include "../almetalworld.h"
#include "../../llrender/llmetaluicaptureformat.h"

#import <Foundation/Foundation.h>
#import <AppKit/AppKit.h>
#import <Metal/Metal.h>
#import <QuartzCore/CAMetalLayer.h>
#import <QuartzCore/CABase.h>
#include <SDL3/SDL.h>
#include <catch2/catch_test_macros.hpp>

#include <array>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <memory>
#include <string>
#include <thread>
#include <vector>

namespace surface_resource
{
namespace RP = ALMetalResourcePlanning;
namespace DT = ALMetalDiagnosticTelemetry;

struct PresentationTelemetry
{
    std::string directory;
    DT::Config config;
    PresentationTelemetry()
    {
        char pattern[] = "/tmp/almetal-surface-telemetry-XXXXXX";
        auto* path = mkdtemp(pattern);
        REQUIRE(path);
        directory = path;
        config.path = directory + "/events.jsonl";
        config.source_sha = "92ddb0966c21677956eab3ecfe8dbee44a9ab813";
        config.build_id = "contained-surface-command-identity";
        config.profile = DT::Profile::command_timeline;
        config.max_bytes = 1024 * 1024;
        config.ring_records = 1024;
        config.writer_interval_ms = 100;
    }
    ~PresentationTelemetry()
    {
        DT::stop();
        std::filesystem::remove_all(directory);
    }
    void start()
    {
        REQUIRE_FALSE(DT::enabled());
        std::string error;
        REQUIRE(DT::start(config, &error));
        REQUIRE(error.empty());
    }
    std::vector<NSDictionary*> rows()
    {
        DT::stop();
        std::ifstream stream(config.path);
        REQUIRE(stream.good());
        std::vector<NSDictionary*> result;
        std::string line;
        while (std::getline(stream, line))
        {
            auto data = [NSData dataWithBytes:line.data() length:line.size()];
            NSError* error = nil;
            id object = [NSJSONSerialization JSONObjectWithData:data options:0 error:&error];
            REQUIRE(error == nil);
            REQUIRE([object isKindOfClass:NSDictionary.class]);
            result.push_back(object);
        }
        REQUIRE(result.size() >= 2);
        CHECK([result.front()[@"event"] isEqual:@"header"]);
        CHECK([result.back()[@"event"] isEqual:@"footer"]);
        return result;
    }
};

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

// A real layer/run-loop control. Missing display delivery is reported explicitly
// rather than replacing the platform drawable with a fabricated update.
std::unique_ptr<ALMetalDrawable> linkedDrawable(Platform& platform, Fixture& f)
{
    const auto until = std::chrono::steady_clock::now() + std::chrono::seconds(3);
    while (std::chrono::steady_clock::now() < until)
    {
        SDL_PumpEvents();
        if (platform.surface->hasPresentationDemand())
        {
            auto drawable = platform.surface->nextDrawable(&f.error);
            if (drawable) return drawable;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
    SKIP("Actual CAMetalDisplayLink drawable unavailable after 3s; window may be occluded: " << f.error);
    return nullptr;
}

void enableDisplayLink(Platform& platform, Fixture& f)
{
    REQUIRE(SDL_ShowWindow(platform.window.get()));
    REQUIRE(SDL_SyncWindow(platform.window.get()));
    SDL_PumpEvents();
    if (!platform.surface->setDisplayLinkEnabled(true, &f.error))
        SKIP("Actual CAMetalDisplayLink setup unavailable: " << f.error);
    REQUIRE(platform.surface->displayLinkActive());
}

std::unique_ptr<ALMetalRenderPass> clearDrawable(
    Fixture& f, ALMetalFrame& frame, ALMetalDrawable& drawable)
{
    REQUIRE(drawable.prepareResourceUse(*f.device, &f.error));
    auto pass = ALMetalRenderPass::createForColorAttachment(*f.device,
        drawable.nativeTexture(), ALMetalPixelFormat::bgra8_unorm,
        {}, drawable.resourceView(), &f.error);
    INFO(f.error); REQUIRE(pass);
    auto encoder = ALMetalRenderEncoder::begin(frame.commandBuffer(), *pass,
        "Contained display-link drawable clear", &f.error);
    INFO(f.error); REQUIRE(encoder);
    REQUIRE(encoder->end(&f.error));
    return pass;
}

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

TEST_CASE("Display-link drawables present after commit with one typed backing and actual timestamps",
          "[surface-resource][surface-resource-platform][surface-resource-display-link]")
{
    @autoreleasepool
    {
        using namespace surface_resource;
        Fixture f;
        Platform platform(f);
        enableDisplayLink(platform, f);
        auto drawable = linkedDrawable(platform, f);
        REQUIRE(drawable->prepareResourceUse(*f.device, &f.error));
        const auto identity = drawable->resourceView().identity();
        REQUIRE(identity != 0);
        CHECK(drawable->resourceView().nativeIdentity() == drawable->nativeTexture());
        REQUIRE(drawable->prepareResourceUse(*f.device, &f.error));
        CHECK(drawable->resourceView().identity() == identity);
        CHECK(f.device->uniqueResourceStats().external_unknown_records == 1);

        // A second acquisition needs a different actual callback. It may not
        // silently fall through to CAMetalLayer.nextDrawable in linked mode.
        const auto callbacks = platform.surface->displayLinkStats().callbacks;
        auto second = platform.surface->nextDrawable(&f.error);
        if (second)
        {
            CHECK(platform.surface->displayLinkStats().callbacks > callbacks);
            CHECK(second->nativeHandle() != drawable->nativeHandle());
        }
        second.reset();
        drawable.reset();
        CHECK(f.device->uniqueResourceStats().external_unknown_records == 0);

        PresentationTelemetry telemetry;
        telemetry.start();
        const auto session = DT::statistics().session_id;
        std::vector<DT::CommandToken> producing_commands;

        // The API/Shader validation layer may make an initial encoding exceed
        // the supplied deadline. Keep those misses and retry a bounded number
        // of real callbacks; none is fabricated as a presentation result.
        for (unsigned attempt = 0;
             attempt < 6 && platform.surface->displayLinkStats().presented == 0;
             ++attempt)
        {
            ALMetalDiagnosticFrameScope scope({91 + attempt, DT::ViewKind::main, -1});
            drawable = linkedDrawable(platform, f);
            auto frame = f.scheduler->beginFrame("Alchemy production UI frame", 1000, &f.error);
            INFO(f.error); REQUIRE(frame);
            const auto producer = frame->commandBuffer().diagnosticToken();
            REQUIRE(producer.session_id == session);
            REQUIRE(producer.command_id != 0);
            producing_commands.push_back(producer);
            auto graph = frame->commandBuffer().resourceUsePlan(); REQUIRE(graph);
            auto pass = clearDrawable(f, *frame, *drawable);
            const auto prior = platform.surface->displayLinkStats();
            REQUIRE(platform.surface->present(frame->commandBuffer(), *drawable, &f.error));
            CHECK(drawable->wasPresented()); // Registration, not actual display.
            CHECK(platform.surface->displayLinkStats().registered == prior.registered + 1);
            CHECK(platform.surface->displayLinkStats().presented == prior.presented);
            CHECK_FALSE(platform.surface->present(frame->commandBuffer(), *drawable, &f.error));
            CHECK(graph->stats().resources == 1);
            CHECK(graph->stats().passes == 2);
            f.completed(*frame, graph);
            const auto until = std::chrono::steady_clock::now() + std::chrono::milliseconds(500);
            while (platform.surface->displayLinkStats().presented == prior.presented &&
                   platform.surface->displayLinkStats().deadline_misses == prior.deadline_misses &&
                   platform.surface->displayLinkStats().dropped == prior.dropped &&
                   std::chrono::steady_clock::now() < until)
            {
                SDL_PumpEvents();
                platform.surface->hasPresentationDemand();
                std::this_thread::sleep_for(std::chrono::milliseconds(1));
            }
            pass.reset(); frame.reset(); drawable.reset();
        }
        const auto stats = platform.surface->displayLinkStats();
        std::cout << "display_link_actual callbacks=" << stats.callbacks
                  << " registered=" << stats.registered << " presented=" << stats.presented
                  << " deadline_misses=" << stats.deadline_misses << " dropped=" << stats.dropped << '\n';
        REQUIRE(stats.presented > 0);
        REQUIRE(stats.sample_count > 0);
        bool actual_sample = false;
        for (const auto& sample : stats.samples)
        {
            if (sample.presented <= 0.) continue;
            actual_sample = true;
            CHECK(sample.request != 0);
            CHECK(sample.present_called > 0.);
            CHECK(sample.present_called < sample.deadline);
            CHECK(sample.target >= sample.deadline);
            CHECK(sample.presented >= sample.present_called);
        }
        CHECK(actual_sample);
        CHECK(f.scheduler->stats().failed == 0);
        CHECK(f.scheduler->stats().in_flight == 0);
        CHECK(f.device->uniqueResourceStats().external_unknown_records == 0);
        CHECK(f.device->uniqueResourceStats().uncommitted_uses == 0);

        REQUIRE(eventually([&] {
            return DT::statistics().commands_completed == producing_commands.size();
        }));
        const auto records = telemetry.rows();
        unsigned actual_joins = 0;
        for (auto metric : records)
        {
            if (![metric[@"event"] isEqual:@"metrics"] ||
                ![metric[@"name"] isEqual:@"display_link_presented"]) continue;
            NSArray* values = metric[@"values"];
            REQUIRE(values.count == 8);
            if ([values[5] unsignedLongLongValue] == 0) continue; // Dropped drawable, not scanout.
            const auto command_id = [values[7] unsignedLongLongValue];
            REQUIRE(command_id != 0);
            REQUIRE([metric[@"session_id"] unsignedLongLongValue] == session);
            bool known_producer = false, created = false, create_end = false;
            bool commit_begin = false, commit_end = false, completed = false;
            for (const auto& producer : producing_commands)
                if (producer.command_id == command_id && producer.session_id == session)
                {
                    known_producer = true;
                    CHECK([metric[@"frame_id"] unsignedLongLongValue] == producer.frame.frame_id);
                }
            for (auto command : records)
            {
                if ([command[@"session_id"] unsignedLongLongValue] != session ||
                    [command[@"command_id"] unsignedLongLongValue] != command_id) continue;
                if ([command[@"event"] isEqual:@"command_create_begin"])
                {
                    created = true;
                    CHECK([command[@"label"] isEqual:@"Alchemy production UI frame"]);
                }
                if ([command[@"event"] isEqual:@"command_create_end"])
                    create_end = [command[@"created"] boolValue];
                if ([command[@"event"] isEqual:@"command_commit_begin"]) commit_begin = true;
                if ([command[@"event"] isEqual:@"command_commit_end"]) commit_end = true;
                if ([command[@"event"] isEqual:@"command_complete"])
                    completed = [command[@"native_status"] unsignedLongLongValue] == 4;
            }
            CHECK(known_producer);
            CHECK(created);
            CHECK(create_end);
            CHECK(commit_begin);
            CHECK(commit_end);
            CHECK(completed);
            ++actual_joins;
        }
        CHECK(actual_joins > 0);
        CHECK([records.back()[@"io_errors"] unsignedLongLongValue] == 0);
        CHECK([records.back()[@"dropped_budget"] unsignedLongLongValue] == 0);
    }
}

TEST_CASE("Display-link cancellation and deadline expiry retire real frame slots without presentation",
          "[surface-resource][surface-resource-platform][surface-resource-display-link]")
{
    @autoreleasepool
    {
        using namespace surface_resource;
        Fixture f;
        Platform platform(f);
        enableDisplayLink(platform, f);
        PresentationTelemetry telemetry;
        telemetry.start();
        const auto session = DT::statistics().session_id;
        auto drawable = linkedDrawable(platform, f);
        auto frame = f.scheduler->beginFrame("Contained linked cancellation", 1000, &f.error);
        REQUIRE(frame);
        auto graph = frame->commandBuffer().resourceUsePlan(); REQUIRE(graph);
        auto pass = clearDrawable(f, *frame, *drawable);
        REQUIRE(platform.surface->present(frame->commandBuffer(), *drawable, &f.error));
        const auto before_cancel = platform.surface->displayLinkStats();
        frame.reset(); // Drops the post-commit hook without invoking present.
        CHECK(graph->stats().retired);
        pass.reset(); drawable.reset();
        CHECK(f.scheduler->stats().submitted == 0);
        CHECK(f.scheduler->stats().in_flight == 0);
        CHECK(platform.surface->displayLinkStats().presented == before_cancel.presented);
        CHECK(platform.surface->displayLinkStats().sample_count == before_cancel.sample_count);
        CHECK(f.device->uniqueResourceStats().external_unknown_records == 0);
        CHECK(f.device->uniqueResourceStats().uncommitted_uses == 0);

        drawable = linkedDrawable(platform, f);
        frame = f.scheduler->beginFrame("Contained linked deadline expiry", 1000, &f.error);
        REQUIRE(frame); // The only scheduler slot was returned by cancellation.
        const auto expired_producer = frame->commandBuffer().diagnosticToken();
        REQUIRE(expired_producer.session_id == session);
        REQUIRE(expired_producer.command_id != 0);
        graph = frame->commandBuffer().resourceUsePlan(); REQUIRE(graph);
        pass = clearDrawable(f, *frame, *drawable);
        REQUIRE(platform.surface->present(frame->commandBuffer(), *drawable, &f.error));
        const auto before_expiry = platform.surface->displayLinkStats();
        // Deliberately withhold an acquired live refresh request, independent
        // of GPU completion. This is a failure control, not a cadence sample.
        std::this_thread::sleep_for(std::chrono::seconds(1));
        f.completed(*frame, graph);
        const auto after_expiry = platform.surface->displayLinkStats();
        CHECK(after_expiry.deadline_misses == before_expiry.deadline_misses + 1);
        CHECK(after_expiry.presented == before_expiry.presented);
        CHECK(after_expiry.sample_count == before_expiry.sample_count);
        CHECK(f.scheduler->stats().submitted == 1);
        CHECK(f.scheduler->stats().completed == 1);
        CHECK(f.scheduler->stats().failed == 0);
        CHECK(f.scheduler->stats().in_flight == 0);
        pass.reset(); frame.reset(); drawable.reset();
        CHECK(f.device->uniqueResourceStats().external_unknown_records == 0);
        CHECK(f.device->uniqueResourceStats().uncommitted_uses == 0);
        auto reused = f.scheduler->beginFrame("Contained linked expired slot reuse", 0, &f.error);
        REQUIRE(reused);
        const auto records = telemetry.rows();
        unsigned missed_joins = 0;
        for (auto metric : records)
        {
            if (![metric[@"event"] isEqual:@"metrics"] ||
                ![metric[@"name"] isEqual:@"display_link_missed"]) continue;
            NSArray* values = metric[@"values"];
            REQUIRE(values.count == 8);
            CHECK([metric[@"session_id"] unsignedLongLongValue] == session);
            CHECK([values[7] unsignedLongLongValue] == expired_producer.command_id);
            ++missed_joins;
        }
        CHECK(missed_joins == 1);
    }
}

TEST_CASE("Display-link lifecycle invalidates acquired demand and feature-off retains ordinary presentation",
          "[surface-resource][surface-resource-platform][surface-resource-display-link]")
{
    @autoreleasepool
    {
        using namespace surface_resource;
        Fixture f;
        Platform platform(f);
        enableDisplayLink(platform, f);
        for (unsigned transition = 0; transition < 5; ++transition)
        {
            INFO("lifecycle transition " << transition);
            auto stale = linkedDrawable(platform, f);
            auto frame = f.scheduler->beginFrame("Contained stale linked demand", 1000, &f.error);
            REQUIRE(frame);
            auto graph = frame->commandBuffer().resourceUsePlan(); REQUIRE(graph);
            switch (transition)
            {
            case 0: REQUIRE(platform.surface->setDisplayLinkSuspended(true, &f.error)); break;
            case 1: REQUIRE(platform.surface->resize(80, 52, &f.error)); break;
            case 2: REQUIRE(platform.surface->setDisplayOutput(true, &f.error)); break;
            case 3: REQUIRE(platform.surface->setDisplaySyncEnabled(false, &f.error)); break;
            case 4: platform.surface->invalidateDisplayLinkUpdates(); break;
            }
            CHECK_FALSE(platform.surface->present(frame->commandBuffer(), *stale, &f.error));
            CHECK_FALSE(stale->wasPresented());
            frame.reset(); stale.reset();
            CHECK(graph->stats().retired);
            CHECK(f.device->uniqueResourceStats().uncommitted_uses == 0);
            REQUIRE(platform.surface->setDisplayLinkSuspended(false, &f.error));
            REQUIRE(platform.surface->setDisplaySyncEnabled(true, &f.error));
            REQUIRE(platform.surface->setDisplayOutput(false, &f.error));
            REQUIRE(platform.surface->displayLinkActive());
        }
        CHECK(f.scheduler->stats().submitted == 0);
        REQUIRE(platform.surface->setDisplayLinkEnabled(false, &f.error));
        CHECK_FALSE(platform.surface->displayLinkActive());
        CHECK(platform.surface->hasPresentationDemand());
        const auto off_stats = platform.surface->displayLinkStats();
        auto ordinary = platform.acquire(f);
        auto frame = f.scheduler->beginFrame("Contained feature-off ordinary presentation", 1000, &f.error);
        REQUIRE(frame);
        auto graph = frame->commandBuffer().resourceUsePlan(); REQUIRE(graph);
        auto pass = clearDrawable(f, *frame, *ordinary);
        REQUIRE(platform.surface->present(frame->commandBuffer(), *ordinary, &f.error));
        f.completed(*frame, graph);
        CHECK(platform.surface->displayLinkStats().callbacks == off_stats.callbacks);
        CHECK(platform.surface->displayLinkStats().registered == off_stats.registered);
        CHECK(f.scheduler->stats().failed == 0);
        CHECK(f.scheduler->stats().in_flight == 0);
    }
}

TEST_CASE("Exact-window fullscreen boundaries retire pending and acquired demand at unchanged extent",
          "[surface-resource][surface-resource-platform][surface-resource-display-link][surface-resource-fullscreen]")
{
    @autoreleasepool
    {
        using namespace surface_resource;
        Fixture f;
        Platform platform(f);
        enableDisplayLink(platform, f);
        NSWindow* window = (__bridge NSWindow*)SDL_GetPointerProperty(
            SDL_GetWindowProperties(platform.window.get()), SDL_PROP_WINDOW_COCOA_WINDOW_POINTER, nullptr);
        REQUIRE(window);
        const auto info = platform.surface->info();

        // Post only the documented lifecycle notifications: no actual native
        // fullscreen transition or viewer launch is needed for this control.
        for (NSNotificationName name in @[
            NSWindowWillEnterFullScreenNotification, NSWindowDidEnterFullScreenNotification,
            NSWindowWillExitFullScreenNotification, NSWindowDidExitFullScreenNotification])
        {
            INFO(name.UTF8String);
            auto stale = linkedDrawable(platform, f);
            const auto until = std::chrono::steady_clock::now() + std::chrono::seconds(3);
            while (!platform.surface->hasPresentationDemand())
            {
                if (std::chrono::steady_clock::now() >= until)
                    SKIP("Actual pending fullscreen-control demand unavailable after 3s");
                SDL_PumpEvents();
                std::this_thread::sleep_for(std::chrono::milliseconds(1));
            }
            const auto before = platform.surface->displayLinkStats();
            [[NSNotificationCenter defaultCenter] postNotificationName:name object:window];
            // Delivery and pending retirement complete before posting returns.
            CHECK(platform.surface->displayLinkStats().canceled == before.canceled + 1);
            CHECK(platform.surface->displayLinkActive());
            CHECK(platform.surface->info().generation == info.generation);
            CHECK(platform.surface->info().width == info.width);
            CHECK(platform.surface->info().height == info.height);

            auto frame = f.scheduler->beginFrame("Contained fullscreen stale demand", 1000, &f.error);
            REQUIRE(frame);
            auto graph = frame->commandBuffer().resourceUsePlan(); REQUIRE(graph);
            f.error.clear();
            CHECK_FALSE(platform.surface->present(frame->commandBuffer(), *stale, &f.error));
            CHECK(f.error == "Display-link drawable belongs to an inactive callback generation");
            CHECK_FALSE(stale->wasPresented());
            frame.reset(); stale.reset();
            CHECK(graph->stats().retired);
            CHECK(f.device->uniqueResourceStats().uncommitted_uses == 0);
            CHECK(f.device->uniqueResourceStats().external_unknown_records == 0);

            // In particular, a will notification remains usable without any
            // matching did/failure notification. There is no suspension latch.
            auto fresh = linkedDrawable(platform, f);
            frame = f.scheduler->beginFrame("Contained fullscreen fresh demand", 1000, &f.error);
            REQUIRE(frame);
            graph = frame->commandBuffer().resourceUsePlan(); REQUIRE(graph);
            auto pass = clearDrawable(f, *frame, *fresh);
            const auto registered = platform.surface->displayLinkStats().registered;
            REQUIRE(platform.surface->present(frame->commandBuffer(), *fresh, &f.error));
            CHECK(fresh->wasPresented());
            CHECK(platform.surface->displayLinkStats().registered == registered + 1);
            f.completed(*frame, graph);
            pass.reset(); frame.reset(); fresh.reset();
            CHECK(f.device->uniqueResourceStats().external_unknown_records == 0);
        }
        CHECK(f.scheduler->stats().submitted == 4);
        CHECK(f.scheduler->stats().completed == 4);
        CHECK(f.scheduler->stats().failed == 0);
        CHECK(f.scheduler->stats().in_flight == 0);
    }
}

TEST_CASE("Fullscreen observation preserves feature-off presentation and isolates other and retired windows",
          "[surface-resource][surface-resource-platform][surface-resource-display-link][surface-resource-fullscreen]")
{
    @autoreleasepool
    {
        using namespace surface_resource;
        Fixture f;
        Platform other(f);
        NSWindow* other_window = (__bridge NSWindow*)SDL_GetPointerProperty(
            SDL_GetWindowProperties(other.window.get()), SDL_PROP_WINDOW_COCOA_WINDOW_POINTER, nullptr);
        REQUIRE(other_window);
        const auto info = other.surface->info();
        for (NSNotificationName name in @[
            NSWindowWillEnterFullScreenNotification, NSWindowDidEnterFullScreenNotification,
            NSWindowWillExitFullScreenNotification, NSWindowDidExitFullScreenNotification])
            [[NSNotificationCenter defaultCenter] postNotificationName:name object:other_window];
        CHECK_FALSE(other.surface->displayLinkActive());
        CHECK(other.surface->hasPresentationDemand());
        CHECK(other.surface->displayLinkStats().callbacks == 0);
        CHECK(other.surface->displayLinkStats().registered == 0);
        CHECK(other.surface->info().generation == info.generation);

        auto ordinary = other.acquire(f);
        auto frame = f.scheduler->beginFrame("Contained fullscreen feature-off presentation", 1000, &f.error);
        REQUIRE(frame);
        auto graph = frame->commandBuffer().resourceUsePlan(); REQUIRE(graph);
        auto pass = clearDrawable(f, *frame, *ordinary);
        REQUIRE(other.surface->present(frame->commandBuffer(), *ordinary, &f.error));
        f.completed(*frame, graph);
        pass.reset(); frame.reset(); ordinary.reset();
        CHECK(other.surface->displayLinkStats().callbacks == 0);
        CHECK(other.surface->displayLinkStats().registered == 0);

        Platform current(f);
        NSWindow* current_window = (__bridge NSWindow*)SDL_GetPointerProperty(
            SDL_GetWindowProperties(current.window.get()), SDL_PROP_WINDOW_COCOA_WINDOW_POINTER, nullptr);
        REQUIRE(current_window);
        REQUIRE(current_window != other_window);
        enableDisplayLink(current, f);
        for (const bool retired : {false, true})
        {
            INFO("notification from retired window=" << retired);
            auto drawable = linkedDrawable(current, f);
            if (retired)
            {
                other.surface.reset();
                other.window.reset();
                // This local strong NSWindow reference permits a deterministic
                // late notification after the old SDL/surface owner has died.
            }
            for (NSNotificationName name in @[
                NSWindowWillEnterFullScreenNotification, NSWindowDidEnterFullScreenNotification,
                NSWindowWillExitFullScreenNotification, NSWindowDidExitFullScreenNotification])
                [[NSNotificationCenter defaultCenter] postNotificationName:name object:other_window];
            CHECK(current.surface->displayLinkActive());
            frame = f.scheduler->beginFrame("Contained fullscreen window isolation", 1000, &f.error);
            REQUIRE(frame);
            graph = frame->commandBuffer().resourceUsePlan(); REQUIRE(graph);
            pass = clearDrawable(f, *frame, *drawable);
            REQUIRE(current.surface->present(frame->commandBuffer(), *drawable, &f.error));
            f.completed(*frame, graph);
            pass.reset(); frame.reset(); drawable.reset();
            CHECK(f.device->uniqueResourceStats().external_unknown_records == 0);
        }
        current.surface.reset();
        for (NSNotificationName name in @[
            NSWindowWillEnterFullScreenNotification, NSWindowDidEnterFullScreenNotification,
            NSWindowWillExitFullScreenNotification, NSWindowDidExitFullScreenNotification])
            [[NSNotificationCenter defaultCenter] postNotificationName:name object:current_window];
        CHECK(f.scheduler->stats().failed == 0);
        CHECK(f.scheduler->stats().in_flight == 0);
    }
}

TEST_CASE("Production UI linked direct and fused transactions preserve one drawable and absent-demand output",
          "[surface-resource][surface-resource-platform][surface-resource-display-link][surface-resource-ui]")
{
    @autoreleasepool
    {
        using namespace surface_resource;
        Fixture f;
        Platform platform(f);
        platform.acquire(f).reset(); // Warm only the ordinary route before enabling the link.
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
        auto fused = ALMetalUIRenderer::createForTexture(*f.device, *f.scheduler, ALMetalPixelFormat::bgra8_unorm, &f.error);
        INFO(f.error); REQUIRE(direct); REQUIRE(fused);
        REQUIRE(direct->draw(batch, &f.error));
        REQUIRE(direct->endFrame(&f.error));
        CHECK(direct->lastFramePresentationRegistered());
        REQUIRE(f.scheduler->waitUntilIdle(2000, &f.error));
        REQUIRE(fused->draw(batch, &f.error));
        REQUIRE(fused->endFrameAndPresent(*platform.surface, &f.error));
        REQUIRE(f.scheduler->waitUntilIdle(2000, &f.error));
        CHECK(f.device->uniqueResourceStats().external_unknown_records == 0);
        enableDisplayLink(platform, f);

        const auto demand = [&]
        {
            const auto until = std::chrono::steady_clock::now() + std::chrono::seconds(3);
            while (std::chrono::steady_clock::now() < until)
            {
                SDL_PumpEvents();
                if (platform.surface->hasPresentationDemand()) return;
                std::this_thread::sleep_for(std::chrono::milliseconds(1));
            }
            SKIP("Actual linked UI display demand unavailable after 3s; window may be occluded");
        };
        const auto observePresentation = [&](const ALMetalDisplayLinkStats& before)
        {
            const auto until = std::chrono::steady_clock::now() + std::chrono::milliseconds(500);
            while (std::chrono::steady_clock::now() < until)
            {
                const auto stats = platform.surface->displayLinkStats();
                if (stats.presented > before.presented || stats.dropped > before.dropped ||
                    stats.deadline_misses > before.deadline_misses) return;
                SDL_PumpEvents();
                platform.surface->hasPresentationDemand();
                std::this_thread::sleep_for(std::chrono::milliseconds(1));
            }
        };

        for (const bool direct_route : {true, false})
        {
            INFO("linked production UI direct=" << direct_route);
            bool actual_presentation = false;
            unsigned registered_frames = 0;
            for (unsigned attempt = 0; attempt < 8 && !actual_presentation; ++attempt)
            {
                demand();
                auto& ui = direct_route ? *direct : *fused;
                const auto before_link = platform.surface->displayLinkStats();
                const auto before_scheduler = f.scheduler->stats();
                const auto before_resources = f.device->uniqueResourceStats();
                const auto before_commits = ALMetalDevice::committedCommandBufferCount();
                f.error.clear();
                REQUIRE(ui.draw(batch, &f.error));
                REQUIRE(ui.hasOpenFrame());
                if (direct_route && f.scheduler->stats().begun > before_scheduler.begun)
                    CHECK(f.device->uniqueResourceStats().external_unknown_records == 1);
                if (!direct_route)
                    CHECK(f.device->uniqueResourceStats().external_unknown_records == 0);
                if (direct_route) REQUIRE(ui.endFrame(&f.error));
                else REQUIRE(ui.endFrameAndPresent(*platform.surface, &f.error));
                CHECK_FALSE(ui.hasOpenFrame());
                REQUIRE(f.scheduler->waitUntilIdle(2000, &f.error));
                const bool registered = ui.lastFramePresentationRegistered();
                const auto after_link = platform.surface->displayLinkStats();
                CHECK(after_link.registered == before_link.registered + (registered ? 1 : 0));
                const auto submitted = f.scheduler->stats().submitted - before_scheduler.submitted;
                CHECK(submitted == (direct_route && !registered ? 0 : 1));
                CHECK(ALMetalDevice::committedCommandBufferCount() == before_commits + submitted);
                // Both warmed owners reuse every viewer backing. Exactly one
                // new external backing belongs to each imported callback
                // drawable, shared by its color and presentation passes.
                CHECK(f.device->uniqueResourceStats().backing_creations ==
                      before_resources.backing_creations + (registered ? 1 : 0));
                CHECK(f.device->uniqueResourceStats().external_unknown_records == 0);
                if (!registered) continue;
                ++registered_frames;
                observePresentation(before_link);
                actual_presentation = platform.surface->displayLinkStats().presented > before_link.presented;
            }
            std::cout << "display_link_ui direct=" << direct_route << " registered=" << registered_frames
                      << " actual_presentation=" << actual_presentation << '\n';
            REQUIRE(registered_frames > 0);
            REQUIRE(actual_presentation);
        }

        // A slow CPU world/UI producer must not leave the private run-loop
        // callback permanently stale. Do not service the link during this
        // deliberate100ms block; final composition must obtain fresh demand.
        bool slow_handoff_presented = false;
        unsigned slow_registered = 0;
        for (unsigned attempt = 0; attempt < 8 && !slow_handoff_presented; ++attempt)
        {
            const auto before_scheduler = f.scheduler->stats();
            const auto before_ui = fused->stats();
            REQUIRE(fused->draw(batch, &f.error));
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
            const auto before_link = platform.surface->displayLinkStats(); // No link service.
            const double handoff_start = CACurrentMediaTime();
            REQUIRE(fused->endFrameAndPresent(*platform.surface, &f.error));
            REQUIRE(f.scheduler->waitUntilIdle(2000, &f.error));
            CHECK(f.scheduler->stats().submitted == before_scheduler.submitted + 1);
            CHECK(fused->stats().frames == before_ui.frames + 1);
            if (!fused->lastFramePresentationRegistered()) continue;
            ++slow_registered;
            const bool fresh_callback = platform.surface->displayLinkStats().callbacks > before_link.callbacks;
            const auto until = std::chrono::steady_clock::now() + std::chrono::milliseconds(500);
            while (std::chrono::steady_clock::now() < until && !slow_handoff_presented)
            {
                const auto stats = platform.surface->displayLinkStats();
                for (const auto& sample : stats.samples)
                {
                    // Scheduling is asynchronous to endFrameAndPresent. The
                    // fresh request and call after this handoff distinguish it
                    // from older samples; its deadline still bounds present.
                    if (!fresh_callback || sample.presented <= 0. ||
                        sample.present_called < handoff_start) continue;
                    slow_handoff_presented = true;
                    CHECK(sample.request != 0);
                    CHECK(sample.deadline > handoff_start);
                    CHECK(sample.present_called < sample.deadline);
                    CHECK(sample.presented >= sample.present_called);
                }
                if (!slow_handoff_presented)
                {
                    SDL_PumpEvents();
                    platform.surface->hasPresentationDemand();
                    std::this_thread::sleep_for(std::chrono::milliseconds(1));
                }
            }
        }
        std::cout << "display_link_ui slow_cpu_block_ms=100 registered=" << slow_registered
                  << " fresh_actual_handoff=" << slow_handoff_presented << '\n';
        REQUIRE(slow_registered > 0);
        REQUIRE(slow_handoff_presented);


        bool completed_without_demand = false;
        unsigned offscreen_callback_races = 0;
        for (unsigned attempt = 0; attempt < 12 && !completed_without_demand; ++attempt)
        {
            REQUIRE(fused->draw(batch, &f.error));
            linkedDrawable(platform, f).reset(); // Consume the currently eligible callback.
            const auto before_link = platform.surface->displayLinkStats();
            const auto before_resources = f.device->uniqueResourceStats();
            const auto before_scheduler = f.scheduler->stats();
            const auto before_ui = fused->stats();
            const auto before_commits = ALMetalDevice::committedCommandBufferCount();
            f.error.clear();
            REQUIRE(fused->endFrameAndPresent(*platform.surface, &f.error));
            REQUIRE(f.scheduler->waitUntilIdle(2000, &f.error));
            CHECK(fused->stats().frames == before_ui.frames + 1);
            CHECK(f.scheduler->stats().submitted == before_scheduler.submitted + 1);
            CHECK(ALMetalDevice::committedCommandBufferCount() == before_commits + 1);
            const auto after_link = platform.surface->displayLinkStats();
            if (fused->lastFramePresentationRegistered())
            {
                // A genuinely newer callback is allowed to supply this frame.
                CHECK(after_link.callbacks > before_link.callbacks);
                ++offscreen_callback_races;
                continue;
            }
            completed_without_demand = true;
            CHECK(after_link.registered == before_link.registered);
            CHECK(f.device->uniqueResourceStats().backing_creations == before_resources.backing_creations);
            CHECK(f.device->uniqueResourceStats().external_unknown_records == 0);
            REQUIRE(fused->outputTexture());
            std::vector<std::uint8_t> pixels(static_cast<std::size_t>(batch.target_width) * batch.target_height * 4);
            REQUIRE(fused->outputTexture()->readback(*f.device, 0, 0, {}, pixels.data(), batch.target_width * 4, &f.error));
            for (std::size_t i = 0; i < pixels.size(); i += 4)
            { CHECK(pixels[i] == 0); CHECK(pixels[i + 1] == 255); CHECK(pixels[i + 2] == 0); CHECK(pixels[i + 3] == 255); }
        }
        INFO("offscreen newer-callback races=" << offscreen_callback_races);
        REQUIRE(completed_without_demand);

        bool skipped_transaction = false;
        unsigned direct_callback_races = 0;
        for (unsigned attempt = 0; attempt < 12 && !skipped_transaction; ++attempt)
        {
            linkedDrawable(platform, f).reset();
            const auto before_link = platform.surface->displayLinkStats();
            const auto before_scheduler = f.scheduler->stats();
            const auto before_ui = direct->stats();
            const auto before_commits = ALMetalDevice::committedCommandBufferCount();
            f.error.clear();
            REQUIRE(direct->draw(batch, &f.error));
            CHECK(f.error.empty());
            REQUIRE(direct->hasOpenFrame());
            if (f.scheduler->stats().begun > before_scheduler.begun)
            {
                CHECK(platform.surface->displayLinkStats().callbacks > before_link.callbacks);
                REQUIRE(direct->endFrame(&f.error));
                REQUIRE(f.scheduler->waitUntilIdle(2000, &f.error));
                ++direct_callback_races;
                continue;
            }
            skipped_transaction = true;
            CHECK(direct->stats().frames == before_ui.frames);
            CHECK(f.device->uniqueResourceStats().external_unknown_records == 0);
            demand(); // A real newer callback arrives between batches.
            CHECK(platform.surface->displayLinkStats().callbacks > before_link.callbacks);
            REQUIRE(direct->draw(batch, &f.error));
            CHECK(f.error.empty());
            CHECK(direct->hasOpenFrame());
            CHECK(f.scheduler->stats().begun == before_scheduler.begun);
            REQUIRE(direct->endFrame(&f.error));
            CHECK_FALSE(direct->hasOpenFrame());
            CHECK_FALSE(direct->lastFramePresentationRegistered());
            CHECK(direct->stats().frames == before_ui.frames);
            CHECK(direct->stats().batches == before_ui.batches);
            CHECK(f.scheduler->stats().submitted == before_scheduler.submitted);
            CHECK(ALMetalDevice::committedCommandBufferCount() == before_commits);
            CHECK(platform.surface->displayLinkStats().registered == before_link.registered);
        }
        INFO("direct newer-callback races=" << direct_callback_races);
        REQUIRE(skipped_transaction);
        CHECK(f.scheduler->stats().failed == 0);
        CHECK(f.scheduler->stats().in_flight == 0);
        CHECK(f.device->uniqueResourceStats().uncommitted_uses == 0);
        CHECK(f.device->uniqueResourceStats().opaque_uncommitted_commands == 0);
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
        CHECK(fused->lastFramePresentationRegistered());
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
             << " current_headroom=" << capabilities.current_headroom
             << " potential_headroom=" << capabilities.potential_headroom);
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
        CHECK(off_thread_capabilities.current_headroom == 1.f);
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
