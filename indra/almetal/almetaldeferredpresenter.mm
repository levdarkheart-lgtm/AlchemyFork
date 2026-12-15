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
    enum class Phase { free, reserved, producer, ready, active };
    struct Slot
    {
        Phase phase = Phase::free;
        std::uint64_t serial = 0, epoch = 0, generation = 0;
        bool cancel = false, real_started = false, real_done = false, real_success = false;
        bool generated_started = false, generated_done = false, generated_closed = false;
        unsigned readers = 0;
        double reserved_at = 0., capture_at = 0., ready_at = 0., half_interval = 0.;
        ALMetalRealPresentationSchedule schedule;
        std::unique_ptr<ALMetalTexture> real;
        std::shared_ptr<const ALMetalRenderTarget> generated;
        std::shared_ptr<void> presentation;
        ALMetalSurface::PairObserver pair_observer;
        std::function<void(double)> real_observer;
    };
    struct Job
    {
        unsigned index = 2;
        std::uint64_t serial = 0;
        bool generated = false;
        explicit operator bool() const noexcept { return index < 2; }
    };
    std::mutex mutex;
    std::array<Slot, 2> slots;
    std::uint64_t next_serial = 1;
    bool stopped = false, acquisition_in_flight = false;
    Stats counters;
    std::unique_ptr<ALMetalDevice> device;
    std::unique_ptr<ALMetalShaderLibrary> library;
    std::unique_ptr<ALMetalRenderPipeline> pipeline;
    std::unique_ptr<ALMetalSamplerState> sampler;
    CAMetalLayer* layer = nil;
    ALMetalSurfaceInfo descriptor;
    Current current;
    Completed completed;
    GeneratedCurrent generated_current;
    dispatch_source_t wakeup = nil;
    ~State() { if (wakeup) dispatch_source_cancel(wakeup); }

    Ready metadata(unsigned index, const Slot& slot)
    {
        Ready result;
        result.epoch = slot.epoch; result.generation = slot.generation;
        result.half_interval = slot.half_interval; result.presentation = slot.presentation;
        result.generation_control.mState = shared_from_this();
        result.generation_control.mSlot = index; result.generation_control.mSerial = slot.serial;
        return result;
    }
    void notify(Ready ready) noexcept
    { try { completed(std::move(ready)); } catch (...) {} }
    void release(unsigned index, std::uint64_t serial) noexcept
    {
        Ready retired;
        std::shared_ptr<const ALMetalRenderTarget> generated;
        {
            std::lock_guard lock(mutex);
            auto& slot = slots[index];
            if (slot.serial != serial || slot.phase == Phase::free || slot.phase == Phase::producer || slot.readers ||
                (!slot.cancel && !(slot.real_done && (slot.generated_closed || slot.generated_done)))) return;
            retired = metadata(index, slot); retired.stage = CopyStage::retired;
            retired.success = !slot.cancel; retired.all_reads_retired = true;
            retired.pair_observer.swap(slot.pair_observer); retired.real_observer.swap(slot.real_observer);
            generated = std::move(slot.generated); slot.presentation.reset();
            if (slot.real_done && slot.real_success) ++counters.copy_completed;
            recordInterval(counters.slot_residence_samples, counters.slot_residence_seconds,
                slot.reserved_at, CACurrentMediaTime());
            slot.reserved_at = slot.capture_at = slot.ready_at = 0.;
            slot.phase = Phase::free;
        }
        // Source leases, native/observer destruction and Surface callbacks run unlocked.
        notify(std::move(retired));
    }
    void closeGenerated(unsigned index, std::uint64_t serial, bool selected = false) noexcept
    {
        {
            std::lock_guard lock(mutex); auto& slot = slots[index];
            if (slot.serial != serial || slot.phase == Phase::free) return;
            if (!slot.generated_closed && slot.generated && !selected) ++counters.generated_closed;
            slot.generated_closed = true;
        }
        release(index, serial);
        if (wakeup) dispatch_source_merge_data(wakeup, 1);
    }
    void abandon(unsigned index, std::uint64_t serial) noexcept
    {
        { std::lock_guard lock(mutex);
          if (slots[index].serial != serial) return;
          slots[index].cancel = true;
          if (slots[index].phase == Phase::producer) slots[index].phase = Phase::ready;
        }
        release(index, serial); // Caller proves its producer was not committed.
    }
    void producerComplete(unsigned index, std::uint64_t serial, id<MTLCommandBuffer> command) noexcept
    {
        const double completed_at = CACurrentMediaTime();
        const bool success = command.status == MTLCommandBufferStatusCompleted;
        const double gpu_start = success ? command.GPUStartTime : 0.;
        const double gpu_end = success ? command.GPUEndTime : 0.;
        bool discard;
        {
            std::lock_guard lock(mutex); auto& slot = slots[index];
            if (slot.serial != serial || slot.phase != Phase::producer) return;
            recordInterval(counters.producer_wall_samples, counters.producer_wall_seconds, slot.capture_at, completed_at);
            recordInterval(counters.producer_gpu_samples, counters.producer_gpu_seconds, gpu_start, gpu_end);
            discard = !success || stopped || slot.cancel;
            slot.phase = Phase::ready; slot.ready_at = completed_at;
            if (discard) { slot.cancel = true; ++counters.cancelled; }
        }
        if (discard) release(index, serial);
        else dispatch_source_merge_data(wakeup, 1);
    }
    bool valid(unsigned index, std::uint64_t serial, bool generated)
    {
        std::uint64_t epoch, generation;
        std::shared_ptr<void> presentation;
        {
            std::lock_guard lock(mutex); const auto& slot = slots[index];
            if (stopped || slot.serial != serial || slot.cancel ||
                (generated && (slot.generated_closed || !slot.generated))) return false;
            if (generated && slot.ready_at > 0. && CACurrentMediaTime() - slot.ready_at > .1) return false;
            epoch = slot.epoch; generation = slot.generation; presentation = slot.presentation;
        }
        // Never nest the worker lock with Surface state or its policy query.
        try { return current(epoch, generation) && (!generated || !generated_current || generated_current(presentation)); }
        catch (...) { return false; }
    }
    Job choose(bool assign)
    {
        for (unsigned attempt = 0; attempt != 6; ++attempt)
        {
            Job job;
            {
                std::lock_guard lock(mutex);
                if (stopped) return {};
                for (bool generated : {false, true})
                {
                    for (unsigned index = 0; index != slots.size(); ++index)
                    {
                        const auto& slot = slots[index];
                        const bool eligible = !slot.cancel && (generated
                            ? slot.phase == Phase::active && slot.real_started && slot.generated &&
                              !slot.generated_started && !slot.generated_closed
                            : slot.phase == Phase::ready && !slot.real_started);
                        if (eligible && (!job || slot.serial < job.serial)) job = {index, slot.serial, generated};
                    }
                    if (job) break; // Every ready required real precedes every optional generated.
                }
            }
            if (!job) return {};
            if (!valid(job.index, job.serial, job.generated))
            {
                if (job.generated) closeGenerated(job.index, job.serial);
                else
                {
                    { std::lock_guard lock(mutex); auto& slot = slots[job.index];
                      if (slot.serial == job.serial) { slot.cancel = true; ++counters.cancelled; } }
                    release(job.index, job.serial);
                }
                continue;
            }
            if (!assign) return job;
            {
                std::lock_guard lock(mutex); auto& slot = slots[job.index];
                if (stopped || slot.serial != job.serial || slot.cancel) continue;
                if (job.generated)
                {
                    bool real_waiting = false;
                    for (const auto& candidate : slots)
                        real_waiting |= candidate.phase == Phase::ready && !candidate.real_started && !candidate.cancel;
                    if (real_waiting || slot.generated_closed || slot.generated_started) continue;
                    slot.generated_started = true;
                }
                else
                {
                    if (slot.phase != Phase::ready || slot.real_started) continue;
                    slot.real_started = true; slot.phase = Phase::active;
                    recordInterval(counters.ready_wait_samples, counters.ready_wait_seconds,
                        slot.ready_at, CACurrentMediaTime());
                }
                ++slot.readers; // Covers encoding as well as a submitted GPU reader.
                return job;
            }
        }
        return {};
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
    void finish(Job job, id<CAMetalDrawable> drawable, bool success,
                double created_at, double completed_at, double gpu_start, double gpu_end) noexcept
    {
        Ready ready;
        {
            std::lock_guard lock(mutex); auto& slot = slots[job.index];
            if (slot.serial != job.serial || (job.generated ? slot.generated_done : slot.real_done)) return;
            ready = metadata(job.index, slot);
            ready.stage = job.generated ? CopyStage::generatedCompleted : CopyStage::realCompleted;
            ready.success = success && !stopped && !slot.cancel;
            ready.completed_at = completed_at; ready.gpu_start = gpu_start; ready.gpu_end = gpu_end;
            if (slot.readers) --slot.readers;
            if (job.generated) slot.generated_done = true;
            else
            {
                slot.real_done = true; slot.real_success = success;
                ready.pair_observer.swap(slot.pair_observer); ready.real_observer.swap(slot.real_observer);
                if (!ready.success) { slot.cancel = true; slot.generated_closed = true; }
            }
            ready.all_reads_retired = slot.readers == 0;
            if (success)
            {
                if (job.generated) ++counters.generated_copy_completed; else ++counters.real_copy_completed;
                recordInterval(counters.copy_gpu_samples, counters.copy_gpu_seconds, gpu_start, gpu_end);
            }
            else ++counters.cancelled;
            if (created_at > 0.) recordInterval(counters.copy_wall_samples, counters.copy_wall_seconds, created_at, completed_at);
        }
        bool still_current = false;
        try { still_current = current(ready.epoch, ready.generation); } catch (...) {}
        if (ready.success && !still_current)
        {
            ready.success = false;
            if (!job.generated)
            { std::lock_guard lock(mutex); auto& slot = slots[job.index];
              if (slot.serial == job.serial) { slot.cancel = true; slot.generated_closed = true; } }
        }
        if (success)
        {
            if (job.generated) ready.generated = (__bridge void*)drawable;
            else ready.real = (__bridge void*)drawable;
        }
        notify(std::move(ready));
        release(job.index, job.serial);
        if (wakeup) dispatch_source_merge_data(wakeup, 1);
    }
    void copy(Job job, id<CAMetalDrawable> drawable) noexcept
    {
        bool submitted = false;
        double created_at = 0.;
        @try { try
        {
            std::string error;
            if (!compatible(drawable) || !valid(job.index, job.serial, job.generated))
            { finish(job, drawable, false, 0., CACurrentMediaTime(), 0., 0.); return; }
            const ALMetalTexture* source;
            {
                std::lock_guard lock(mutex); const auto& slot = slots[job.index];
                source = job.generated ? slot.generated->colorTexture(0) : slot.real.get();
            }
            created_at = CACurrentMediaTime();
            auto command = device->makeCommandBuffer(job.generated
                ? "Alchemy deferred generated drawable copy" : "Alchemy deferred required real drawable copy", &error);
            auto owner = shared_from_this();
            ALMetalResourcePlanning::View view;
            if (!command || !command->retainUntilCompletion(owner, &error) || !draw(*command, drawable, *source, error, view))
            { command.reset(); finish(job, drawable, false, created_at, CACurrentMediaTime(), 0., 0.); return; }
            std::uint64_t pass = 0;
            if (!command->beginResourcePass(ALMetalResourcePlanning::Pass::present, pass, &error))
            { command.reset(); finish(job, drawable, false, created_at, CACurrentMediaTime(), 0., 0.); return; }
            const bool declared = command->useResource(view, ALMetalResourcePlanning::Access::read, &error);
            const bool ended = command->endResourcePass(pass, &error);
            if (!declared || !ended || !valid(job.index, job.serial, job.generated))
            { command.reset(); finish(job, drawable, false, created_at, CACurrentMediaTime(), 0., 0.); return; }
            Ready starting;
            { std::lock_guard lock(mutex); starting = metadata(job.index, slots[job.index]); }
            starting.stage = job.generated ? CopyStage::generatedSubmitted : CopyStage::realSubmitted;
            notify(std::move(starting));
            if (!valid(job.index, job.serial, job.generated))
            { command.reset(); finish(job, drawable, false, created_at, CACurrentMediaTime(), 0., 0.); return; }
            id<MTLCommandBuffer> native = (__bridge id<MTLCommandBuffer>)command->nativeIdentity();
            std::weak_ptr<State> weak = owner;
            [native addCompletedHandler:^(id<MTLCommandBuffer> value) {
                @autoreleasepool { if (auto owner = weak.lock())
                {
                    const bool success = value.status == MTLCommandBufferStatusCompleted;
                    owner->finish(job, drawable, success, created_at, CACurrentMediaTime(),
                        success ? value.GPUStartTime : 0., success ? value.GPUEndTime : 0.);
                } }
            }];
            if (!command->commit(&error))
            { command.reset(); finish(job, drawable, false, created_at, CACurrentMediaTime(), 0., 0.); return; }
            submitted = true;
            { std::lock_guard lock(mutex); if (!job.generated) ++counters.copy_submitted;
              if (job.generated) ++counters.generated_copy_submitted; else ++counters.real_copy_submitted; }
        }
        catch (...) { if (!submitted) finish(job, drawable, false, created_at, CACurrentMediaTime(), 0., 0.); }
        } @catch (NSException*) { if (!submitted) finish(job, drawable, false, created_at, CACurrentMediaTime(), 0., 0.); }
    }
    void drain() noexcept
    {
        // Keep the descriptor non-idle until native acquisition and all local
        // drawable/autorelease ownership have left this worker invocation.
        struct AcquisitionGuard
        {
            State& state;
            ~AcquisitionGuard() { std::lock_guard lock(state.mutex); state.acquisition_in_flight = false; }
        } acquisition{*this};
        @autoreleasepool
        {
            // Fixed two slots, each with at most one R and one G copy.
            for (unsigned attempt = 0; attempt != slots.size() * 2; ++attempt)
            {
                if (!choose(false)) return;
                { std::lock_guard lock(mutex); if (stopped) return; acquisition_in_flight = true; }
                const double started_at = CACurrentMediaTime();
                id<CAMetalDrawable> drawable = nil;
                @try { drawable = [layer nextDrawable]; } @catch (NSException*) {}
                const double finished_at = CACurrentMediaTime();
                // No target was promised before this possibly blocking call.
                // A required real arriving during it wins the returned drawable.
                const Job job = choose(true);
                {
                    std::lock_guard lock(mutex);
                    if (!job) recordInterval(counters.unassigned_acquire_samples, counters.unassigned_acquire_seconds, started_at, finished_at);
                    else if (job.generated) recordInterval(counters.generated_acquire_samples, counters.generated_acquire_seconds,
                        started_at, finished_at, &counters.generated_acquire_max_seconds);
                    else recordInterval(counters.real_acquire_samples, counters.real_acquire_seconds,
                        started_at, finished_at, &counters.real_acquire_max_seconds);
                }
                if (job) copy(job, drawable);
            }
        }
    }
};

void ALMetalDeferredPresenter::GenerationControl::close(bool selected) const noexcept
{ if (auto owner = mState.lock()) owner->closeGenerated(mSlot, mSerial, selected); }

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
    Current current, Completed completed, std::string* error, GeneratedCurrent generated_current)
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
    state->generated_current = std::move(generated_current);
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
        slot.real_started = slot.real_done = slot.real_success = slot.generated_started = slot.generated_done = slot.generated_closed = false;
        slot.readers = 0;
        slot.reserved_at = CACurrentMediaTime(); slot.capture_at = slot.ready_at = 0.;
        slot.phase = State::Phase::reserved;
    }
    ticket.mState = owner; ticket.mSlot = selected; ticket.mSerial = serial;
    return Result::queued;
}

ALMetalDeferredPresenter::Result ALMetalDeferredPresenter::capture(ALMetalCommandBuffer& producer,
    const ALMetalTexture& real_ui, std::shared_ptr<const ALMetalRenderTarget> generated,
    double half_interval, std::uint64_t epoch, std::uint64_t generation,
    ALMetalSurface::PairObserver pair, std::function<void(double)> real, Ticket& ticket, std::string* error,
    const ALMetalRealPresentationSchedule& schedule, std::shared_ptr<void> presentation)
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
        slot.generated_closed = !slot.generated;
        slot.schedule = schedule; slot.presentation = std::move(presentation);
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
            if (slot.phase != State::Phase::producer) release[index] = slot.serial;
        }
    }
    if (owner->wakeup) dispatch_source_cancel(owner->wakeup);
    for (unsigned index = 0; index != release.size(); ++index) if (release[index]) owner->release(index, release[index]);
}

bool ALMetalDeferredPresenter::isIdle() const noexcept
{
    if (!mState) return true;
    std::lock_guard lock(mState->mutex);
    if (mState->acquisition_in_flight) return false;
    for (const auto& slot : mState->slots) if (slot.phase != State::Phase::free) return false;
    return true;
}
bool ALMetalDeferredPresenter::isStopped() const noexcept
{ if (!mState) return true; std::lock_guard lock(mState->mutex); return mState->stopped; }
