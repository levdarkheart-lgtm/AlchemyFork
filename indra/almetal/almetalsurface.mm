/**
 * @file almetalsurface.mm
 * @brief SDL-window Cocoa overlay and CAMetalLayer drawable lifecycle.
 *
 * $LicenseInfo:firstyear=2026&license=viewerlgpl$
 * Alchemy Viewer Source Code
 * Copyright (C) 2026, Alchemy Viewer Project
 * $/LicenseInfo$
 */

#include "almetalsurface.h"
#include "almetaldiagnostictelemetry.h"
#include "almetalpacingbaseline.h"
#include <bit>
#include "almetalpairedpresentationpolicy.h"
#include "almetalsurfacecallback.h"
#include "almetalsurfacehandoff.h"
#include "almetalpipeline.h"
#include "almetalpresentedfps.h"

#import <dispatch/dispatch.h>

#import <AppKit/AppKit.h>
#import <Metal/Metal.h>
#import <QuartzCore/CAMetalLayer.h>
#import <QuartzCore/CATransaction.h>

#include <SDL3/SDL.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <limits>
#include <mutex>
#include <new>
#include <utility>

// The product keeps SDL responsible for window/input lifecycle while this
// non-interactive Cocoa child view owns the sole drawable CAMetalLayer. Using
// the explicit view keeps layer format, opacity, drawable count and resize
// semantics under the native renderer without asking SDL to create a second
// graphics backend.
@interface ALMetalOverlayView : NSView
@end

@implementation ALMetalOverlayView

+ (Class)layerClass
{
    return [CAMetalLayer class];
}

- (BOOL)wantsUpdateLayer
{
    return YES;
}

- (CALayer*)makeBackingLayer
{
    return [CAMetalLayer layer];
}

- (NSView*)hitTest:(NSPoint)point
{
    return nil;
}

@end

namespace D = ALMetalDiagnosticTelemetry;
namespace
{
    std::atomic<std::uint64_t> next_pacing_layer{1};
    void setError(std::string* destination, const std::string& message)
    {
        if (destination)
        {
            *destination = message;
        }
    }

    bool requireMainThread(std::string* error)
    {
        if ([NSThread isMainThread])
        {
            return true;
        }
        setError(error, "SDL Metal surface mutation must run on the main thread");
        return false;
    }

    MTLPixelFormat pixelFormat(ALMetalSurfaceFormat format)
    {
        switch (format)
        {
            case ALMetalSurfaceFormat::bgra8_unorm:      return MTLPixelFormatBGRA8Unorm;
            case ALMetalSurfaceFormat::bgra8_unorm_srgb: return MTLPixelFormatBGRA8Unorm_sRGB;
            case ALMetalSurfaceFormat::bgr10_xr:         return MTLPixelFormatBGR10_XR;
            case ALMetalSurfaceFormat::rgba16_float:     return MTLPixelFormatRGBA16Float;
        }
        return MTLPixelFormatInvalid;
    }

    CGColorSpaceRef createColorSpace(bool extended_dynamic_range)
    {
        if (extended_dynamic_range)
        {
            // Scene and authored UI RGB use sRGB primaries. Core Animation
            // performs the display-profile conversion; do not relabel them P3.
            return CGColorSpaceCreateWithName(kCGColorSpaceExtendedLinearSRGB);
        }
        return CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
    }

    struct PairedPresentationOwner;
    struct PairedPresentationState
    {
        // Immutable after state creation; callback lifetime is owned by state.
        std::shared_ptr<ALMetalPresentedFPS> fps;
        std::mutex mutex;
        std::atomic<unsigned> pending{0};
        bool alive = true;
        std::uint64_t epoch = 1, generation = 0, next_pair = 1;
        std::string cancellation_reason = "surface generation changed";
        ALMetalPresentationVisibility visibility;
        ALMetalPairedPresentationPolicy timeline;
        double last_issued_real_deadline = 0.;
        ALMetalPairedPresentationPolicy::IssuedState real_first_issued;
        std::array<std::weak_ptr<PairedPresentationOwner>, 2> active;
        struct OptionalWatch { std::weak_ptr<PairedPresentationOwner> owner; std::uint64_t pair_id = 0; };
        std::array<OptionalWatch, 2> optional;
        ALMetalSurfaceCallbacks::MainOwnerHandoff<PairedPresentationOwner, 2> ready;
        dispatch_source_t wakeup = nil, decision_timer = nil;
        bool draining = false; // Main-owner only; native calls can reenter.
        ~PairedPresentationState()
        { if (wakeup) dispatch_source_cancel(wakeup); if (decision_timer) dispatch_source_cancel(decision_timer); }
    };

    struct PairedPresentationOwner
    {
        std::shared_ptr<PairedPresentationState> state;
        std::shared_ptr<const void> consumers;
        std::shared_ptr<const ALMetalCommandCompletion> producer_completion;
        ALMetalSurface::PairObserver observer;
        std::function<void(double)> real_observer;
        unsigned expected_mask = 3;
        bool generated_expected = false;
        bool deferred = false, bound = false, selection_closed = false, real_copy_complete = false, handoff_published = false;
        ALMetalRealPresentationSchedule schedule;
        ALMetalDeferredPresenter::GenerationControl generation_control;
        std::mutex event_mutex;
        ALMetalSurfacePairEvent event;
        std::uint64_t epoch = 0, pair_id = 0;
        double half_interval = 0.;
        std::atomic<unsigned> presented_mask{0};
        std::atomic<bool> retired{false}, real_credit_retired{false}, positive_real{false};
        std::atomic<bool> real_observer_finished{false};
        std::atomic<bool> gpu_complete{false};
        std::atomic<bool> issue_finished{false};
        // Main-owner handoff backing. Clear these before callbacks are installed:
        // a drawable -> presented block -> pair -> drawable cycle is forbidden.
        id<CAMetalDrawable> generated_native = nil, real_native = nil;
        bool reserved = false;

        void observe(const ALMetalSurfacePairEvent& value) const noexcept
        { try { if (observer) observer(value); } catch (...) {} }
        bool creditRetired() const noexcept
        { return deferred ? real_credit_retired.load(std::memory_order_acquire) : retired.load(std::memory_order_acquire); }
        void retireRealCredit() noexcept
        {
            if (reserved && !real_credit_retired.exchange(true, std::memory_order_acq_rel))
                state->pending.fetch_sub(1, std::memory_order_acq_rel);
        }
        void releaseOptionalWatch() noexcept
        {
            std::lock_guard lock(state->mutex);
            for (auto& watch : state->optional)
                if (watch.pair_id == pair_id) { watch.owner.reset(); watch.pair_id = 0; }
        }
        bool retire() noexcept
        {
            if (!reserved || retired.exchange(true, std::memory_order_acq_rel)) return false;
            consumers.reset();
            // A concurrent G/timeout cannot return R credit while its terminal
            // observer is still retiring the Bridge's bounded required watch.
            if (!deferred || !(presented_mask.load(std::memory_order_acquire) & 2u) ||
                real_observer_finished.load(std::memory_order_acquire)) retireRealCredit();
            if (deferred) releaseOptionalWatch();
            generation_control.close();
            return true;
        }
        void retireUnobserved(double now) noexcept
        {
            if (retired.load(std::memory_order_acquire) ||
                !gpu_complete.load(std::memory_order_acquire) ||
                presented_mask.load(std::memory_order_acquire) == expected_mask) return;
            try
            {
                ALMetalSurfacePairEvent value;
                { std::lock_guard lock(event_mutex); value = event; }
                if (!ALMetalPairedPresentationPolicy::unobservedRetirementDue(now,
                    value.real_deadline, gpu_complete.load(std::memory_order_acquire),
                    presented_mask.load(std::memory_order_acquire) == expected_mask) || !retire()) return;
                {
                    std::lock_guard lock(state->mutex);
                    value.old_epoch = !state->alive || state->epoch != epoch ||
                        state->generation != value.surface_generation;
                }
                value.observed_mask = presented_mask.load(std::memory_order_acquire);
                if (value.observed_mask == expected_mask) return;
                const bool optional_only = deferred && expected_mask == 3 && (value.observed_mask & 2u) &&
                    positive_real.load(std::memory_order_acquire);
                value.kind = optional_only ? ALMetalSurfacePairEventKind::optionalExpired : ALMetalSurfacePairEventKind::cancelled;
                value.reason = optional_only ? "generated presentation callback unobserved after successful real presentation"
                    : "GPU-complete pair retired after presentation callback timeout; display outcome unknown";
                observe(value);
            }
            catch (...) {}
        }
        void presented(bool generated, double time) noexcept
        {
            const unsigned bit = generated ? 1u : 2u;
            unsigned prior;
            {
                std::lock_guard lock(event_mutex);
                prior = presented_mask.load(std::memory_order_relaxed);
                if (prior & bit) return;
                // Publish the positive fact before the terminal bit. A timer
                // acquiring R must never classify successful R as missing.
                if (!generated && std::isfinite(time) && time > 0.) positive_real.store(true, std::memory_order_relaxed);
                presented_mask.store(prior | bit, std::memory_order_release);
            }
            // Reuse the required callback after its existing exactly-once
            // guard. The collector performs only fixed atomic publication.
            if (state->fps) state->fps->observe(time);
            if (generated) releaseOptionalWatch();
            try
            {
                ALMetalSurfacePairEvent value;
                { std::lock_guard lock(event_mutex); value = event; }
                {
                    std::lock_guard lock(state->mutex);
                    value.old_epoch = !state->alive || state->epoch != epoch ||
                        state->generation != value.surface_generation;
                }
                value.kind = generated ? ALMetalSurfacePairEventKind::generatedPresented
                                       : ALMetalSurfacePairEventKind::realPresented;
                value.presented_time = time; value.observed_mask = prior | bit;
                if (!std::isfinite(time) || time <= 0.)
                    value.reason = "drawable was skipped or not presented; cause unknown";
                observe(value);
            }
            catch (...) {}
            if (!generated && real_observer) { try { real_observer(time); } catch (...) {} }
            // Bridge must retire its required-real watch synchronously before
            // a new Surface admission can consume this returned credit.
            if (deferred && !generated)
            {
                real_observer_finished.store(true, std::memory_order_release);
                retireRealCredit();
            }
            if ((prior | bit) == expected_mask) retire();
        }
        ~PairedPresentationOwner()
        {
            if (reserved && !retired.load(std::memory_order_acquire))
            {
                try
                {
                    auto value = event;
                    value.observed_mask = presented_mask.load(std::memory_order_acquire);
                    const bool optional_only = deferred && expected_mask == 3 && (value.observed_mask & 2u) &&
                        positive_real.load(std::memory_order_acquire);
                    value.kind = optional_only ? ALMetalSurfacePairEventKind::optionalExpired : ALMetalSurfacePairEventKind::cancelled;
                    value.reason = optional_only ? "generated drawable retired without its callback after successful real presentation"
                        : "paired command abandoned before presentation retirement";
                    observe(value);
                }
                catch (...) {}
            }
            retire();
            if (deferred) releaseOptionalWatch();
        }
    };

    using PairOwners = std::array<std::shared_ptr<PairedPresentationOwner>, 2>;

    PairOwners activePairs(const std::shared_ptr<PairedPresentationState>& state)
    {
        PairOwners active;
        { std::lock_guard lock(state->mutex);
          for (std::size_t index = 0; index != active.size(); ++index)
              active[index] = state->active[index].lock(); }
        return active;
    }

    std::array<std::shared_ptr<PairedPresentationOwner>, 4> observedPairs(
        const std::shared_ptr<PairedPresentationState>& state)
    {
        std::array<std::shared_ptr<PairedPresentationOwner>, 4> result;
        {
            std::lock_guard lock(state->mutex);
            for (unsigned index = 0; index != 2; ++index)
            { result[index] = state->active[index].lock(); result[index + 2] = state->optional[index].owner.lock(); }
        }
        for (unsigned index = 0; index != result.size(); ++index)
            for (unsigned prior = 0; prior != index; ++prior)
                if (result[index] == result[prior]) { result[index].reset(); break; }
        return result;
    }

    void cancelReadyPair(const std::shared_ptr<PairedPresentationOwner>& pair,
                         const char* reason,
                         ALMetalSurfacePairEventKind kind = ALMetalSurfacePairEventKind::cancelled) noexcept
    {
        try
        {
            auto value = ALMetalSurfaceCallbacks::prepareThenIssue(
                pair->state->mutex, pair->event_mutex, [&] {
                    auto event = pair->event;
                    event.old_epoch = !pair->state->alive || pair->state->epoch != pair->epoch ||
                        pair->state->generation != event.surface_generation;
                    event.kind = kind;
                    event.reason = kind == ALMetalSurfacePairEventKind::cancelled &&
                        event.old_epoch && !pair->state->cancellation_reason.empty()
                        ? pair->state->cancellation_reason : reason;
                    pair->event = event;
                    return event;
                }, [](auto event) { return event; });
            pair->issue_finished.store(true, std::memory_order_release);
            pair->observe(value);
        }
        catch (...) {}
        pair->retire();
        pair->state->ready.notifyProgress();
    }

    void invalidatePresentationState(const std::shared_ptr<PairedPresentationState>& state,
        std::uint64_t generation, const char* reason, bool stop = false) noexcept
    {
        {
            std::lock_guard lock(state->mutex);
            // Main-owner layer mutation and native issue are serialized by their
            // thread, never by holding this mutex across a Core Animation call.
            ++state->epoch; state->generation = generation;
            if (stop) state->alive = false;
            try { state->cancellation_reason = reason ? reason : "paired presentation cancelled"; }
            catch (...) { state->cancellation_reason.clear(); }
            state->timeline.reset();
            // Irreversible native requests survive cancellation; content proof does not.
            state->real_first_issued.content_epoch = state->real_first_issued.source_frame = 0;
        }
        auto active = observedPairs(state);
        auto queued = stop ? state->ready.stop() : state->ready.take();
        if (stop && state->wakeup) dispatch_source_cancel(state->wakeup);
        if (stop && state->decision_timer) dispatch_source_cancel(state->decision_timer);
        // Destructors and observers run outside the mutation lock. Queued
        // owners are a subset of active; deduplicate before notifying them.
        for (const auto& pair : queued)
            if (pair && !pair->retired.load(std::memory_order_acquire))
                cancelReadyPair(pair, reason ? reason : "paired presentation cancelled");
        for (const auto& pair : active)
            if (pair && pair->bound && pair->gpu_complete.load(std::memory_order_acquire) &&
                !pair->retired.load(std::memory_order_acquire))
            {
                if (pair->deferred) cancelReadyPair(pair, reason ? reason : "paired presentation cancelled");
                else
                {
                    pair->issue_finished.store(true, std::memory_order_release);
                    pair->retire(); // Preserve legacy issued-pair invalidation.
                }
            }
        state->ready.notifyProgress();
    }

    void issueReadyPair(const std::shared_ptr<PairedPresentationOwner>& pair) noexcept
    {
        if (![NSThread isMainThread]) return;
        try
        {
            struct Prepared
            {
                ALMetalSurfacePairEvent event;
                bool accepted = false;
                id<CAMetalDrawable> generated = nil, real = nil;
            };
            ALMetalSurfaceCallbacks::prepareThenIssue(pair->state->mutex, pair->event_mutex,
                [&] {
                    Prepared result{pair->event};
                    auto& event = result.event;
                    auto& state = *pair->state;
                    const double now = CACurrentMediaTime();
                    event.visibility = state.visibility;
                    event.visibility_age_seconds = event.visibility.sampled_host_time > 0.
                        ? std::max(0., now - event.visibility.sampled_host_time)
                        : std::numeric_limits<double>::infinity();
                    if (!state.alive || state.epoch != pair->epoch || state.generation != event.surface_generation ||
                        pair->retired.load(std::memory_order_acquire))
                    {
                        event.old_epoch = true;
                        event.reason = state.cancellation_reason.empty()
                            ? "surface presentation epoch changed" : state.cancellation_reason;
                    }
                    else if (!event.visibility.known || !event.visibility.visible)
                        event.reason = event.visibility.reason.empty() ? "window visibility is unknown" : event.visibility.reason;
                    else if (event.visibility_age_seconds > .5)
                        event.reason = "main-thread window visibility snapshot is stale";
                    else
                    {
                        if (pair->deferred)
                        {
                            ALMetalPairedPresentationPolicy::RealFirstDeadlines deadlines;
                            auto issued = state.real_first_issued;
                            issued.last_native_deadline = std::max(issued.last_native_deadline, state.last_issued_real_deadline);
                            unsigned watch_index = state.optional.size();
                            for (unsigned index = 0; index != state.optional.size(); ++index)
                                if (state.optional[index].owner.expired()) { watch_index = index; break; }
                            const bool planned = ALMetalPairedPresentationPolicy::planCopyReady(now, pair->event.gpu_completion_time, pair->schedule,
                                issued, pair->generated_native != nil && watch_index < state.optional.size(), pair->half_interval, deadlines);
                            pair->expected_mask = planned && deadlines.generated_selected ? 3u : 2u;
                            if (pair->expected_mask == 3) state.optional[watch_index] = {pair, pair->pair_id};
                            if (!planned)
                            {
                                const bool superseded = pair->schedule.current_source_frame &&
                                    pair->schedule.current_source_frame < issued.source_frame;
                                if (superseded) event.kind = ALMetalSurfacePairEventKind::skipped;
                                event.reason = superseded ? "required real superseded by newer irreversibly issued content"
                                    : "real-first host deadline or content order rejected the real";
                            }
                            else
                            {
                                event.request_time = now;
                                event.requested_real_deadline = deadlines.requested_real;
                                event.generated_deadline = deadlines.generated;
                                event.real_deadline = deadlines.real;
                                event.real_lateness = deadlines.real_lateness;
                                result.accepted = true;
                            }
                        }
                        else
                        {
                            ALMetalPairedPresentationPolicy::Deadlines deadlines;
                            state.timeline.previous_real_deadline = std::max(
                                state.timeline.previous_real_deadline, state.last_issued_real_deadline);
                            const bool planned = pair->expected_mask == 2
                                ? (deadlines.real = std::max(now + ALMetalPairedPresentationPolicy::scheduling_lead,
                                    state.last_issued_real_deadline + ALMetalPairedPresentationPolicy::scheduling_lead),
                                   deadlines.real - now <= ALMetalPairedPresentationPolicy::maximum_future_lead)
                                : state.timeline.plan(now, pair->half_interval, deadlines);
                            if (!planned)
                                event.reason = "paired host-deadline policy rejected the interval or future horizon";
                            else
                            {
                                event.request_time = now;
                                event.generated_deadline = deadlines.generated;
                                event.real_deadline = deadlines.real;
                                // Conservatively reserve the finite real tail before
                                // issue, including a partial native issue/exception.
                                state.last_issued_real_deadline = deadlines.real;
                                result.accepted = true;
                            }
                        }
                    }
                    if (pair->deferred) pair->selection_closed = true;
                    event.expected_mask = pair->expected_mask;
                    // Transfer native ownership under the selection lock. All
                    // destructors and irreversible calls run in the unlocked arm.
                    result.generated = pair->generated_native; result.real = pair->real_native;
                    pair->generated_native = nil; pair->real_native = nil;
                    pair->event = event;
                    return result;
                }, [&](Prepared prepared) {
                    auto& event = prepared.event;
                    bool accepted = false;
                    // No application mutex survives prepareThenIssue. These
                    // strong locals outlive issue without forming a callback cycle.
                    id<CAMetalDrawable> generated = pair->expected_mask == 3 ? prepared.generated : nil;
                    id<CAMetalDrawable> real = prepared.real;
                    if (pair->deferred) pair->generation_control.close(pair->expected_mask == 3);
                    const auto current = [&] {
                        std::lock_guard lock(pair->state->mutex);
                        return pair->state->alive && pair->state->epoch == pair->epoch &&
                            pair->state->generation == event.surface_generation &&
                            !pair->retired.load(std::memory_order_acquire);
                    };
                    if (prepared.accepted && real && (generated || pair->expected_mask == 2))
                    {
                        @try
                        {
                            if (generated) [generated addPresentedHandler:ALMetalSurfaceCallbacks::makePresentedHandler(pair,true)];
                            [real addPresentedHandler:ALMetalSurfaceCallbacks::makePresentedHandler(pair,false)];
                            // Layer mutation is main-owner-only. Recheck after
                            // any native reentry before each irreversible request.
                            if (current())
                            {
                                if (generated)
                                {
                                    if (pair->deferred)
                                    {
                                        std::lock_guard lock(pair->state->mutex);
                                        pair->state->last_issued_real_deadline = std::max(
                                            pair->state->last_issued_real_deadline, event.generated_deadline);
                                    }
                                    [generated presentAtTime:event.generated_deadline];
                                    if (pair->deferred)
                                    {
                                        std::lock_guard lock(pair->state->mutex);
                                        pair->state->real_first_issued.last_native_deadline = std::max(
                                            pair->state->real_first_issued.last_native_deadline, event.generated_deadline);
                                    }
                                }
                                if (current())
                                {
                                    if (pair->deferred)
                                    {
                                        std::lock_guard lock(pair->state->mutex);
                                        pair->state->last_issued_real_deadline = std::max(
                                            pair->state->last_issued_real_deadline, event.real_deadline);
                                    }
                                    [real presentAtTime:event.real_deadline];
                                    if (pair->deferred)
                                    {
                                        std::lock_guard lock(pair->state->mutex);
                                        auto& issued = pair->state->real_first_issued;
                                        issued.last_native_deadline = std::max(issued.last_native_deadline, event.real_deadline);
                                        if (pair->state->alive && pair->state->epoch == pair->epoch &&
                                            pair->state->generation == event.surface_generation)
                                        {
                                            if (pair->schedule.current_source_frame)
                                            {
                                                issued.content_epoch = pair->schedule.content_epoch;
                                                issued.source_frame = std::max(issued.source_frame, pair->schedule.current_source_frame);
                                            }
                                            else issued.content_epoch = 0; // Unknown real breaks G proof, retaining the ordering barrier.
                                        }
                                    }
                                    accepted = true;
                                }
                            }
                            if (!accepted)
                            {
                                event.old_epoch = true;
                                event.reason = "surface epoch changed during native paired issue";
                            }
                        }
                        @catch (NSException*) { event.reason = "native paired presentation raised an exception"; }
                    }
                    else if (prepared.accepted) event.reason = "paired native drawables were unavailable at main-owner issue";
                    event.kind = accepted ? ALMetalSurfacePairEventKind::scheduled :
                        event.kind == ALMetalSurfacePairEventKind::skipped ? ALMetalSurfacePairEventKind::skipped : ALMetalSurfacePairEventKind::cancelled;
                    { std::lock_guard lock(pair->event_mutex); pair->event = event; }
                    pair->issue_finished.store(true, std::memory_order_release);
                    pair->observe(event);
                    if (!accepted) pair->retire();
                });
        }
        catch (...) { pair->issue_finished.store(true, std::memory_order_release); pair->retire(); }
    }

    void pumpReadyPairs(const std::shared_ptr<PairedPresentationState>& state) noexcept
    {
        if (![NSThread isMainThread] || state->draining) return;
        state->draining = true;
        struct Guard { PairedPresentationState& state; ~Guard() { state.draining = false; } } guard{*state};
        auto ready = state->ready.take();
        if (ready[0] && ready[1] && ready[0]->event.pair_id > ready[1]->event.pair_id) std::swap(ready[0], ready[1]);
        double earliest = 0.;
        for (const auto& pair : ready) if (pair)
        {
            bool wait = false; double decision = 0.;
            const double now = CACurrentMediaTime();
            {
                std::scoped_lock lock(state->mutex, pair->event_mutex);
                if (pair->deferred && pair->generated_expected && !pair->generated_native && !pair->selection_closed &&
                    state->alive && state->epoch == pair->epoch && state->generation == pair->event.surface_generation &&
                    !pair->retired.load(std::memory_order_acquire))
                {
                    auto issued = state->real_first_issued;
                    issued.last_native_deadline = std::max(issued.last_native_deadline, state->last_issued_real_deadline);
                    ALMetalPairedPresentationPolicy::RealFirstDeadlines candidate;
                    decision = ALMetalPairedPresentationPolicy::copyReadyDecisionTime(pair->event.gpu_completion_time, pair->half_interval);
                    wait = decision > now && ALMetalPairedPresentationPolicy::planCopyReady(now, pair->event.gpu_completion_time, pair->schedule,
                        issued, true, pair->half_interval, candidate) && candidate.generated_selected;
                }
            }
            if (wait)
            {
                if (!state->ready.publish(pair)) cancelReadyPair(pair, "bounded generated-decision handoff stopped or full");
                else earliest = earliest == 0. ? decision : std::min(earliest, decision);
            }
            else issueReadyPair(pair);
        }
        if (state->decision_timer)
        {
            const auto deadline = earliest > 0. ? dispatch_time(DISPATCH_TIME_NOW,
                static_cast<std::int64_t>(std::max(0., earliest - CACurrentMediaTime()) * NSEC_PER_SEC)) : DISPATCH_TIME_FOREVER;
            dispatch_source_set_timer(state->decision_timer, deadline, DISPATCH_TIME_FOREVER, 0);
        }
    }

    std::shared_ptr<PairedPresentationState> createPairedState(std::uint64_t generation,
        const std::shared_ptr<ALMetalPresentedFPS>& fps)
    {
        auto state = std::make_shared<PairedPresentationState>();
        state->fps = fps;
        state->generation = generation;
        state->wakeup = dispatch_source_create(DISPATCH_SOURCE_TYPE_DATA_ADD, 0, 0, dispatch_get_main_queue());
        state->decision_timer = dispatch_source_create(DISPATCH_SOURCE_TYPE_TIMER, 0, 0, dispatch_get_main_queue());
        if (!state->wakeup || !state->decision_timer) return {};
        dispatch_source_set_timer(state->decision_timer, DISPATCH_TIME_FOREVER, DISPATCH_TIME_FOREVER, 0);
        // One coalescing source, created once; no per-frame async block or
        // unbounded queue. A weak capture avoids state -> source -> state cycles.
        std::weak_ptr<PairedPresentationState> weak = state;
        dispatch_source_set_event_handler(state->wakeup, ^{
            if (auto owner = weak.lock()) pumpReadyPairs(owner);
        });
        dispatch_source_set_event_handler(state->decision_timer, ^{ if (auto owner = weak.lock()) pumpReadyPairs(owner); });
        dispatch_activate(state->decision_timer);
        dispatch_activate(state->wakeup);
        return state;
    }

    void completePresentationPair(const std::shared_ptr<PairedPresentationOwner>& pair,
                                  id<MTLCommandBuffer> command) noexcept
    {
        try
        {
            // Native command queries and the completion-to-main handoff never
            // hold either Surface mutex across a native API or main-thread wait.
            const double completion_time = CACurrentMediaTime();
            const auto status = command.status;
            const auto error = command.error.code;
            const double start = command.GPUStartTime, end = command.GPUEndTime;
            const bool producer_succeeded = !pair->producer_completion ||
                pair->producer_completion->status() == ALMetalCommandStatus::completed;
            pair->producer_completion.reset(); // Its terminal status is now latched locally.
            {
                std::lock_guard lock(pair->event_mutex);
                pair->event.gpu_completion_time = completion_time;
                pair->event.native_command_status = static_cast<std::uint32_t>(status);
                pair->event.native_error_code = error;
                pair->event.gpu_start_time = start; pair->event.gpu_end_time = end;
            }
            // Both display copies are finished. Source textures and their
            // generation admission credit have no remaining GPU consumer;
            // scheduled display dwell only needs the native drawables and
            // lightweight observer. Publish completion after this reset so
            // main cancellation/retirement cannot reset the shared_ptr too.
            pair->consumers.reset();
            pair->gpu_complete.store(true, std::memory_order_release);
            if (status != MTLCommandBufferStatusCompleted)
            {
                cancelReadyPair(pair, "paired UI/copy command did not complete successfully",
                                ALMetalSurfacePairEventKind::gpuFailed);
                return;
            }
            if (!producer_succeeded)
            {
                cancelReadyPair(pair, "interpolation producer was not successfully complete at display-copy retirement",
                                ALMetalSurfacePairEventKind::gpuFailed);
                return;
            }
            bool current;
            {
                std::lock_guard lock(pair->state->mutex);
                current = pair->state->alive && pair->state->epoch == pair->epoch &&
                    pair->state->generation == pair->event.surface_generation;
            }
            if (!current) { cancelReadyPair(pair, "surface epoch changed before completion handoff"); return; }
            if (!pair->state->ready.publish(pair))
            { cancelReadyPair(pair, "bounded main-owner presentation handoff is stopped or full"); return; }
            dispatch_source_merge_data(pair->state->wakeup, 1);
            // Return now: FrameScheduler's later completed handler must be free
            // to retire the frame slot even before the main-owner drain runs.
        }
        catch (...) {
            pair->issue_finished.store(true, std::memory_order_release);
            pair->retire(); pair->state->ready.notifyProgress();
        }
    }

    void acceptDeferredCopy(const std::shared_ptr<PairedPresentationState>& state,
                            ALMetalDeferredPresenter::Ready ready)
    {
        auto pair = std::static_pointer_cast<PairedPresentationOwner>(ready.presentation);
        if (!pair) return;
        using Stage = ALMetalDeferredPresenter::CopyStage;
        if (ready.stage == Stage::realSubmitted || ready.stage == Stage::generatedSubmitted)
        {
            pair->gpu_complete.store(false, std::memory_order_release);
            return;
        }
        if (ready.all_reads_retired) pair->gpu_complete.store(true, std::memory_order_release);
        if (ready.stage == Stage::producerCompleted)
        {
            {
                std::lock_guard lock(pair->event_mutex);
                pair->event.producer_complete = true;
                pair->event.native_command_status = ready.native_command_status;
                pair->event.native_error_code = ready.native_error_code;
            }
            if (!ready.success) cancelReadyPair(pair, "original UI producer failed after deferred GPU readiness",
                ALMetalSurfacePairEventKind::gpuFailed);
            return;
        }
        if (ready.stage == Stage::retired)
        {
            bool real_complete;
            { std::lock_guard lock(pair->event_mutex); real_complete = pair->real_copy_complete; }
            if (!real_complete && !pair->retired.load(std::memory_order_acquire))
            {
                bool old_epoch;
                { std::lock_guard lock(state->mutex); old_epoch = !state->alive || state->epoch != pair->epoch ||
                    state->generation != pair->event.surface_generation; }
                // No R copy/presentation existed. The explicit hard epoch
                // invalidation already owns notification and recovery.
                if (old_epoch) pair->retire();
                else cancelReadyPair(pair, "deferred real producer/copy was cancelled before readiness");
            }
            return;
        }
        id<CAMetalDrawable> real = (__bridge id<CAMetalDrawable>)ready.real;
        id<CAMetalDrawable> generated = (__bridge id<CAMetalDrawable>)ready.generated;
        const auto drawable_id = ready.stage == Stage::realCompleted
            ? (real ? real.drawableID : 0) : (generated ? generated.drawableID : 0);
        bool publish = false, attached = false, current = false;
        {
            std::scoped_lock lock(state->mutex, pair->event_mutex);
            current = state->alive && state->epoch == pair->epoch && state->generation == ready.generation &&
                !pair->retired.load(std::memory_order_acquire);
            if (ready.stage == Stage::generatedCompleted)
            {
                if (ready.success && current && !pair->selection_closed && !pair->generated_native)
                {
                    pair->generated_native = generated; pair->event.generated_drawable_id = drawable_id;
                    attached = generated != nil;
                }
            }
            else if (ready.success && current && !pair->real_copy_complete)
            {
                pair->real_native = real; pair->event.real_drawable_id = drawable_id;
                pair->event.gpu_completion_time = ready.completed_at;
                pair->event.gpu_start_time = ready.gpu_start; pair->event.gpu_end_time = ready.gpu_end;
                pair->event.native_command_status = ready.native_command_status;
                pair->event.native_error_code = ready.native_error_code;
                pair->event.gpu_readiness_proven = ready.gpu_readiness_proven;
                pair->event.producer_complete = ready.producer_complete;
                pair->generation_control = ready.generation_control;
                pair->real_copy_complete = true;
                if (!pair->handoff_published) { pair->handoff_published = true; publish = true; }
            }
        }
        // Optional failure/late completion must never cancel a valid real.
        if (ready.stage == Stage::generatedCompleted)
        {
            if (attached) dispatch_source_merge_data(state->wakeup, 1);
            return;
        }
        if (!current) { cancelReadyPair(pair, "surface epoch changed before real completion handoff"); return; }
        if (!ready.success) { cancelReadyPair(pair, "deferred real drawable copy did not complete successfully",
            ALMetalSurfacePairEventKind::gpuFailed); return; }
        if (publish && !state->ready.publish(pair))
        { cancelReadyPair(pair, "bounded deferred real handoff was stopped or full", ALMetalSurfacePairEventKind::skipped); return; }
        if (publish) dispatch_source_merge_data(state->wakeup, 1);
    }

}

struct ALMetalDrawable::Impl
{
    id<CAMetalDrawable> drawable = nil;
    id<MTLTexture> texture = nil;
    std::uint32_t width = 0;
    std::uint32_t height = 0;
    std::uint64_t generation = 0;
    bool presented = false;
    ALMetalResourcePlanning::View resource_view;
};

struct ALMetalSurface::Impl
{
    SDL_Window* window = nullptr;
    NSView* view = nil;
    CAMetalLayer* layer = nil;
    id<MTLDevice> device = nil;
    std::shared_ptr<ALMetalPresentedFPS> fps;
    // Heap block is created once with the Surface, never inside a frame. Metal
    // retains this same block when ordinary output requests observation.
    MTLDrawablePresentedHandler fps_presented = nil;
    // Once per layer/session. Metal's drawableID starts at zero and is
    // monotonic only within this layer. Neither block owns a drawable.
    const std::uint64_t pacing_layer = next_pacing_layer.fetch_add(1, std::memory_order_relaxed);
    std::uint64_t pacing_session = 0, baseline_epoch = 0;
    MTLDrawablePresentedHandler pacing_presented = nil;
    MTLDrawablePresentedHandler baseline_presented = nil;
    std::shared_ptr<PairedPresentationState> paired;
    std::unique_ptr<ALMetalDeferredPresenter> deferred;
    std::uint64_t deferred_generation = 0, deferred_unavailable_generation = 0;
    std::uint64_t deferred_shader_generation = 0, deferred_unavailable_shader_generation = 0;
    std::string deferred_unavailable_reason;
};

ALMetalDrawable::ALMetalDrawable(std::unique_ptr<Impl> impl)
: mImpl(std::move(impl))
{
}

ALMetalDrawable::~ALMetalDrawable() = default;

const ALMetalResourcePlanning::View& ALMetalDrawable::resourceView() const noexcept
{
    static const ALMetalResourcePlanning::View empty;
    return mImpl ? mImpl->resource_view : empty;
}

bool ALMetalDrawable::prepareResourceUse(const ALMetalDevice& device, std::string* error)
{
    if (!mImpl || !mImpl->texture || mImpl->presented ||
        device.nativeHandle() != (__bridge void*)mImpl->texture.device)
    {
        setError(error, "Metal drawable resource use requires its current device and unpresented generation");
        return false;
    }
    if (mImpl->resource_view)
    {
        const auto& registry = device.resourcePlan();
        if (registry && registry->containsCurrent(mImpl->resource_view) &&
            mImpl->resource_view.nativeIdentity() == (__bridge void*)mImpl->texture) return true;
        setError(error, "Metal drawable backing belongs to another resource plan");
        return false;
    }
    ALMetalResourcePlanning::Description description;
    description.kind = ALMetalResourcePlanning::Kind::texture;
    description.origin = ALMetalResourcePlanning::Origin::external_unknown;
    return device.registerNativeBacking((__bridge void*)mImpl->texture,
        description, mImpl->resource_view, error);
}

void* ALMetalDrawable::nativeHandle() const noexcept
{
    return mImpl ? (__bridge void*)mImpl->drawable : nullptr;
}

void* ALMetalDrawable::nativeTexture() const noexcept
{
    return mImpl ? (__bridge void*)mImpl->texture : nullptr;
}

std::uint32_t ALMetalDrawable::width() const noexcept
{
    return mImpl ? mImpl->width : 0;
}

std::uint32_t ALMetalDrawable::height() const noexcept
{
    return mImpl ? mImpl->height : 0;
}

std::uint64_t ALMetalDrawable::generation() const noexcept
{
    return mImpl ? mImpl->generation : 0;
}

bool ALMetalDrawable::wasPresented() const noexcept
{
    return mImpl && mImpl->presented;
}

ALMetalSurface::ALMetalSurface(std::unique_ptr<Impl> impl, ALMetalSurfaceInfo info)
: mImpl(std::move(impl)),
  mInfo(std::move(info))
{
}

ALMetalSurface::~ALMetalSurface()
{
    stopDeferredPresentation();
    if (mImpl && mImpl->paired)
    {
        invalidatePresentationState(mImpl->paired, mInfo.generation, "surface was destroyed", true);
    }
    if (!mImpl || !mImpl->view)
    {
        return;
    }

    mImpl->layer = nil;
    NSView* view = mImpl->view;
    mImpl->view = nil;
    if ([NSThread isMainThread])
    {
        [view removeFromSuperview];
    }
    else
    {
        // AppKit view destruction is a main-thread operation. Viewer shutdown
        // normally already is there; keep exceptional teardown deterministic.
        dispatch_sync(dispatch_get_main_queue(), ^{
            [view removeFromSuperview];
        });
    }
}

std::unique_ptr<ALMetalSurface> ALMetalSurface::create(
    SDL_Window* window,
    const ALMetalDevice& device,
    const ALMetalSurfaceConfig& config,
    std::string* error)
{
    @autoreleasepool
    {
        if (!requireMainThread(error))
        {
            return nullptr;
        }
        if (!window)
        {
            setError(error, "Cannot create a Metal surface for a null SDL window");
            return nullptr;
        }
        if (!device.nativeHandle())
        {
            setError(error, "Cannot create a Metal surface without a Metal device");
            return nullptr;
        }
        if (config.maximum_drawable_count < 2 || config.maximum_drawable_count > 3)
        {
            setError(error, "CAMetalLayer maximumDrawableCount must be 2 or 3");
            return nullptr;
        }
        const MTLPixelFormat format = pixelFormat(config.format);
        if (format == MTLPixelFormatInvalid)
        {
            setError(error, "Unsupported Metal surface pixel format");
            return nullptr;
        }

        SDL_PropertiesID window_properties = SDL_GetWindowProperties(window);
        NSWindow* native_window = (__bridge NSWindow*)SDL_GetPointerProperty(
            window_properties, SDL_PROP_WINDOW_COCOA_WINDOW_POINTER, nullptr);
        NSView* container = native_window.contentView;
        if (!native_window || !container)
        {
            setError(error, "SDL window does not expose its Cocoa window and content view");
            return nullptr;
        }

        ALMetalOverlayView* view = [[ALMetalOverlayView alloc] initWithFrame:container.bounds];
        view.autoresizingMask = NSViewWidthSizable | NSViewHeightSizable;
        view.wantsLayer = YES;
        CAMetalLayer* layer = (CAMetalLayer*)view.layer;
        if (!layer)
        {
            setError(error, "Could not create the Cocoa CAMetalLayer overlay");
            return nullptr;
        }
        [container addSubview:view];

        id<MTLDevice> native_device = (__bridge id<MTLDevice>)device.nativeHandle();
        layer.device = native_device;
        layer.pixelFormat = format;
        layer.framebufferOnly = config.framebuffer_only;
        layer.maximumDrawableCount = config.maximum_drawable_count;
        layer.displaySyncEnabled = config.display_sync_enabled;
        layer.allowsNextDrawableTimeout = config.allows_next_drawable_timeout;
        layer.presentsWithTransaction = NO;
        layer.opaque = config.opaque;
        layer.wantsExtendedDynamicRangeContent = config.extended_dynamic_range;
        layer.toneMapMode = config.extended_dynamic_range
            ? CAToneMapModeNever : CAToneMapModeAutomatic;
        layer.EDRMetadata = nil;

        CGColorSpaceRef color_space = createColorSpace(config.extended_dynamic_range);
        if (!color_space)
        {
            [view removeFromSuperview];
            setError(error, "Could not create the Metal display output color space");
            return nullptr;
        }
        layer.colorspace = color_space;
        CGColorSpaceRelease(color_space);

        auto impl = std::make_unique<Impl>();
        impl->window = window;
        impl->view = view;
        impl->layer = layer;
        impl->device = native_device;
        impl->fps = std::make_shared<ALMetalPresentedFPS>();
        impl->fps_presented = ALMetalSurfaceCallbacks::makeFPSPresentedHandler(impl->fps);

        ALMetalSurfaceInfo info;
        info.format = config.format;
        info.maximum_drawable_count = config.maximum_drawable_count;
        info.display_sync_enabled = config.display_sync_enabled;
        info.framebuffer_only = config.framebuffer_only;
        info.extended_dynamic_range = config.extended_dynamic_range;
        info.opaque = config.opaque;

        auto surface = std::unique_ptr<ALMetalSurface>(new ALMetalSurface(std::move(impl), info));
        if (!surface->resizeFromWindow(error))
        {
            return nullptr;
        }
        return surface;
    }
}

const ALMetalSurfaceInfo& ALMetalSurface::info() const noexcept
{
    return mInfo;
}

void* ALMetalSurface::nativeLayer() const noexcept
{
    return mImpl ? (__bridge void*)mImpl->layer : nullptr;
}

double ALMetalSurface::presentationFPS(bool enabled) noexcept
{
    return presentationStats(enabled).fps;
}

ALMetalPresentedFPS::Snapshot ALMetalSurface::presentationStats(bool enabled,
    bool include_intervals, ALMetalPresentedFPS::IntervalHistory* history) const noexcept
{
    if (history)
    {
        history->interval_samples = 0;
        history->jitter_samples = 0;
        history->clipped = false;
    }
    if (!mImpl || !mImpl->fps) return {};
    // Existing UI-cadence query and native host epoch. No new clock query or
    // interval work is introduced in a presentation callback or service tick.
    const double now = CACurrentMediaTime();
    mImpl->fps->setEnabled(enabled, now);
    const auto stats = enabled ? mImpl->fps->snapshot(now, include_intervals, history)
                               : ALMetalPresentedFPS::Snapshot{};
    if (D::pacingEnabled())
        D::recordMetrics(D::currentFrameTag(), "aba_stat_clock", {
            static_cast<std::uint64_t>(now * 1.e9), enabled, include_intervals,
            std::bit_cast<std::uint64_t>(stats.fps),
            std::bit_cast<std::uint64_t>(stats.mean_interval_seconds),
            std::bit_cast<std::uint64_t>(stats.median_interval_seconds),
            std::bit_cast<std::uint64_t>(stats.mean_jitter_seconds), stats.interval_samples});
    return stats;
}

bool ALMetalSurface::resizeFromWindow(std::string* error)
{
    if (!requireMainThread(error))
    {
        return false;
    }
    if (!mImpl || !mImpl->window)
    {
        setError(error, "Metal surface has no SDL window");
        return false;
    }

    int width = 0;
    int height = 0;
    if (!SDL_GetWindowSizeInPixels(mImpl->window, &width, &height))
    {
        setError(error, std::string("SDL_GetWindowSizeInPixels failed: ") + SDL_GetError());
        return false;
    }
    return resize(static_cast<std::uint32_t>(std::max(width, 1)),
                  static_cast<std::uint32_t>(std::max(height, 1)), error);
}

bool ALMetalSurface::resize(std::uint32_t width, std::uint32_t height, std::string* error)
{
    if (!requireMainThread(error))
    {
        return false;
    }
    if (!mImpl || !mImpl->layer)
    {
        setError(error, "Metal surface has no CAMetalLayer");
        return false;
    }
    if (width == 0 || height == 0)
    {
        setError(error, "Metal drawable size must be non-zero");
        return false;
    }

    // NSView does not guarantee that a custom backing layer follows a window
    // across Retina/non-Retina displays. drawableSize remains explicit pixels;
    // contentsScale keeps Core Animation's logical composition in agreement.
    const CGFloat backing_scale = mImpl->view.window.backingScaleFactor;
    mImpl->layer.contentsScale = backing_scale > 0.0 ? backing_scale : 1.0;
    if (mInfo.width == width && mInfo.height == height)
    {
        return true;
    }

    mInfo.width = width;
    mInfo.height = height;
    ++mInfo.generation;
    if (mImpl->paired) invalidatePresentationState(mImpl->paired, mInfo.generation, "surface was resized");
    mImpl->layer.drawableSize = CGSizeMake(width, height);
    return true;
}

bool ALMetalSurface::setDisplaySyncEnabled(bool enabled, std::string* error)
{
    if (!requireMainThread(error))
    {
        return false;
    }
    if (!mImpl || !mImpl->layer)
    {
        setError(error, "Metal surface has no CAMetalLayer");
        return false;
    }
    if (mInfo.display_sync_enabled == enabled) return true;
    mInfo.display_sync_enabled = enabled;
    if (mImpl->paired) invalidatePresentationState(mImpl->paired, mInfo.generation, "display synchronization changed");
    mImpl->layer.displaySyncEnabled = enabled;
    return true;
}

bool ALMetalSurface::setOpaque(bool opaque, std::string* error)
{
    if (!requireMainThread(error))
    {
        return false;
    }
    if (!mImpl || !mImpl->layer)
    {
        setError(error, "Metal surface has no CAMetalLayer");
        return false;
    }
    if (mInfo.opaque == opaque)
    {
        return true;
    }
    mInfo.opaque = opaque;
    if (mImpl->paired) invalidatePresentationState(mImpl->paired, mInfo.generation, "surface opacity changed");
    mImpl->layer.opaque = opaque;
    return true;
}

ALMetalDisplayCapabilities ALMetalSurface::displayCapabilities() const
{
    ALMetalDisplayCapabilities result;
    if (![NSThread isMainThread] || !mImpl || !mImpl->view)
    {
        return result;
    }
    NSScreen* screen = mImpl->view.window.screen;
    if (!screen)
    {
        return result;
    }
    result.display_id = screen.CGDirectDisplayID;
    const double current = screen.maximumExtendedDynamicRangeColorComponentValue;
    const double potential = screen.maximumPotentialExtendedDynamicRangeColorComponentValue;
    if (result.display_id == 0 || !std::isfinite(current) || current < 1.0 ||
        !std::isfinite(potential) || potential < 1.0 ||
        potential > std::numeric_limits<float>::max())
    {
        return result;
    }
    result.known = true;
    result.application_suppressed = NSApp.applicationShouldSuppressHighDynamicRangeContent;
    result.potential_headroom = static_cast<float>(potential);
    result.current_headroom = static_cast<float>(std::min(current, potential));
    return result;
}

ALMetalPresentationVisibility ALMetalSurface::presentationVisibility() const
{
    ALMetalPresentationVisibility result;
    result.sampled_host_time = CACurrentMediaTime();
    if (![NSThread isMainThread])
    {
        result.reason = "window visibility requires a main-thread observation";
        return result;
    }
    if (!mImpl || !mImpl->view || !mImpl->layer)
        result.reason = "surface overlay is unavailable";
    else
    {
        NSWindow* window = mImpl->view.window;
        result.layer_attached = window && mImpl->view.superview &&
            mImpl->view.layer == mImpl->layer && ![mImpl->view isHiddenOrHasHiddenAncestor];
        result.known = window != nil;
        if (window)
        {
            result.window_visible = window.visible;
            result.miniaturized = window.miniaturized;
            result.occluded = (window.occlusionState & NSWindowOcclusionStateVisible) == 0;
            result.application_hidden = NSApp.hidden;
        }
        result.visible = result.known && result.window_visible && !result.miniaturized &&
            !result.occluded && !result.application_hidden && result.layer_attached;
        if (!result.known) result.reason = "overlay has no actual Cocoa window";
        else if (!result.layer_attached) result.reason = "surface overlay is detached or hidden";
        else if (result.miniaturized) result.reason = "window is miniaturized";
        else if (result.application_hidden) result.reason = "application is hidden";
        else if (!result.window_visible) result.reason = "window is not visible";
        else if (result.occluded) result.reason = "window is occluded";
    }
    if (mImpl && mImpl->paired)
    {
        { std::lock_guard lock(mImpl->paired->mutex); mImpl->paired->visibility = result; }
        auto active = observedPairs(mImpl->paired);
        // Never acquire a pair's event lock or invoke an observer while the
        // Surface mutation lock is held. Completion uses the opposite phase.
        for (const auto& pair : active)
            if (pair) pair->retireUnobserved(result.sampled_host_time);
        pumpReadyPairs(mImpl->paired);
    }
    return result;
}

void ALMetalSurface::cancelPendingPairs(const char* reason) noexcept
{
    if (![NSThread isMainThread] || !mImpl || !mImpl->paired) return;
    invalidatePresentationState(mImpl->paired, mInfo.generation, reason);
}

double ALMetalSurface::lastPairedPresentationDeadline() const noexcept
{
    if (!mImpl || !mImpl->paired) return 0.;
    std::lock_guard lock(mImpl->paired->mutex);
    return mImpl->paired->last_issued_real_deadline;
}

double ALMetalSurface::pairedPresentationTailSeconds() const noexcept
{
    return std::max(0., lastPairedPresentationDeadline() - CACurrentMediaTime());
}

bool ALMetalSurface::setDisplayOutput(bool edr, std::string* error)
{
    if (!requireMainThread(error))
    {
        return false;
    }
    if (!mImpl || !mImpl->layer)
    {
        setError(error, "Metal surface has no CAMetalLayer");
        return false;
    }
    const auto format = edr ? ALMetalSurfaceFormat::rgba16_float
                            : ALMetalSurfaceFormat::bgra8_unorm;
    if (mInfo.format == format && mInfo.extended_dynamic_range == edr)
    {
        return true;
    }
    CGColorSpaceRef color_space = createColorSpace(edr);
    if (!color_space)
    {
        setError(error, "Could not create the Metal display output color space");
        return false;
    }

    // Main-owner serialization replaces holding the callback state lock
    // across native setters/transactions. Invalidate before changing the layer.
    mInfo.format = format;
    mInfo.extended_dynamic_range = edr;
    ++mInfo.generation;
    if (mImpl->paired) invalidatePresentationState(mImpl->paired, mInfo.generation, "surface display output changed");
    [CATransaction begin];
    [CATransaction setDisableActions:YES];
    mImpl->layer.pixelFormat = pixelFormat(format);
    mImpl->layer.colorspace = color_space;
    mImpl->layer.wantsExtendedDynamicRangeContent = edr;
    mImpl->layer.toneMapMode = edr ? CAToneMapModeNever : CAToneMapModeAutomatic;
    mImpl->layer.EDRMetadata = nil; // Values are already display-referred/mapped.
    [CATransaction commit];
    CGColorSpaceRelease(color_space);

    return true;
}

std::unique_ptr<ALMetalDrawable> ALMetalSurface::nextDrawable(std::string* error)
{
    @autoreleasepool
    {
        if (!mImpl || !mImpl->layer)
        {
            setError(error, "Metal surface has no CAMetalLayer");
            return nullptr;
        }
        if (mImpl->deferred && [NSThread isMainThread])
        {
            mImpl->deferred->stop();
            if (mImpl->deferred->acquisitionInFlight())
            { setError(error, "Ordinary drawable acquisition deferred until stopped worker acquisition returns"); return nullptr; }
        }
        if (mImpl->paired && [NSThread isMainThread])
        {
            const auto awaiting_issue = [&] {
                const auto active = activePairs(mImpl->paired);
                for (const auto& pair : active)
                    if (pair && !pair->retired.load(std::memory_order_acquire) &&
                        !pair->issue_finished.load(std::memory_order_acquire)) return true;
                return false;
            };
            const auto limit = std::chrono::steady_clock::now() + std::chrono::milliseconds(100);
            for (;;)
            {
                const auto progress = mImpl->paired->ready.progressToken();
                presentationVisibility(); // Drain ready pairs before drawable acquisition.
                if (!awaiting_issue()) break;
                const auto remaining = limit - std::chrono::steady_clock::now();
                if (remaining <= std::chrono::steady_clock::duration::zero())
                {
                    setError(error, "Previous paired copy did not reach main-owner presentation within 100ms; drawable acquisition deferred");
                    return nullptr;
                }
                // Only an OLDER submitted copy, never this frame's unsubmitted
                // work. Worker publication/cancellation wakes us and returns so
                // scheduler retirement needs no dispatch-main service. A token
                // from an unrelated pair can wake early; recheck against the
                // same steady-clock bound instead of declaring a false timeout.
                mImpl->paired->ready.waitForProgress(progress,
                    std::chrono::ceil<std::chrono::milliseconds>(remaining));
            }
        }
        const auto acquisition_start = D::pacingEnabled() ? D::machTimeNs() : 0;
        id<CAMetalDrawable> drawable = [mImpl->layer nextDrawable];
        if (acquisition_start)
        {
            const auto acquisition_end = D::machTimeNs();
            D::recordMetrics(D::currentFrameTag(), "pacing_drawable",
                {mImpl->pacing_layer, drawable.drawableID, acquisition_start, acquisition_end,
                 drawable != nil, mInfo.generation, mInfo.maximum_drawable_count, mInfo.display_sync_enabled});
        }
        if (!drawable)
        {
            setError(error, "CAMetalLayer returned no drawable (window may be occluded or drawable-starved)");
            return nullptr;
        }
        if (!drawable.texture || drawable.texture.pixelFormat != pixelFormat(mInfo.format))
        {
            setError(error, "CAMetalLayer returned a drawable with an obsolete output format");
            return nullptr;
        }

        auto impl = std::make_unique<ALMetalDrawable::Impl>();
        impl->drawable = drawable;
        impl->texture = drawable.texture;
        impl->width = static_cast<std::uint32_t>(drawable.texture.width);
        impl->height = static_cast<std::uint32_t>(drawable.texture.height);
        impl->generation = mInfo.generation;
        return std::unique_ptr<ALMetalDrawable>(new ALMetalDrawable(std::move(impl)));
    }
}

bool ALMetalSurface::present(
    ALMetalCommandBuffer& command_buffer,
    ALMetalDrawable& drawable,
    std::string* error,
    double previous_minimum_duration,
    std::function<void(double)> presented_handler)
{
    return presentWithTiming(command_buffer, drawable, error,
        previous_minimum_duration, std::move(presented_handler), 0.);
}

bool ALMetalSurface::presentRealAfterPairs(ALMetalCommandBuffer& command_buffer,
    ALMetalDrawable& drawable, std::function<void(double)> presented_handler, std::string* error)
{
    if (!requireMainThread(error)) return false;
    if (!mImpl || !mImpl->paired)
        return present(command_buffer, drawable, error, 0., std::move(presented_handler));
    presentationVisibility(); // Only a previously enabled pair has a tail to retire.
    const double now = CACurrentMediaTime();
    double tail;
    { std::lock_guard lock(mImpl->paired->mutex); tail = mImpl->paired->last_issued_real_deadline; }
    const double deadline = tail > now ? tail + ALMetalPairedPresentationPolicy::scheduling_lead : 0.;
    if (deadline > 0. && deadline - now > ALMetalPairedPresentationPolicy::maximum_future_lead)
    {
        setError(error, "Real-only fallback would exceed the bounded paired presentation tail");
        return false;
    }
    const bool registered = presentWithTiming(command_buffer, drawable, error,
        0., std::move(presented_handler), deadline);
    if (registered && deadline > 0.)
    { std::lock_guard lock(mImpl->paired->mutex); mImpl->paired->last_issued_real_deadline = std::max(
        mImpl->paired->last_issued_real_deadline, deadline); }
    return registered;
}

bool ALMetalSurface::presentWithTiming(ALMetalCommandBuffer& command_buffer,
    ALMetalDrawable& drawable, std::string* error, double previous_minimum_duration,
    std::function<void(double)> presented_handler, double absolute_host_time)
{
    if (!std::isfinite(previous_minimum_duration) || previous_minimum_duration < 0. ||
        previous_minimum_duration > .5 || !std::isfinite(absolute_host_time) || absolute_host_time < 0.)
    {
        setError(error, "Invalid previous-drawable minimum duration");
        return false;
    }
    if (!mImpl || !mImpl->layer || !mImpl->device)
    {
        setError(error, "Metal surface is unavailable");
        return false;
    }
    if (!drawable.mImpl || !drawable.mImpl->drawable)
    {
        setError(error, "Cannot present an empty Metal drawable");
        return false;
    }
    if (drawable.mImpl->presented)
    {
        setError(error, "Metal drawable was already presented");
        return false;
    }
    if (drawable.mImpl->generation != mInfo.generation)
    {
        setError(error, "Metal drawable belongs to an obsolete surface generation");
        return false;
    }
    if (command_buffer.isCommitted())
    {
        setError(error, "Cannot attach presentation to an already committed command buffer");
        return false;
    }
    if (command_buffer.nativeDevice() != (__bridge void*)mImpl->device)
    {
        setError(error, "Metal command buffer and drawable use different devices");
        return false;
    }

    // Older raw color-pass callers retain their explicit opaque scope. The
    // ordinary UI producer imports once before rendering and shares this
    // exact identity through the presentation read.
    if (!drawable.mImpl->resource_view && !command_buffer.registerExternalBacking(
            (__bridge void*)drawable.mImpl->texture, drawable.mImpl->resource_view, error)) return false;
    std::uint64_t resource_pass = 0;
    if (!command_buffer.beginResourcePass(ALMetalResourcePlanning::Pass::present, resource_pass, error)) return false;
    if (!command_buffer.useResource(drawable.mImpl->resource_view, ALMetalResourcePlanning::Access::read, error))
    {
        command_buffer.endResourcePass(resource_pass, nullptr);
        return false;
    }
    id<MTLCommandBuffer> native_command =
        (__bridge id<MTLCommandBuffer>)command_buffer.nativeHandleForDeclaredResources();
    if (!native_command)
    {
        command_buffer.endResourcePass(resource_pass, nullptr);
        setError(error, "Metal command buffer has no native handle");
        return false;
    }
    if (presented_handler && mImpl->fps->enabled())
    {
        // This functional callback already exists in the real-only recovery
        // path. Extend it instead of registering another native callback.
        const auto fps = mImpl->fps;
        [drawable.mImpl->drawable addPresentedHandler:^(id<MTLDrawable> value) {
            const double time = value.presentedTime;
            fps->observe(time);
            presented_handler(time);
        }];
    }
    else if (presented_handler)
    {
        [drawable.mImpl->drawable addPresentedHandler:^(id<MTLDrawable> value) {
            presented_handler(value.presentedTime);
        }];
    }
    else if (mImpl->fps->enabled())
    {
        [drawable.mImpl->drawable addPresentedHandler:mImpl->fps_presented];
    }
    // A one-session reusable observation block keeps async delivery
    // independent of the UI statistics switch and of the current frame.
    const auto session = D::pacingSession();
    if (session)
    {
        if (session != mImpl->pacing_session)
        {
            mImpl->pacing_session = session;
            const auto layer = mImpl->pacing_layer;
            mImpl->pacing_presented = ^(id<MTLDrawable> value) {
                const auto received = D::machTimeNs();
                D::pacingCallback(session, "pacing_presented", {layer, value.drawableID,
                    std::bit_cast<std::uint64_t>(value.presentedTime), received});
            };
        }
        [drawable.mImpl->drawable addPresentedHandler:mImpl->pacing_presented];
    }
    else if (const auto epoch = ALMetalPacingBaseline::active.load(std::memory_order_relaxed))
    {
        if (epoch != mImpl->baseline_epoch)
        {
            mImpl->baseline_epoch = epoch;
            mImpl->baseline_presented = ^(id<MTLDrawable> value) {
                ALMetalPacingBaseline::observe(epoch, value.presentedTime);
            };
        }
        [drawable.mImpl->drawable addPresentedHandler:mImpl->baseline_presented];
    }
    const auto present_begin = session ? D::machTimeNs() : 0;
    // This duration applies to the PREVIOUS drawable. There is no
    // CAMetalDisplayLink in this existing presentation owner.
    if (absolute_host_time > 0.)
        [native_command presentDrawable:drawable.mImpl->drawable atTime:absolute_host_time];
    else if (previous_minimum_duration > 0.)
        [native_command presentDrawable:drawable.mImpl->drawable
                 afterMinimumDuration:previous_minimum_duration];
    else [native_command presentDrawable:drawable.mImpl->drawable];
    if (session)
    {
        const auto present_end = D::machTimeNs();
        D::recordMetrics(D::currentFrameTag(), "pacing_present",
            {mImpl->pacing_layer, drawable.mImpl->drawable.drawableID, command_buffer.diagnosticCommandID(),
             present_begin, present_end, mInfo.generation, mImpl->fps->enabled(),
             absolute_host_time > 0. ? 2u : previous_minimum_duration > 0. ? 1u : 0u});
    }
    if (!command_buffer.endResourcePass(resource_pass, error)) return false;
    drawable.mImpl->presented = true;
    return true;
}

bool ALMetalSurface::presentPair(ALMetalCommandBuffer& command_buffer,
    ALMetalDrawable& generated, ALMetalDrawable& real, double half_interval,
    std::shared_ptr<const void> consumers_owner, PairObserver observer, std::string* error,
    std::shared_ptr<const ALMetalCommandCompletion> producer_completion)
try
{
    if (!requireMainThread(error)) return false;
    if (!std::isfinite(half_interval) || half_interval <= 0. ||
        half_interval > ALMetalPairedPresentationPolicy::maximum_half_interval || !consumers_owner)
    { setError(error, "Paired presentation requires a bounded half interval and retained consumers"); return false; }
    if (!mImpl || !mImpl->layer || !mImpl->device || mInfo.maximum_drawable_count != 3)
    { setError(error, "Paired presentation requires the existing three-drawable surface"); return false; }
    if (command_buffer.isCommitted() || command_buffer.nativeDevice() != (__bridge void*)mImpl->device)
    { setError(error, "Paired presentation requires this device's uncommitted command"); return false; }
    const auto valid = [&](const ALMetalDrawable& value)
    {
        return value.mImpl && value.mImpl->drawable && !value.mImpl->presented &&
            value.mImpl->generation == mInfo.generation &&
            value.mImpl->width == mInfo.width && value.mImpl->height == mInfo.height &&
            value.mImpl->texture.device == mImpl->device &&
            value.mImpl->texture.pixelFormat == pixelFormat(mInfo.format);
    };
    if (!valid(generated) || !valid(real) || generated.nativeHandle() == real.nativeHandle())
    { setError(error, "Paired presentation requires two distinct current compatible drawables"); return false; }
    if (!mImpl->paired)
    {
        mImpl->paired = createPairedState(mInfo.generation, mImpl->fps);
        if (!mImpl->paired) { setError(error, "Could not create the bounded main-owner presentation wakeup"); return false; }
    }
    const auto visibility = presentationVisibility();
    auto pair = std::make_shared<PairedPresentationOwner>();
    pair->state = mImpl->paired; pair->bound = true;
    pair->consumers = std::move(consumers_owner); pair->observer = std::move(observer);
    pair->producer_completion = std::move(producer_completion);
    pair->half_interval = half_interval;
    pair->event.surface_generation = mInfo.generation;
    pair->event.generated_drawable_id = generated.mImpl->drawable.drawableID;
    pair->event.real_drawable_id = real.mImpl->drawable.drawableID;
    pair->event.visibility = visibility;
    const auto active_owners = activePairs(pair->state);
    {
        std::lock_guard lock(pair->state->mutex);
        if (!pair->state->alive || pair->state->pending.load(std::memory_order_acquire) >= 2)
        { setError(error, "Paired presentation has reached its two-pair completion/presentation bound"); return false; }
        pair->event.pair_id = pair->pair_id = pair->state->next_pair++;
        if (!pair->state->next_pair) ++pair->state->next_pair;
        pair->epoch = pair->state->epoch;
        pair->state->pending.fetch_add(1, std::memory_order_acq_rel); pair->reserved = true;
        bool retained = false;
        for (std::size_t index = 0; index != active_owners.size(); ++index)
            if (!active_owners[index] || active_owners[index]->creditRetired())
            { pair->state->active[index] = pair; retained = true; break; }
        if (!retained)
        { setError(error, "Paired presentation active slots do not match its completion bound"); return false; }
    }
    for (auto* drawable : {&generated, &real})
        if (!drawable->mImpl->resource_view && !command_buffer.registerExternalBacking(
            (__bridge void*)drawable->mImpl->texture, drawable->mImpl->resource_view, error)) return false;
    std::uint64_t resource_pass = 0;
    if (!command_buffer.beginResourcePass(ALMetalResourcePlanning::Pass::present, resource_pass, error)) return false;
    const bool resources = command_buffer.useResource(generated.mImpl->resource_view,
            ALMetalResourcePlanning::Access::read, error) &&
        command_buffer.useResource(real.mImpl->resource_view,
            ALMetalResourcePlanning::Access::read, error);
    // The declared-resource native accessor is valid only inside this pass.
    // Acquiring it after endResourcePass deterministically rejects every pair
    // when the production planner is enabled (unlike disabled-mode fixtures).
    auto native = resources ? (__bridge id<MTLCommandBuffer>)
        command_buffer.nativeHandleForDeclaredResources() : nil;
    const bool ended = command_buffer.endResourcePass(resource_pass, error);
    if (!resources || !ended) return false;
    if (!native) { setError(error, "Paired presentation command has no declared native handle"); return false; }
    pair->generated_native = generated.mImpl->drawable;
    pair->real_native = real.mImpl->drawable;
    // Pair ownership transfers through the bounded completion-to-main mailbox;
    // no Surface/NSView/window pointer or per-frame dispatched block is captured.
    // Uncommitted abandonment releases drawables and consumers without a wait.
    [native addCompletedHandler:^(id<MTLCommandBuffer> completed) {
        @autoreleasepool { completePresentationPair(pair, completed); }
    }];
    generated.mImpl->presented = true; real.mImpl->presented = true;
    return true;
}
catch (const std::bad_alloc&)
{
    setError(error, "Could not retain the bounded paired presentation transaction");
    return false;
}

bool ALMetalSurface::deferredPresentationHasCapacity() const noexcept
{
    if (![NSThread isMainThread] || !mImpl || !mImpl->layer) return false;
    // This is a conservative preparation hint, not a lease. Only main admits
    // snapshots; the worker can only make more capacity available. The final
    // UI owner still reserves a slot before encoding MetalFX.
    if (mImpl->paired && mImpl->paired->pending.load(std::memory_order_acquire) >= 2) return false;
    if (!mImpl->deferred) return true;
    if (mImpl->deferred_generation != mInfo.generation ||
        mImpl->deferred_shader_generation != ALMetalShaderLibrary::builtinReloadGeneration()) return false;
    return mImpl->deferred->hasCapacity();
}

ALMetalDeferredPresenter::Result ALMetalSurface::prepareDeferredPresentation(const ALMetalDevice& device,
    std::string* error)
{
    if (!requireMainThread(error) || !mImpl || !mImpl->layer ||
        device.nativeHandle() != (__bridge void*)mImpl->device)
        return ALMetalDeferredPresenter::Result::failed;
    const auto visibility = presentationVisibility();
    if (!visibility.known || !visibility.visible) return ALMetalDeferredPresenter::Result::skipped;
    if (!mImpl->paired)
    {
        mImpl->paired = createPairedState(mInfo.generation, mImpl->fps);
        if (!mImpl->paired) return ALMetalDeferredPresenter::Result::failed;
        presentationVisibility();
    }
    const auto shader_generation = ALMetalShaderLibrary::builtinReloadGeneration();
    if (mImpl->deferred && (mImpl->deferred_generation != mInfo.generation ||
        mImpl->deferred_shader_generation != shader_generation || mImpl->deferred->isStopped()))
    {
        mImpl->deferred->stop();
        // Retain one retiring descriptor until its fixed producer/copy slots
        // are idle. Repeated resize never allocates another live pair of UI
        // snapshots, and main never waits for acquisition/GPU retirement.
        if (!mImpl->deferred->isIdle()) return ALMetalDeferredPresenter::Result::skipped;
        mImpl->deferred.reset();
    }
    if (!mImpl->deferred)
    {
        if (mImpl->deferred_unavailable_generation == mInfo.generation &&
            mImpl->deferred_unavailable_shader_generation == shader_generation)
        {
            setError(error, mImpl->deferred_unavailable_reason);
            return ALMetalDeferredPresenter::Result::unsupported;
        }
        auto state = mImpl->paired;
        auto current = [state](std::uint64_t epoch, std::uint64_t generation) {
            std::lock_guard lock(state->mutex);
            return state->alive && state->epoch == epoch && state->generation == generation;
        };
        auto completed = [state](ALMetalDeferredPresenter::Ready ready) { acceptDeferredCopy(state, std::move(ready)); };
        mImpl->deferred = ALMetalDeferredPresenter::create(device, (__bridge void*)mImpl->layer,
            mInfo, std::move(current), std::move(completed), error,
            [state](const std::shared_ptr<void>& token) {
                auto pair = std::static_pointer_cast<PairedPresentationOwner>(token);
                if (!pair) return false;
                const double now = CACurrentMediaTime();
                std::scoped_lock lock(state->mutex, pair->event_mutex);
                if (!state->alive || state->epoch != pair->epoch || state->generation != pair->event.surface_generation ||
                    pair->selection_closed || pair->retired.load(std::memory_order_acquire)) return false;
                bool optional_capacity = false;
                for (const auto& watch : state->optional) optional_capacity |= watch.owner.expired();
                if (!optional_capacity) return false;
                auto issued = state->real_first_issued;
                issued.last_native_deadline = std::max(issued.last_native_deadline, state->last_issued_real_deadline);
                ALMetalPairedPresentationPolicy::RealFirstDeadlines deadlines;
                return !pair->real_copy_complete || (ALMetalPairedPresentationPolicy::planCopyReady(now,
                    pair->event.gpu_completion_time, pair->schedule, issued, true, pair->half_interval, deadlines) && deadlines.generated_selected);
            });
        if (!mImpl->deferred)
        {
            mImpl->deferred_unavailable_generation = mInfo.generation;
            mImpl->deferred_unavailable_shader_generation = shader_generation;
            mImpl->deferred_unavailable_reason = error && !error->empty() ? *error : "deferred presenter preflight unavailable";
            return ALMetalDeferredPresenter::Result::unsupported;
        }
        mImpl->deferred_generation = mInfo.generation;
        mImpl->deferred_shader_generation = shader_generation;
    }
    return ALMetalDeferredPresenter::Result::queued;
}

ALMetalDeferredPresenter::Result ALMetalSurface::reserveDeferredPresentation(const ALMetalDevice& device,
    ALMetalDeferredPresenter::Ticket& ticket, std::string* error)
try
{
    const auto prepared = prepareDeferredPresentation(device, error);
    if (prepared != ALMetalDeferredPresenter::Result::queued) return prepared;
    if (ticket.mState || ticket.mPresentation)
    { setError(error, "Deferred reservation requires an empty combined ticket"); return ALMetalDeferredPresenter::Result::failed; }
    auto state = mImpl->paired;
    auto pair = std::make_shared<PairedPresentationOwner>();
    pair->state = state; pair->deferred = true; pair->expected_mask = 2; pair->event.expected_mask = 2;
    const auto active = activePairs(state);
    {
        std::lock_guard lock(state->mutex);
        if (!state->alive || state->pending.load(std::memory_order_acquire) >= 2)
            return ALMetalDeferredPresenter::Result::skipped;
        for (unsigned index = 0; index != active.size(); ++index)
            if (!active[index] || active[index]->creditRetired())
            {
                pair->event.pair_id = pair->pair_id = state->next_pair++;
                if (!state->next_pair) ++state->next_pair;
                state->active[index] = pair; pair->reserved = true;
                state->pending.fetch_add(1, std::memory_order_acq_rel);
                break;
            }
    }
    if (!pair->reserved) return ALMetalDeferredPresenter::Result::skipped;
    const auto result = mImpl->deferred->reserve(ticket, error);
    if (result == ALMetalDeferredPresenter::Result::queued) ticket.mPresentation = std::move(pair);
    return result;
}
catch (const std::bad_alloc&)
{ setError(error, "Could not reserve the bounded deferred presentation owner"); return ALMetalDeferredPresenter::Result::failed; }

ALMetalDeferredPresenter::Result ALMetalSurface::prepareDeferredRealPresentation(const ALMetalDevice& device,
    ALMetalCommandBuffer& producer, const ALMetalTexture& real_ui, ALMetalDeferredPresenter::Ticket& ticket, std::string* error)
{
    const auto prepared = prepareDeferredPresentation(device, error);
    if (prepared != ALMetalDeferredPresenter::Result::queued) return prepared;
    if (!ticket.mPresentation)
    {
        const auto reserved = reserveDeferredPresentation(device, ticket, error);
        if (reserved != ALMetalDeferredPresenter::Result::queued) return reserved;
    }
    return mImpl->deferred->prepareReal(producer, real_ui, ticket, error);
}

bool ALMetalSurface::displayCopiesAwaitingCommit() const noexcept
{ return mImpl && mImpl->deferred && mImpl->deferred->copiesAwaitingCommit(); }

void ALMetalSurface::pumpPresentationHandoff() noexcept
{
    if (![NSThread isMainThread]) return;
    try { (void)presentationVisibility(); } catch (...) {}
}

ALMetalDeferredPresenter::Result ALMetalSurface::deferPresentation(const ALMetalDevice& device,
    ALMetalCommandBuffer& producer, const ALMetalTexture& real_ui,
    std::shared_ptr<const ALMetalRenderTarget> generated, double half_interval,
    PairObserver observer, std::function<void(double)> real_observer,
    ALMetalDeferredPresenter::Ticket& ticket, std::string* error,
    const ALMetalRealPresentationSchedule& schedule)
try
{
    const auto prepared = prepareDeferredPresentation(device, error);
    if (prepared != ALMetalDeferredPresenter::Result::queued) return prepared;
    if (!ticket.mPrepared)
    {
        const auto result = prepareDeferredRealPresentation(device, producer, real_ui, ticket, error);
        if (result != ALMetalDeferredPresenter::Result::queued) return result;
    }
    auto state = mImpl->paired;
    auto pair = std::static_pointer_cast<PairedPresentationOwner>(ticket.mPresentation);
    {
        std::lock_guard lock(state->mutex);
        if (pair->state != state || !state->alive || pair->bound || pair->retired.load(std::memory_order_acquire))
        { setError(error, "Deferred capture has a stale or consumed presentation reservation"); return ALMetalDeferredPresenter::Result::failed; }
        // Bridge may reset compatible generation history between reserve and
        // capture. Only this unbound reservation follows that current epoch.
        pair->epoch = state->epoch; pair->event.surface_generation = mInfo.generation;
        pair->bound = true;
    }
    pair->schedule = schedule;
    pair->schedule.ready_host_time = ticket.readyHostTime();
    pair->generated_expected = generated != nullptr;
    pair->half_interval = half_interval;
    pair->observer = std::move(observer); pair->real_observer = std::move(real_observer);

    return mImpl->deferred->capture(producer, real_ui, std::move(generated), half_interval,
        pair->epoch, mInfo.generation, {}, {}, ticket, error, pair->schedule, pair);
}
catch (const std::bad_alloc&)
{ setError(error, "Could not retain the bounded deferred real presentation transaction"); return ALMetalDeferredPresenter::Result::failed; }

ALMetalDeferredPresenter::Stats ALMetalSurface::deferredPresentationStats() const noexcept
{ return mImpl && mImpl->deferred ? mImpl->deferred->stats() : ALMetalDeferredPresenter::Stats{}; }

void ALMetalSurface::stopDeferredPresentation() noexcept
{
    if (!mImpl || !mImpl->deferred) return;
    mImpl->deferred->stop();
    if (mImpl->deferred->isIdle()) mImpl->deferred.reset();
}
