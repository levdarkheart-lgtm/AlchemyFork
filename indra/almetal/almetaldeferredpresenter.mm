/** Native deferred copy worker. SPDX-License-Identifier: LGPL-2.1-only */
#include "almetaldeferredpresenter.h"
#include "almetalsurface.h"
#include "almetalpipeline.h"
#import <Metal/Metal.h>
#import <QuartzCore/CAMetalLayer.h>
#import <dispatch/dispatch.h>
#import <Foundation/NSThread.h>
#import <Foundation/NSException.h>
#include <array>
#include <cmath>
#include <mutex>
#include <limits>

namespace
{
void failure(std::string* output, const char* text) { if (output) *output = text; }
// Call only while holding the existing State mutex. Native timing endpoints
// are read before that lock; unavailable/non-finite/reversed intervals never
// enter the cumulative sample population.
void recordInterval(std::uint64_t& samples, double& seconds, double start, double end,
                    double* maximum = nullptr) noexcept
{
    if (!std::isfinite(start) || !std::isfinite(end) || start <= 0. || end < start) return;
    const double elapsed = end - start;
    if (!std::isfinite(elapsed)) return;
    ++samples; seconds += elapsed;
    if (maximum && elapsed > *maximum) *maximum = elapsed;
}
// A single lifetime CPU acquisition worker, not a second Metal command queue.
// Descriptor replacements use this same serial execution owner.
dispatch_queue_t copyWorker()
{
    static dispatch_queue_t queue = dispatch_queue_create("Alchemy bounded deferred drawable copies", DISPATCH_QUEUE_SERIAL);
    return queue;
}
}

struct ALMetalDeferredPresenter::State : std::enable_shared_from_this<State>
{
    enum class Phase { free, reserved, producer, ready, copying };
    struct Slot
    {
        Phase phase = Phase::free;
        std::uint64_t serial = 0, epoch = 0, generation = 0;
        bool cancel = false;
        double reserved_at = 0., capture_at = 0., ready_at = 0., half_interval = 0.;
        std::unique_ptr<ALMetalTexture> real;
        std::shared_ptr<const ALMetalRenderTarget> generated;
        ALMetalSurface::PairObserver pair_observer;
        std::function<void(double)> real_observer;
    };
    std::mutex mutex;
    std::array<Slot, 2> slots;
    std::uint64_t next_serial = 1;
    bool stopped = false;
    Stats counters;
    std::unique_ptr<ALMetalDevice> device;
    std::unique_ptr<ALMetalShaderLibrary> library;
    std::unique_ptr<ALMetalRenderPipeline> pipeline;
    std::unique_ptr<ALMetalSamplerState> sampler;
    CAMetalLayer* layer = nil;
    ALMetalSurfaceInfo descriptor;
    Current current;
    Completed completed;
    dispatch_source_t wakeup = nil;
    ~State() { if (wakeup) dispatch_source_cancel(wakeup); }

    void release(unsigned index, std::uint64_t serial) noexcept
    {
        std::shared_ptr<const ALMetalRenderTarget> generated;
        ALMetalSurface::PairObserver pair;
        std::function<void(double)> real;
        {
            std::lock_guard lock(mutex);
            auto& slot = slots[index];
            if (slot.serial != serial || slot.phase == Phase::free) return;
            generated = std::move(slot.generated);
            // libc++ may copy an inline std::function target on move and leave
            // the source callable alive. Swap with known-empty locals so the
            // fixed slot cannot retain an old observer after retirement.
            pair.swap(slot.pair_observer); real.swap(slot.real_observer);
            recordInterval(counters.slot_residence_samples, counters.slot_residence_seconds,
                slot.reserved_at, CACurrentMediaTime());
            slot.reserved_at = slot.capture_at = slot.ready_at = 0.;
            slot.phase = Phase::free;
        }
        // Source leases and callback/native destructors run outside the mutex.
    }
    void abandon(unsigned index, std::uint64_t serial) noexcept
    {
        { std::lock_guard lock(mutex);
          if (slots[index].serial != serial) return;
          slots[index].cancel = true; }
        release(index, serial); // Caller proves its producer was not committed.
    }
    void producerComplete(unsigned index, std::uint64_t serial, id<MTLCommandBuffer> command) noexcept
    {
        const double completed_at = CACurrentMediaTime();
        const bool success = command.status == MTLCommandBufferStatusCompleted;
        const double gpu_start = success ? command.GPUStartTime : 0.;
        const double gpu_end = success ? command.GPUEndTime : 0.;
        bool discard = false;
        {
            std::lock_guard lock(mutex); auto& slot = slots[index];
            if (slot.serial != serial || slot.phase != Phase::producer) return;
            recordInterval(counters.producer_wall_samples, counters.producer_wall_seconds,
                slot.capture_at, completed_at);
            recordInterval(counters.producer_gpu_samples, counters.producer_gpu_seconds,
                gpu_start, gpu_end);
            discard = !success || stopped || slot.cancel;
            if (discard) ++counters.cancelled;
            else { slot.phase = Phase::ready; slot.ready_at = completed_at; }
        }
        if (discard) release(index, serial);
        else dispatch_source_merge_data(wakeup, 1);
    }
    bool valid(unsigned index, std::uint64_t serial)
    {
        std::uint64_t epoch, generation;
        { std::lock_guard lock(mutex); const auto& slot = slots[index];
          if (stopped || slot.serial != serial || slot.cancel) return false;
          if (slot.ready_at > 0. && CACurrentMediaTime() - slot.ready_at > .1)
          { ++counters.stale; ++counters.skipped; return false; }
          epoch = slot.epoch; generation = slot.generation; }
        return current(epoch, generation); // Never call Surface state under our lock.
    }
    bool draw(ALMetalCommandBuffer& command, id<CAMetalDrawable> drawable,
              const ALMetalTexture& source, std::string& error,
              ALMetalResourcePlanning::View& view)
    {
        if (!command.registerExternalBacking((__bridge void*)drawable.texture, view, &error)) return false;
        auto pass = ALMetalRenderPass::createForColorAttachment(*device,
            (__bridge void*)drawable.texture, descriptor.format == ALMetalSurfaceFormat::rgba16_float
                ? ALMetalPixelFormat::rgba16_float : ALMetalPixelFormat::bgra8_unorm, {}, view, &error);
        if (!pass) return false;
        auto encoder = ALMetalRenderEncoder::begin(command, *pass,
            "Alchemy deferred world/UI drawable presentation encoder", &error);
        if (!encoder) return false;
        return encoder->setPipeline(*pipeline, &error) &&
            encoder->setFragmentTexture(0, &source, &error) &&
            encoder->setFragmentSampler(0, sampler.get(), &error) &&
            encoder->setViewport({0,0,double(descriptor.width),double(descriptor.height),0,1}, &error) &&
            encoder->setScissor({0,0,descriptor.width,descriptor.height}, &error) &&
            encoder->setCullMode(ALMetalCullMode::none, &error) &&
            encoder->draw(ALMetalPrimitiveType::triangle, 0, 3, 1, &error) && encoder->end(&error);
    }
    bool compatible(id<CAMetalDrawable> drawable) const
    {
        return drawable && drawable.texture && drawable.texture.device == (__bridge id<MTLDevice>)device->nativeHandle() &&
            drawable.texture.width == descriptor.width && drawable.texture.height == descriptor.height &&
            drawable.texture.pixelFormat == (descriptor.format == ALMetalSurfaceFormat::rgba16_float
                ? MTLPixelFormatRGBA16Float : MTLPixelFormatBGRA8Unorm);
    }
    id<CAMetalDrawable> acquireDrawable(bool generated)
    {
        const double started_at = CACurrentMediaTime();
        @try { return [layer nextDrawable]; }
        @finally
        {
            // Count every native acquisition call, including nil returns and
            // native exceptions. The timed interval excludes this stats lock.
            const double finished_at = CACurrentMediaTime();
            std::lock_guard lock(mutex);
            if (generated)
                recordInterval(counters.generated_acquire_samples, counters.generated_acquire_seconds,
                    started_at, finished_at, &counters.generated_acquire_max_seconds);
            else
                recordInterval(counters.real_acquire_samples, counters.real_acquire_seconds,
                    started_at, finished_at, &counters.real_acquire_max_seconds);
        }
    }
    void copy(unsigned index, std::uint64_t serial) noexcept
    {
        @autoreleasepool
        {
            @try {
            try
            {
                if (!valid(index, serial)) { release(index, serial); return; }
                auto& slot = slots[index]; // Copying slot is immutable until GPU completion.
                id<CAMetalDrawable> generated = nil;
                if (slot.generated) generated = acquireDrawable(true);
                if (!valid(index, serial) || (slot.generated && !compatible(generated)))
                { release(index, serial); return; }
                id<CAMetalDrawable> real = acquireDrawable(false);
                if (!valid(index, serial) || !compatible(real)) { release(index, serial); return; }
                std::string error;
                const double copy_created_at = CACurrentMediaTime();
                auto command = device->makeCommandBuffer("Alchemy deferred interpolation drawable copies", &error);
                if (!command) { release(index, serial); return; }
                auto owner = shared_from_this();
                ALMetalResourcePlanning::View generated_view, real_view;
                if (!command->retainUntilCompletion(owner, &error) ||
                    (generated && !draw(*command, generated, *slot.generated->colorTexture(0), error, generated_view)) ||
                    !draw(*command, real, *slot.real, error, real_view) || !valid(index, serial))
                { command.reset(); release(index, serial); return; }
                std::uint64_t pass = 0;
                if (!command->beginResourcePass(ALMetalResourcePlanning::Pass::present, pass, &error))
                { command.reset(); release(index, serial); return; }
                const bool declared = (!generated || command->useResource(generated_view,
                    ALMetalResourcePlanning::Access::read, &error)) && command->useResource(real_view,
                    ALMetalResourcePlanning::Access::read, &error);
                const bool ended = command->endResourcePass(pass, &error);
                if (!declared || !ended) { command.reset(); release(index, serial); return; }
                // Callback registration is completion metadata, not an encoding escape.
                id<MTLCommandBuffer> native = (__bridge id<MTLCommandBuffer>)command->nativeIdentity();
                std::weak_ptr<State> weak = owner;
                [native addCompletedHandler:^(id<MTLCommandBuffer> value) {
                    @autoreleasepool
                    {
                        auto owner = weak.lock();
                        if (!owner) return;
                        Ready ready;
                        const double completed_at = CACurrentMediaTime();
                        const bool success = value.status == MTLCommandBufferStatusCompleted;
                        bool handoff = false;
                        if (success) {
                            ready.generated = (__bridge void*)generated; ready.real = (__bridge void*)real;
                            ready.completed_at = completed_at; ready.gpu_start = value.GPUStartTime;
                            ready.gpu_end = value.GPUEndTime;
                        }
                        {
                            std::lock_guard lock(owner->mutex); auto& completed_slot = owner->slots[index];
                            if (completed_slot.serial == serial) {
                                // Includes CPU copy encoding and queue residence,
                                // from command creation to its terminal callback.
                                recordInterval(owner->counters.copy_wall_samples, owner->counters.copy_wall_seconds,
                                    copy_created_at, completed_at);
                                ready.epoch = completed_slot.epoch; ready.generation = completed_slot.generation;
                                ready.half_interval = completed_slot.half_interval;
                                ready.pair_observer.swap(completed_slot.pair_observer);
                                ready.real_observer.swap(completed_slot.real_observer);
                                if (success) {
                                    ++owner->counters.copy_completed;
                                    recordInterval(owner->counters.copy_gpu_samples, owner->counters.copy_gpu_seconds,
                                        ready.gpu_start, ready.gpu_end);
                                }
                                else ++owner->counters.cancelled;
                                handoff = success && !owner->stopped && !completed_slot.cancel;
                            }
                        }
                        owner->release(index, serial); // Last source GPU reads have retired.
                        if (handoff && owner->current(ready.epoch, ready.generation))
                        { try { owner->completed(std::move(ready)); } catch (...) {} }
                    }
                }];
                if (!command->commit(&error)) { command.reset(); release(index, serial); return; }
                { std::lock_guard lock(mutex); ++counters.copy_submitted; }
            }
            catch (...) { release(index, serial); }
            } @catch (NSException*) {
                { std::lock_guard lock(mutex); ++counters.cancelled; }
                release(index, serial);
            }
        }
    }
    void drain() noexcept
    {
        // Fixed two slots; no per-frame dispatched block or growing work list.
        for (unsigned attempt = 0; attempt != slots.size(); ++attempt)
        {
            unsigned selected = slots.size(); std::uint64_t serial = 0;
            bool stale = false;
            {
                std::lock_guard lock(mutex);
                if (stopped) return;
                for (unsigned index = 0; index != slots.size(); ++index)
                    if (slots[index].phase == Phase::ready &&
                        (selected == slots.size() || slots[index].serial < serial))
                    { selected = index; serial = slots[index].serial; }
                if (selected == slots.size()) return;
                auto& slot = slots[selected]; slot.phase = Phase::copying;
                const double started_at = CACurrentMediaTime();
                recordInterval(counters.ready_wait_samples, counters.ready_wait_seconds,
                    slot.ready_at, started_at);
                stale = started_at - slot.ready_at > .1;
                if (stale) { ++counters.stale; ++counters.skipped; }
            }
            if (stale) release(selected, serial);
            else copy(selected, serial);
        }
    }
};

ALMetalDeferredPresenter::ALMetalDeferredPresenter(std::shared_ptr<State> state) : mState(std::move(state)) {}
ALMetalDeferredPresenter::~ALMetalDeferredPresenter() { stop(); }
ALMetalDeferredPresenter::Ticket::~Ticket()
{
    if (mState && !mSubmitted)
    {
        const auto status = mProducer ? mProducer->status() : ALMetalCommandStatus::unknown;
        if (status == ALMetalCommandStatus::not_enqueued || status == ALMetalCommandStatus::unknown)
            mState->abandon(mSlot, mSerial);
        else
        {
            // Fail closed if a caller forgot submitted(): a live GPU writer
            // must retire before this fixed texture can be reused.
            std::lock_guard lock(mState->mutex);
            if (mState->slots[mSlot].serial == mSerial) mState->slots[mSlot].cancel = true;
        }
    }
}

std::unique_ptr<ALMetalDeferredPresenter> ALMetalDeferredPresenter::create(
    const ALMetalDevice& original, void* native_layer, const ALMetalSurfaceInfo& descriptor,
    Current current, Completed completed, std::string* error)
{
    if (![NSThread isMainThread] || !native_layer || !current || !completed)
    { failure(error, "Deferred presentation requires the main Surface's native endpoint"); return {}; }
    if (descriptor.format != ALMetalSurfaceFormat::bgra8_unorm && descriptor.format != ALMetalSurfaceFormat::rgba16_float)
    { failure(error, "Deferred presentation supports the existing SDR/EDR surface formats only"); return {}; }
    auto state = std::make_shared<State>();
    state->device = ALMetalDevice::create(error, original.resourcePlanningMode());
    if (!state->device || state->device->nativeHandle() != original.nativeHandle() ||
        state->device->nativeCommandQueue() != original.nativeCommandQueue() ||
        state->device->resourcePlan() != original.resourcePlan())
    { failure(error, "Deferred worker did not retain the canonical Metal execution owner"); return {}; }
    state->layer = (__bridge CAMetalLayer*)native_layer;
    if (!state->layer.allowsNextDrawableTimeout)
    { failure(error, "Deferred acquisition requires the bounded native drawable timeout"); return {}; }
    state->descriptor = descriptor; state->current = std::move(current); state->completed = std::move(completed);
    const auto format = descriptor.format == ALMetalSurfaceFormat::rgba16_float
        ? ALMetalPixelFormat::rgba16_float : ALMetalPixelFormat::bgra8_unorm;
    for (auto& slot : state->slots)
    {
        ALMetalTextureDescriptor texture; texture.width = descriptor.width; texture.height = descriptor.height;
        texture.format = format; texture.storage = ALMetalStorageMode::private_gpu;
        texture.usage = ALMetalTextureUsage::shader_read; texture.label = "Alchemy immutable deferred real UI slot";
        slot.real = ALMetalTexture::create(*state->device, texture, error);
        if (!slot.real) return {};
    }
    state->library = ALMetalShaderLibrary::loadBuiltin(*state->device, error);
    if (!state->library) return {};
    ALMetalRenderPipelineDescriptor pipeline; pipeline.library = state->library.get();
    pipeline.vertex_function = "almetal_resample_vertex"; pipeline.fragment_function = "almetal_present_gl_rows_fragment";
    pipeline.colors[0].format = format; pipeline.label = "Alchemy deferred world/UI drawable presentation pipeline";
    state->pipeline = ALMetalRenderPipeline::create(*state->device, pipeline, error);
    ALMetalSamplerDescriptor sampler; sampler.min_filter = sampler.mag_filter = ALMetalSamplerFilter::nearest;
    sampler.mip_filter = ALMetalSamplerMipFilter::none;
    sampler.address_s = sampler.address_t = sampler.address_r = ALMetalSamplerAddressMode::clamp_to_edge;
    state->sampler = ALMetalSamplerState::create(*state->device, sampler, error);
    if (!state->pipeline || !state->sampler) return {};
    state->wakeup = dispatch_source_create(DISPATCH_SOURCE_TYPE_DATA_ADD, 0, 0, copyWorker());
    if (!state->wakeup) return {};
    std::weak_ptr<State> weak = state;
    dispatch_source_set_event_handler(state->wakeup, ^{ if (auto owner = weak.lock()) owner->drain(); });
    dispatch_activate(state->wakeup);
    return std::unique_ptr<ALMetalDeferredPresenter>(new ALMetalDeferredPresenter(std::move(state)));
}

bool ALMetalDeferredPresenter::hasCapacity() const noexcept
{
    auto owner = mState;
    if (!owner || ![NSThread isMainThread]) return false;
    std::lock_guard lock(owner->mutex);
    if (owner->stopped) return false;
    for (const auto& slot : owner->slots) if (slot.phase == State::Phase::free) return true;
    return false;
}

ALMetalDeferredPresenter::Result ALMetalDeferredPresenter::reserve(Ticket& ticket, std::string* error)
{
    auto owner = mState;
    if (!owner || ![NSThread isMainThread] || ticket.mState)
    { failure(error, "Deferred reservation requires an empty main-owner ticket"); return Result::failed; }
    unsigned selected = owner->slots.size(); std::uint64_t serial;
    {
        std::lock_guard lock(owner->mutex);
        if (owner->stopped) { ++owner->counters.skipped; return Result::skipped; }
        for (unsigned index = 0; index != owner->slots.size(); ++index)
            if (owner->slots[index].phase == State::Phase::free) { selected = index; break; }
        if (selected == owner->slots.size()) { ++owner->counters.skipped; return Result::skipped; }
        auto& slot = owner->slots[selected]; serial = owner->next_serial++;
        slot.serial = serial; slot.cancel = false;
        slot.reserved_at = CACurrentMediaTime(); slot.capture_at = slot.ready_at = 0.;
        slot.phase = State::Phase::reserved;
    }
    ticket.mState = owner; ticket.mSlot = selected; ticket.mSerial = serial;
    return Result::queued;
}

ALMetalDeferredPresenter::Result ALMetalDeferredPresenter::capture(ALMetalCommandBuffer& producer,
    const ALMetalTexture& real_ui, std::shared_ptr<const ALMetalRenderTarget> generated,
    double half_interval, std::uint64_t epoch, std::uint64_t generation,
    ALMetalSurface::PairObserver pair, std::function<void(double)> real, Ticket& ticket, std::string* error)
{
    auto owner = mState;
    if (!owner || ![NSThread isMainThread] || producer.isCommitted() ||
        real_ui.descriptor().width != owner->descriptor.width || real_ui.descriptor().height != owner->descriptor.height)
    { failure(error, "Deferred capture has an incompatible producer/descriptor"); return Result::failed; }
    if (!ticket.mState)
    {
        const auto admitted = reserve(ticket, error);
        if (admitted != Result::queued) return admitted;
    }
    const auto selected = ticket.mSlot;
    const auto serial = ticket.mSerial;
    {
        std::lock_guard lock(owner->mutex);
        if (ticket.mState != owner || ticket.mSubmitted || ticket.mProducer || owner->stopped ||
            selected >= owner->slots.size() || owner->slots[selected].serial != serial ||
            owner->slots[selected].phase != State::Phase::reserved)
        { failure(error, "Deferred capture has a stale or consumed reservation"); return Result::failed; }
        auto& slot = owner->slots[selected];
        // A Bridge reset can change the Surface epoch before any snapshot was
        // written. Bind that current epoch at finalization, not reservation.
        slot.epoch = epoch; slot.generation = generation; slot.half_interval = half_interval;
        slot.capture_at = CACurrentMediaTime();
        slot.generated = std::move(generated);
        slot.pair_observer = std::move(pair); slot.real_observer = std::move(real);
    }
    ticket.mProducer = producer.completionToken();
    auto& slot = owner->slots[selected];
    if (!producer.retainUntilCompletion(owner, error) || !slot.real->copyFrom(producer, real_ui, {}, error)) return Result::failed;
    { std::lock_guard lock(owner->mutex); slot.phase = State::Phase::producer; ++owner->counters.queued; }
    id<MTLCommandBuffer> native = (__bridge id<MTLCommandBuffer>)producer.nativeIdentity();
    // GPU ownership is the command's explicit retainUntilCompletion list,
    // which clears at completion. A retained completion token must not keep
    // this entire descriptor bundle alive through a retained native block.
    std::weak_ptr<State> weak = owner;
    [native addCompletedHandler:^(id<MTLCommandBuffer> value) {
        if (auto owner = weak.lock())
            owner->producerComplete(selected, serial, value);
    }];
    return Result::queued;
}

ALMetalDeferredPresenter::Stats ALMetalDeferredPresenter::stats() const noexcept
{ if (!mState) return {}; std::lock_guard lock(mState->mutex); return mState->counters; }
void ALMetalDeferredPresenter::stop() noexcept
{
    if (!mState) return;
    auto owner = mState;
    std::array<std::uint64_t, 2> release{};
    {
        std::lock_guard lock(owner->mutex); owner->stopped = true;
        for (unsigned index = 0; index != owner->slots.size(); ++index)
        {
            auto& slot = owner->slots[index]; slot.cancel = true;
            if (slot.phase == State::Phase::ready || slot.phase == State::Phase::reserved) release[index] = slot.serial;
        }
    }
    if (owner->wakeup) dispatch_source_cancel(owner->wakeup);
    for (unsigned index = 0; index != release.size(); ++index) if (release[index]) owner->release(index, release[index]);
}

bool ALMetalDeferredPresenter::isIdle() const noexcept
{
    if (!mState) return true;
    std::lock_guard lock(mState->mutex);
    for (const auto& slot : mState->slots) if (slot.phase != State::Phase::free) return false;
    return true;
}
bool ALMetalDeferredPresenter::isStopped() const noexcept
{ if (!mState) return true; std::lock_guard lock(mState->mutex); return mState->stopped; }
