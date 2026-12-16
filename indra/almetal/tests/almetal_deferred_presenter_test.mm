/** Actual deferred owner/Metal checks; no physical display or pacing claim. */
#include "../almetaldeferredpresenter.h"
#include "../almetalsurface.h"
#include "../almetaldevice.h"
#include "../almetalpipeline.h"
#include "../almetalresource.h"
#import <Foundation/Foundation.h>
#import <CoreFoundation/CoreFoundation.h>
#import <Metal/Metal.h>
#import <QuartzCore/CAMetalLayer.h>
#include <catch2/catch_test_macros.hpp>
#include <array>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstdint>
#include <cstring>
#include <memory>
#include <mutex>
#include <thread>
#include <vector>

namespace deferred_presenter_test
{
using namespace std::chrono_literals;
struct AcquireGate
{
    std::mutex mutex;
    std::condition_variable changed;
    bool block = false, released = false;
    int block_call = -1;
    unsigned calls = 0, main_calls = 0, escaped = 0, returned = 0;
    std::array<bool, 3> blocked_calls{}, released_calls{};
    void releaseCall(unsigned index)
    { { std::lock_guard lock(mutex); released_calls[index] = true; } changed.notify_all(); }
    void release()
    {
        { std::lock_guard lock(mutex); released = true; }
        changed.notify_all();
    }
};
struct Escape
{
    std::shared_ptr<AcquireGate> gate;
    ~Escape() { gate->release(); }
};
template<class Predicate> bool eventually(Predicate predicate)
{
    const auto end = std::chrono::steady_clock::now() + 3s;
    while (!predicate())
    {
        if (std::chrono::steady_clock::now() >= end) return false;
        if ([NSThread isMainThread]) CFRunLoopRunInMode(kCFRunLoopDefaultMode, .001, true);
        else std::this_thread::sleep_for(1ms);
    }
    return true;
}
}

// Acquisition behavior is fake; its textures and all producer/copy commands
// use the real canonical device and enabled typed resource plan.
@interface ALMetalDeferredTestDrawable : NSObject <CAMetalDrawable>
@property(nonatomic, strong) id<MTLTexture> texture;
@property(nonatomic, readonly) CAMetalLayer* layer;
@property(nonatomic) NSUInteger drawableID;
@property(nonatomic) CFTimeInterval presentedTime;
@end
@implementation ALMetalDeferredTestDrawable
- (CAMetalLayer*)layer { return nil; }
- (void)present {}
- (void)presentAtTime:(CFTimeInterval)time { (void)time; }
- (void)presentAfterMinimumDuration:(CFTimeInterval)duration { (void)duration; }
- (void)addPresentedHandler:(MTLDrawablePresentedHandler)handler { (void)handler; }
@end

@interface ALMetalDeferredTestLayer : CAMetalLayer
{
@public
    std::shared_ptr<deferred_presenter_test::AcquireGate> acquisition;
    NSArray<id<CAMetalDrawable>>* results;
}
@end
@implementation ALMetalDeferredTestLayer
- (BOOL)allowsNextDrawableTimeout { return YES; }
- (id<CAMetalDrawable>)nextDrawable
{
    const auto gate = acquisition;
    std::unique_lock lock(gate->mutex);
    const unsigned index = gate->calls++;
    if ([NSThread isMainThread]) ++gate->main_calls;
    gate->changed.notify_all();
    // Every failure path has both an RAII release and an independent timeout:
    // a failed assertion cannot strand the process-lifetime serial worker.
    if (((gate->block && (gate->block_call < 0 || index == unsigned(gate->block_call))) ||
         (index < gate->blocked_calls.size() && gate->blocked_calls[index])) &&
        !gate->changed.wait_for(lock, std::chrono::seconds(3), [&] { return gate->released ||
            (index < gate->released_calls.size() && gate->released_calls[index]); }))
    {
        ++gate->escaped; ++gate->returned;
        return nil;
    }
    ++gate->returned;
    if (index >= results.count) return nil;
    return results[index];
}
@end

namespace deferred_presenter_test
{
constexpr std::uint32_t width = 8, height = 4;
struct Journal
{
    std::mutex mutex;
    unsigned completed = 0;
    bool generated = false;
    unsigned real_completed = 0, generated_completed = 0;
    std::vector<std::uint64_t> real_ids, generated_ids;
    ALMetalDeferredPresenter::GenerationControl control;
    id<MTLSharedEvent> copy_event = nil;
    bool arm_real_gate = false;
    bool early_real = false;
    std::uint32_t real_status = 0;
    bool real_producer_complete = false, real_reads_retired = false;
};
struct Fixture
{
    std::string error;
    std::unique_ptr<ALMetalDevice> device;
    std::unique_ptr<ALMetalDeferredPresenter> presenter;
    std::vector<std::unique_ptr<ALMetalTexture>> outputs;
    ALMetalDeferredTestLayer* layer = nil;
    std::shared_ptr<AcquireGate> gate = std::make_shared<AcquireGate>();
    std::shared_ptr<Journal> journal = std::make_shared<Journal>();
    std::shared_ptr<std::atomic<std::uint64_t>> current_epoch = std::make_shared<std::atomic<std::uint64_t>>(7);
    ALMetalPixelFormat format;

    explicit Fixture(ALMetalPixelFormat selected, bool blocked = false) : format(selected)
    {
        REQUIRE([NSThread isMainThread]);
        device = ALMetalDevice::create(&error, ALMetalResourcePlanMode::enabled);
        INFO(error); REQUIRE(device);
        REQUIRE(device->resourcePlanningMode() == ALMetalResourcePlanMode::enabled);
        gate->block = blocked;
        layer = [[ALMetalDeferredTestLayer alloc] init];
        layer->acquisition = gate;
        NSMutableArray<id<CAMetalDrawable>>* drawables = [NSMutableArray array];
        for (unsigned index = 0; index != 3; ++index)
        {
            auto texture = makeTexture(ALMetalTextureUsage::render_target | ALMetalTextureUsage::shader_read);
            ALMetalDeferredTestDrawable* drawable = [[ALMetalDeferredTestDrawable alloc] init];
            drawable.texture = (__bridge id<MTLTexture>)texture->nativeHandle();
            drawable.drawableID = index + 1;
            [drawables addObject:drawable];
            outputs.push_back(std::move(texture));
        }
        layer->results = [drawables copy];
        ALMetalSurfaceInfo descriptor;
        descriptor.width = width; descriptor.height = height;
        descriptor.generation = 11;
        descriptor.format = format == ALMetalPixelFormat::rgba16_float
            ? ALMetalSurfaceFormat::rgba16_float : ALMetalSurfaceFormat::bgra8_unorm;
        descriptor.maximum_drawable_count = 3;
        const auto epoch = current_epoch;
        const auto events = journal;
        id<MTLCommandQueue> queue = (__bridge id<MTLCommandQueue>)device->nativeCommandQueue();
        presenter = ALMetalDeferredPresenter::create(*device, (__bridge void*)layer, descriptor,
            [epoch](std::uint64_t value, std::uint64_t generation) {
                return value == epoch->load() && generation == 11;
            }, [events, queue](ALMetalDeferredPresenter::Ready ready) {
                using Stage = ALMetalDeferredPresenter::CopyStage;
                id<MTLSharedEvent> gate = nil;
                {
                    std::lock_guard lock(events->mutex);
                    if (ready.stage == Stage::realSubmitted)
                    {
                        events->control = ready.generation_control;
                        if (events->arm_real_gate) { gate = events->copy_event; events->arm_real_gate = false; }
                    }
                    if (ready.success && ready.stage == Stage::realCompleted)
                    {
                        ++events->completed; ++events->real_completed;
                        events->early_real = ready.gpu_readiness_proven;
                        events->real_status = ready.native_command_status;
                        events->real_producer_complete = ready.producer_complete;
                        events->real_reads_retired = ready.all_reads_retired;
                        events->control = ready.generation_control;
                        events->real_ids.push_back([(__bridge id<CAMetalDrawable>)ready.real drawableID]);
                    }
                    if (ready.success && ready.stage == Stage::generatedCompleted)
                    {
                        ++events->generated_completed; events->generated = true;
                        events->generated_ids.push_back([(__bridge id<CAMetalDrawable>)ready.generated drawableID]);
                    }
                }
                if (gate)
                {
                    // Synchronization-only fixture command, inserted before
                    // the observed real copy commits on the canonical queue.
                    id<MTLCommandBuffer> wait = [queue commandBuffer];
                    [wait encodeWaitForEvent:gate value:1]; [wait commit];
                }
            }, &error);
        INFO(error); REQUIRE(presenter);
        CHECK(acquisitions() == 0); // No native drawable before a committed UI producer.
    }
    ~Fixture()
    {
        if (presenter) presenter->stop();
        gate->release();
    }
    std::unique_ptr<ALMetalTexture> makeTexture(ALMetalTextureUsage usage)
    {
        ALMetalTextureDescriptor descriptor;
        descriptor.width = width; descriptor.height = height;
        descriptor.format = format;
        descriptor.storage = ALMetalStorageMode::private_gpu;
        descriptor.usage = usage;
        auto result = ALMetalTexture::create(*device, descriptor, &error);
        INFO(error); REQUIRE(result);
        return result;
    }
    std::vector<std::uint8_t> pattern() const
    {
        const auto component = format == ALMetalPixelFormat::rgba16_float ? 2u : 1u;
        std::vector<std::uint8_t> bytes(width * height * 4 * component);
        for (unsigned y = 0; y != height; ++y)
            for (unsigned x = 0; x != width; ++x)
                for (unsigned c = 0; c != 4; ++c)
                {
                    const auto i = ((y * width + x) * 4 + c) * component;
                    const bool on = c == 3 || ((x + 2 * y + c) % 3 == 0);
                    if (component == 1) bytes[i] = on ? 255 : 0;
                    else
                    {
                        const std::uint16_t half = on ? 0x3c00 : 0;
                        std::memcpy(bytes.data() + i, &half, sizeof(half));
                    }
                }
        return bytes;
    }
    bool completed() const
    {
        std::lock_guard lock(journal->mutex); return journal->completed != 0 && presenter->stats().pending_slots == 0;
    }
    unsigned acquisitions() const
    {
        std::lock_guard lock(gate->mutex); return gate->calls;
    }
    auto producer() { return device->makeCommandBuffer("Deferred presenter fixture producer", &error); }
    void upload(ALMetalCommandBuffer& command, ALMetalTexture& ui, const std::vector<std::uint8_t>& bytes)
    {
        REQUIRE(ui.upload(command, 0, 0, {}, bytes.data(), width * ui.bytesPerPixel(), &error));
    }
};
}

namespace
{
void deferredWait(ALMetalCommandBuffer& command, id<MTLSharedEvent> event, std::string& error)
{
    // Synchronization has no texture/buffer closure, but still uses the audited
    // declared-resource path rather than the identity-only observer accessor.
    std::uint64_t pass = 0;
    REQUIRE(command.beginResourcePass(ALMetalResourcePlanning::Pass::present, pass, &error));
    auto native = (__bridge id<MTLCommandBuffer>)command.nativeHandleForDeclaredResources(); REQUIRE(native);
    [native encodeWaitForEvent:event value:1];
    REQUIRE(command.endResourcePass(pass, &error));
}
}

TEST_CASE("Deferred UI snapshots preserve exact display bytes for SDR and linear HDR",
          "[deferred-presenter]")
{
    @autoreleasepool
    {
        using namespace deferred_presenter_test;
        for (auto format : {ALMetalPixelFormat::bgra8_unorm, ALMetalPixelFormat::rgba16_float})
        for (bool paired : {false, true})
        {
            CAPTURE(static_cast<unsigned>(format), paired);
            Fixture f(format);
            auto ui = f.makeTexture(ALMetalTextureUsage::shader_read);
            const auto pixels = f.pattern();
            auto producer = f.producer(); REQUIRE(producer);
            f.upload(*producer, *ui, pixels);
            std::shared_ptr<const ALMetalRenderTarget> generated;
            if (paired)
            {
                ALMetalRenderTargetDescriptor descriptor;
                descriptor.width = width; descriptor.height = height;
                descriptor.colors[0].format = format;
                descriptor.colors[0].shader_read = true;
                generated = ALMetalRenderTarget::create(*f.device, descriptor, &f.error);
                REQUIRE(generated);
                ALMetalRenderPassConfig config;
                config.colors[0].load = ALMetalLoadAction::clear;
                config.colors[0].store = ALMetalStoreAction::store;
                config.colors[0].clear = {1., 0., 0., 1.};
                auto pass = generated->makeRenderPass(config, &f.error); REQUIRE(pass);
                auto encoder = ALMetalRenderEncoder::begin(*producer, *pass, "Deferred generated fixture", &f.error);
                REQUIRE(encoder); REQUIRE(encoder->end(&f.error));
            }
            std::weak_ptr<const ALMetalRenderTarget> generated_lease = generated;
            ALMetalDeferredPresenter::Ticket ticket;
            REQUIRE(f.presenter->capture(*producer, *ui, generated, paired ? .02 : 0., 7, 11, {}, {}, ticket, &f.error)
                == ALMetalDeferredPresenter::Result::queued);
            REQUIRE(producer->commit(&f.error)); ticket.submitted();
            // Destroy the caller's wrapper immediately: the producer snapshot
            // and worker must not borrow this C++ texture beyond capture.
            ui.reset(); generated.reset();
            REQUIRE(eventually([&] { return f.completed(); }));
            CHECK(f.presenter->stats().copy_submitted == 1);
            CHECK(f.presenter->stats().copy_completed == 1);
            CHECK(f.presenter->stats().real_copy_submitted == 1);
            CHECK(f.presenter->stats().real_copy_completed == 1);
            CHECK(f.presenter->stats().generated_copy_submitted == (paired ? 1u : 0u));
            CHECK(f.presenter->stats().generated_copy_completed == (paired ? 1u : 0u));
            const auto timing = f.presenter->stats();
            CHECK(timing.producer_wall_samples == 1);
            CHECK(timing.ready_wait_samples == 1);
            CHECK(timing.producer_generated_copies == 0);
            CHECK(timing.producer_real_copies == 0);
            CHECK(timing.copy_wall_samples == (paired ? 2u : 1u));
            CHECK(timing.slot_residence_samples == 1);
            CHECK(timing.producer_wall_seconds >= 0.);
            CHECK(timing.copy_wall_seconds >= 0.);
            // Native timestamp availability is not a completion/cadence oracle.
            CHECK(timing.producer_gpu_samples <= timing.producer_wall_samples);
            CHECK(timing.copy_gpu_samples <= timing.copy_wall_samples);
            std::vector<std::uint8_t> read(pixels.size());
            const auto real_index = 0u;
            REQUIRE(f.outputs[real_index]->readback(*f.device, 0, 0, {}, read.data(),
                width * f.outputs[real_index]->bytesPerPixel(), &f.error));
            const auto stride = width * f.outputs[real_index]->bytesPerPixel();
            for (unsigned y = 0; y != height; ++y)
                CHECK(std::memcmp(read.data() + y * stride,
                    pixels.data() + (height - 1 - y) * stride, stride) == 0);
            if (paired)
            {
                REQUIRE(f.outputs[1]->readback(*f.device, 0, 0, {}, read.data(), stride, &f.error));
                const std::array<std::uint8_t, 4> red_bgra{0, 0, 255, 255};
                const std::array<std::uint16_t, 4> red_hdr{0x3c00, 0, 0, 0x3c00};
                const auto* expected = format == ALMetalPixelFormat::rgba16_float
                    ? reinterpret_cast<const std::uint8_t*>(red_hdr.data()) : red_bgra.data();
                const auto pixel_size = f.outputs[1]->bytesPerPixel();
                for (std::size_t offset = 0; offset != read.size(); offset += pixel_size)
                    CHECK(std::memcmp(read.data() + offset, expected, pixel_size) == 0);
                CHECK(generated_lease.expired());
                { std::lock_guard lock(f.journal->mutex); CHECK(f.journal->generated); }
            }
            { std::lock_guard lock(f.gate->mutex); CHECK(f.gate->main_calls == 0); CHECK(f.gate->escaped == 0); }
        }
    }
}

TEST_CASE("Two deferred slots bound admission and stop never joins a blocked acquisition",
          "[deferred-presenter]")
{
    @autoreleasepool
    {
        using namespace deferred_presenter_test;
        Fixture f(ALMetalPixelFormat::bgra8_unorm, true);
        Escape escape{f.gate};
        CHECK(f.acquisitions() == 0); CHECK(f.presenter->isIdle()); CHECK_FALSE(f.presenter->isStopped());
        auto ui = f.makeTexture(ALMetalTextureUsage::shader_read);
        auto first = f.producer(); REQUIRE(first); f.upload(*first, *ui, f.pattern());
        ALMetalDeferredPresenter::Ticket one, two, three;
        REQUIRE(f.presenter->capture(*first, *ui, {}, 0., 7, 11, {}, {}, one, &f.error)
            == ALMetalDeferredPresenter::Result::queued);
        REQUIRE(first->commit(&f.error)); one.submitted();
        REQUIRE(eventually([&] { return f.acquisitions() == 1; }));
        CHECK_FALSE(f.presenter->isIdle());
        auto second = f.producer(); REQUIRE(second);
        REQUIRE(f.presenter->capture(*second, *ui, {}, 0., 7, 11, {}, {}, two, &f.error)
            == ALMetalDeferredPresenter::Result::queued);
        REQUIRE(second->commit(&f.error)); two.submitted();
        auto third = f.producer(); REQUIRE(third);
        const auto start = std::chrono::steady_clock::now();
        CHECK(f.presenter->capture(*third, *ui, {}, 0., 7, 11, {}, {}, three, &f.error)
            == ALMetalDeferredPresenter::Result::skipped);
        CHECK(std::chrono::steady_clock::now() - start < 1s);
        CHECK(f.acquisitions() == 1);
        const auto stop = std::chrono::steady_clock::now();
        f.presenter->stop();
        CHECK(std::chrono::steady_clock::now() - stop < 1s);
        CHECK(f.presenter->isStopped());
        CHECK_FALSE(f.presenter->isIdle()); // Native acquisition still owns its slot.
        { std::lock_guard lock(f.gate->mutex); CHECK_FALSE(f.gate->released); CHECK(f.gate->main_calls == 0); }
        escape.gate->release();
        REQUIRE(eventually([&] { std::lock_guard lock(f.gate->mutex); return f.gate->returned == 1; }));
        REQUIRE(eventually([&] { return f.presenter->isIdle(); }));
        CHECK(f.presenter->isStopped());
        CHECK(f.presenter->stats().copy_submitted == 0);
        CHECK_FALSE(f.completed());
    }
}

TEST_CASE("Display reservations bound optional work before a producer exists",
          "[deferred-presenter]")
{
    @autoreleasepool
    {
        using namespace deferred_presenter_test;
        Fixture f(ALMetalPixelFormat::bgra8_unorm);
        REQUIRE(f.presenter->hasCapacity());
        {
            ALMetalDeferredPresenter::Ticket one;
            REQUIRE(f.presenter->reserve(one, &f.error) == ALMetalDeferredPresenter::Result::queued);
            CHECK(f.presenter->hasCapacity());
            CHECK(f.presenter->stats().pending_slots != 0);
            {
                ALMetalDeferredPresenter::Ticket two, three;
                REQUIRE(f.presenter->reserve(two, &f.error) == ALMetalDeferredPresenter::Result::queued);
                CHECK_FALSE(f.presenter->hasCapacity());
                CHECK(f.presenter->reserve(three, &f.error) == ALMetalDeferredPresenter::Result::skipped);
                CHECK(f.presenter->stats().queued == 0); // Nothing encoded or committed.
                CHECK(f.presenter->stats().skipped == 1);
                CHECK(f.presenter->stats().copy_submitted == 0);
                // A Surface can hide after reservation and skip finalization
                // while its unrelated UI producer commits. Acknowledgement
                // cannot turn the unused reservation into a live GPU writer.
                two.submitted();
            }
            CHECK(f.presenter->hasCapacity()); // Unencoded reservations retire immediately.
            auto ui = f.makeTexture(ALMetalTextureUsage::shader_read);
            auto producer = f.producer(); REQUIRE(producer);
            f.upload(*producer, *ui, f.pattern());
            // Finalization binds the current epoch; no producer/token existed
            // when the reservation was made. It must consume this same slot.
            REQUIRE(f.presenter->capture(*producer, *ui, {}, 0., 7, 11, {}, {}, one, &f.error)
                == ALMetalDeferredPresenter::Result::queued);
            CHECK(f.presenter->stats().queued == 1);
            CHECK(f.presenter->capture(*producer, *ui, {}, 0., 7, 11, {}, {}, one, &f.error)
                == ALMetalDeferredPresenter::Result::failed); // No double-finalization.
            REQUIRE(producer->commit(&f.error)); one.submitted();
            REQUIRE(eventually([&] { return f.completed(); }));
            REQUIRE(eventually([&] { return f.presenter->stats().pending_slots == 0; }));
        }
        CHECK(f.presenter->hasCapacity());
        {
            ALMetalDeferredPresenter::Ticket reserved;
            REQUIRE(f.presenter->reserve(reserved, &f.error) == ALMetalDeferredPresenter::Result::queued);
            f.presenter->stop();
            CHECK(f.presenter->stats().pending_slots == 0);
            CHECK_FALSE(f.presenter->hasCapacity());
        }
        CHECK(f.presenter->stats().pending_slots == 0);
    }
}

TEST_CASE("Abandoned producers return deferred slot and generated lease without acquisition",
          "[deferred-presenter]")
{
    @autoreleasepool
    {
        using namespace deferred_presenter_test;
        Fixture f(ALMetalPixelFormat::bgra8_unorm);
        auto ui = f.makeTexture(ALMetalTextureUsage::shader_read);
        ALMetalRenderTargetDescriptor target;
        target.width = width; target.height = height;
        target.colors[0].format = ALMetalPixelFormat::bgra8_unorm;
        std::shared_ptr<const ALMetalRenderTarget> generated = ALMetalRenderTarget::create(*f.device, target, &f.error);
        REQUIRE(generated); std::weak_ptr<const ALMetalRenderTarget> lease = generated;
        auto destructions = std::make_shared<std::atomic<unsigned>>(0);
        {
            ALMetalDeferredPresenter::Ticket ticket;
            auto producer = f.producer(); REQUIRE(producer);
            f.upload(*producer, *ui, f.pattern());
            auto observer_owner = std::shared_ptr<int>(new int(42), [destructions](int* value) {
                delete value; ++*destructions;
            });
            REQUIRE(f.presenter->capture(*producer, *ui, generated, .02, 7, 11,
                [observer_owner](const ALMetalSurfacePairEvent&) {}, {}, ticket, &f.error)
                == ALMetalDeferredPresenter::Result::queued);
            observer_owner.reset();
            generated.reset(); CHECK_FALSE(lease.expired());
            producer.reset(); // No commit, so no native completion can release it.
        }
        CHECK(lease.expired()); CHECK(destructions->load() == 1); CHECK(f.presenter->stats().copy_submitted == 0);
        // Repeating abandonment must not exhaust the fixed two slots.
        for (unsigned i = 0; i != 3; ++i)
        {
            ALMetalDeferredPresenter::Ticket ticket;
            auto producer = f.producer(); REQUIRE(producer);
            CHECK(f.presenter->capture(*producer, *ui, {}, 0., 7, 11, {}, {}, ticket, &f.error)
                == ALMetalDeferredPresenter::Result::queued);
        }
        CHECK(f.presenter->stats().copy_submitted == 0); CHECK_FALSE(f.completed());
    }
}

TEST_CASE("Actual producer commit survives a missing ticket acknowledgement and late epoch cancellation",
          "[deferred-presenter]")
{
    @autoreleasepool
    {
        using namespace deferred_presenter_test;
        for (bool stop_while_producing : {false, true})
        {
        CAPTURE(stop_while_producing);
        Fixture f(ALMetalPixelFormat::bgra8_unorm, true); Escape escape{f.gate};
        auto ui = f.makeTexture(ALMetalTextureUsage::shader_read);
        ALMetalRenderTargetDescriptor target;
        target.width = width; target.height = height;
        target.colors[0].format = ALMetalPixelFormat::bgra8_unorm;
        std::shared_ptr<const ALMetalRenderTarget> generated = ALMetalRenderTarget::create(*f.device, target, &f.error);
        REQUIRE(generated); std::weak_ptr<const ALMetalRenderTarget> lease = generated;
        id<MTLSharedEvent> event = [(__bridge id<MTLDevice>)f.device->nativeHandle() newSharedEvent];
        REQUIRE(event);
        struct Signal { id<MTLSharedEvent> event; ~Signal() { event.signaledValue = 1; } } signal{event};
        std::shared_ptr<const ALMetalCommandCompletion> completion;
        {
            ALMetalDeferredPresenter::Ticket ticket;
            auto producer = f.producer(); REQUIRE(producer);
            deferredWait(*producer, event, f.error);
            f.upload(*producer, *ui, f.pattern());
            auto generated_pass = generated->makeRenderPass({}, &f.error); REQUIRE(generated_pass);
            auto generated_encoder = ALMetalRenderEncoder::begin(*producer, *generated_pass, "Defined cancelled generated input", &f.error);
            REQUIRE(generated_encoder); REQUIRE(generated_encoder->end(&f.error));
            REQUIRE(f.presenter->capture(*producer, *ui, generated, .02, 7, 11, {}, {}, ticket, &f.error)
                == ALMetalDeferredPresenter::Result::queued);
            completion = producer->completionToken(); REQUIRE(completion);
            REQUIRE(producer->commit(&f.error));
            if (!stop_while_producing) ticket.submitted();
            generated.reset();
            // The epoch-only control acknowledges commit. The stop control
            // deliberately omits acknowledgement: actual command state must
            // still protect the GPU-incomplete writer at Ticket destruction.
        }
        CHECK_FALSE(lease.expired());
        CHECK_FALSE(f.presenter->isIdle());
        f.current_epoch->store(8);
        if (stop_while_producing)
        {
            f.presenter->stop();
            CHECK(f.presenter->isStopped());
            CHECK_FALSE(f.presenter->isIdle()); // The GPU producer has not retired.
        }
        CHECK_FALSE(f.presenter->copiesAwaitingCommit()); // Hard epoch/stop cancels the admission promise.
        escape.gate->release(); event.signaledValue = 1;
        REQUIRE(completion->waitUntilCompleted(&f.error));
        REQUIRE(eventually([&] { return lease.expired(); }));
        REQUIRE(eventually([&] { return f.presenter->stats().pending_slots == 0; }));
        CHECK(f.presenter->stats().copy_submitted == 0); CHECK_FALSE(f.completed());
        f.presenter->stop(); f.presenter->stop();
        CHECK(f.presenter->isStopped()); CHECK(f.presenter->isIdle());
        CHECK(lease.expired());
        }
    }
}

namespace
{
std::shared_ptr<const ALMetalRenderTarget> deferredGenerated(deferred_presenter_test::Fixture& f,
    ALMetalCommandBuffer& producer)
{
    ALMetalRenderTargetDescriptor descriptor;
    descriptor.width = deferred_presenter_test::width; descriptor.height = deferred_presenter_test::height;
    descriptor.colors[0].format = f.format; descriptor.colors[0].shader_read = true;
    auto result = std::shared_ptr<const ALMetalRenderTarget>(ALMetalRenderTarget::create(*f.device, descriptor, &f.error));
    REQUIRE(result);
    auto pass = result->makeRenderPass({}, &f.error); REQUIRE(pass);
    auto encoder = ALMetalRenderEncoder::begin(producer, *pass, "Real-first optional generated fixture", &f.error);
    REQUIRE(encoder); REQUIRE(encoder->end(&f.error));
    return result;
}
}


TEST_CASE("Late real copy commits before a future world while optional acquisition remains blocked",
          "[deferred-presenter][deferred-copy-order]")
{
    @autoreleasepool
    {
        using namespace deferred_presenter_test;
        for (auto format : {ALMetalPixelFormat::bgra8_unorm, ALMetalPixelFormat::rgba16_float})
        {
            CAPTURE(unsigned(format));
            Fixture f(format, true); Escape escape{f.gate};
            { std::lock_guard lock(f.gate->mutex); f.gate->block_call = 0; f.gate->blocked_calls[1] = true; }
            auto ui = f.makeTexture(ALMetalTextureUsage::shader_read);
            const auto pixels = f.pattern();
            auto initialize = f.producer(); REQUIRE(initialize);
            f.upload(*initialize, *f.outputs[0], std::vector<std::uint8_t>(pixels.size(), 0));
            REQUIRE(initialize->commit(&f.error)); REQUIRE(initialize->waitUntilCompleted(&f.error));
            REQUIRE(f.layer->results[0].texture == (__bridge id<MTLTexture>)f.outputs[0]->nativeHandle());
            auto producer = f.producer(); REQUIRE(producer);
            id<MTLSharedEvent> gpu = [(__bridge id<MTLDevice>)f.device->nativeHandle() newSharedEvent]; REQUIRE(gpu);
            struct Signal { id<MTLSharedEvent> event; ~Signal() { event.signaledValue = 1; } } signal{gpu};
            deferredWait(*producer, gpu, f.error); f.upload(*producer, *ui, pixels);
            ALMetalDeferredPresenter::Ticket ticket;
            REQUIRE(f.presenter->prepareReal(*producer, *ui, ticket, &f.error) == ALMetalDeferredPresenter::Result::queued);
            auto generated = deferredGenerated(f, *producer); std::weak_ptr<const ALMetalRenderTarget> lease = generated;
            REQUIRE(f.presenter->capture(*producer, *ui, generated, .01, 7, 11, {}, {}, ticket, &f.error)
                == ALMetalDeferredPresenter::Result::queued);
            // Mutate the caller's UI after capture. The late R must read its
            // immutable snapshot rather than this overwritten texture.
            f.upload(*producer, *ui, std::vector<std::uint8_t>(pixels.size(), 0));
            auto graph = producer->resourceUsePlan(); REQUIRE(graph); CHECK_FALSE(graph->stats().opaque);
            REQUIRE(producer->commit(&f.error)); ticket.submitted(); generated.reset(); ui.reset();
            REQUIRE(eventually([&] { return f.acquisitions() == 1; }));
            CHECK(f.presenter->copiesAwaitingCommit()); // Future-world permission is denied, without a wait.
            CHECK(f.presenter->stats().copy_submitted == 0);
            CHECK(f.presenter->stats().producer_wall_samples == 0); CHECK_FALSE(lease.expired());
            f.gate->releaseCall(0);
            REQUIRE(eventually([&] { return f.presenter->stats().real_copy_submitted == 1 && f.acquisitions() == 2; }));
            CHECK(f.presenter->copiesAwaitingCommit()); // G has not committed or closed.
            CHECK(f.presenter->stats().real_copy_completed == 0); // Producer is still GPU-gated.
            ALMetalDeferredPresenter::GenerationControl control;
            { std::lock_guard lock(f.journal->mutex); control = f.journal->control; }
            control.close(); // Surface's fixed decision closes G even during its generic acquisition.
            CHECK_FALSE(f.presenter->copiesAwaitingCommit());
            CHECK(f.presenter->acquisitionInFlight()); CHECK_FALSE(lease.expired());
            auto future = f.producer(); REQUIRE(future);
            auto observed_by_future = f.makeTexture(ALMetalTextureUsage::shader_read);
            REQUIRE(observed_by_future->copyFrom(*future, *f.outputs[0], {}, &f.error));
            id<MTLSharedEvent> future_done = [(__bridge id<MTLDevice>)f.device->nativeHandle() newSharedEvent]; REQUIRE(future_done);
            REQUIRE(future->signalSharedEvent((__bridge void*)future_done, 1, &f.error));
            REQUIRE(future->commit(&f.error)); // R-copy CPU commitment precedes this actual native commit.
            CHECK(future_done.signaledValue == 0);
            gpu.signaledValue = 1; REQUIRE(future->waitUntilCompleted(&f.error));
            REQUIRE(eventually([&] { return f.completed() && lease.expired(); }));
            CHECK(f.presenter->stats().real_copy_completed == 1);
            CHECK(f.presenter->stats().generated_copy_submitted == 0);
            CHECK(f.presenter->stats().copy_submitted == 1); CHECK(f.presenter->stats().copy_completed == 1);
            std::vector<std::uint8_t> read(pixels.size()); const auto stride = width * f.outputs[0]->bytesPerPixel();
            REQUIRE(observed_by_future->readback(*f.device, 0, 0, {}, read.data(), stride, &f.error));
            // B read the actual R drawable in its own GPU command. A late R
            // commit behind B would leave this snapshot at the defined zero.
            for (unsigned y = 0; y != height; ++y)
                CHECK(std::memcmp(read.data() + y * stride, pixels.data() + (height - 1 - y) * stride, stride) == 0);
            f.presenter->stop(); CHECK_FALSE(f.presenter->copiesAwaitingCommit());
            escape.gate->release(); REQUIRE(eventually([&] { return f.presenter->isIdle(); }));
            CHECK(f.presenter->stats().generated_copy_submitted == 0); // Late acquisition cannot resurrect G behind B.
            { std::lock_guard lock(f.gate->mutex); CHECK(f.gate->escaped == 0); CHECK(f.gate->main_calls == 0); }
        }
    }
}

TEST_CASE("Prepared late-copy reservations reject foreign producers and abandon without acquisition",
          "[deferred-presenter][deferred-copy-order]")
{
    @autoreleasepool
    {
        using namespace deferred_presenter_test;
        Fixture f(ALMetalPixelFormat::bgra8_unorm);
        {
            auto ui = f.makeTexture(ALMetalTextureUsage::shader_read);
            auto producer = f.producer(); REQUIRE(producer); f.upload(*producer, *ui, f.pattern());
            ALMetalDeferredPresenter::Ticket ticket;
            REQUIRE(f.presenter->prepareReal(*producer, *ui, ticket, &f.error) == ALMetalDeferredPresenter::Result::queued);
            auto foreign = f.producer(); REQUIRE(foreign);
            CHECK(f.presenter->capture(*foreign, *ui, {}, 0., 7, 11, {}, {}, ticket, &f.error)
                == ALMetalDeferredPresenter::Result::failed);
            CHECK_FALSE(f.presenter->copiesAwaitingCommit()); CHECK(f.acquisitions() == 0);
        }
        CHECK(f.presenter->stats().pending_slots == 0); CHECK(f.presenter->hasCapacity());
        f.presenter->stop(); CHECK(f.presenter->isIdle());
    }
}

TEST_CASE("Unfinalized producer acknowledgement retains the writer but never promises a display copy",
          "[deferred-presenter][deferred-copy-order]")
{
    @autoreleasepool
    {
        using namespace deferred_presenter_test;
        Fixture f(ALMetalPixelFormat::bgra8_unorm);
        id<MTLSharedEvent> gpu = [(__bridge id<MTLDevice>)f.device->nativeHandle() newSharedEvent]; REQUIRE(gpu);
        struct Signal { id<MTLSharedEvent> event; ~Signal() { event.signaledValue = 1; } } signal{gpu};
        std::shared_ptr<const ALMetalCommandCompletion> completion;
        {
            auto ui = f.makeTexture(ALMetalTextureUsage::shader_read);
            auto producer = f.producer(); REQUIRE(producer); deferredWait(*producer, gpu, f.error);
            f.upload(*producer, *ui, f.pattern()); ALMetalDeferredPresenter::Ticket ticket;
            REQUIRE(f.presenter->prepareReal(*producer, *ui, ticket, &f.error) == ALMetalDeferredPresenter::Result::queued);
            completion = producer->completionToken(); REQUIRE(completion);
            REQUIRE(producer->commit(&f.error)); ticket.submitted(); // No capture/finalization occurred.
        }
        CHECK(f.presenter->stats().pending_slots == 1); CHECK_FALSE(f.presenter->copiesAwaitingCommit());
        CHECK(f.acquisitions() == 0); CHECK_FALSE(completion->isComplete());
        gpu.signaledValue = 1; REQUIRE(completion->waitUntilCompleted(&f.error));
        REQUIRE(eventually([&] { return f.presenter->isIdle(); }));
        CHECK(f.presenter->stats().copy_submitted == 0); CHECK(f.presenter->hasCapacity());
    }
}
