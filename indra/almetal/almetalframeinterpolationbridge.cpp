/**
 * @file almetalframeinterpolationbridge.cpp
 * @brief Existing-owner bridge for the default-off interpolation experiment.
 * Copyright (C) 2026, Alchemy Viewer Project
 * SPDX-License-Identifier: LGPL-2.1-only
 */
#include "almetalframeinterpolationbridge.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <mutex>
#include <optional>

struct ALMetalFrameInterpolationBridge::Impl
{
    struct Counters
    {
        std::mutex mutex;
        ALMetalFrameInterpolationStatus value;
        std::uint64_t epoch = 0;
        std::uint64_t recovery_epoch = 0;
        bool restart_required = false;
        struct RequiredReal { std::uint64_t pair = 0; double deadline = 0.; };
        std::array<RequiredReal, 2> required_real{};
        double resume_after_host = 0.;
        std::uint64_t latest_pair = 0;
        void retireReal(std::uint64_t pair) noexcept
        { for (auto& pending : required_real) if (pending.pair == pair) pending = {}; }
        bool watchReal(std::uint64_t pair, double deadline) noexcept
        {
            for (auto& pending : required_real)
                if (pending.pair == pair) { pending.deadline=deadline; return true; }
            for (auto& pending : required_real)
                if (!pending.pair)
                { pending = {pair, deadline}; return true; }
            return false;
        }
    };
    struct Observation
    {
        double generated_time = 0., real_time = 0., desired_interval = 0.;
        std::uint64_t epoch = 0;
        std::uint32_t observed_mask = 0;
    };
    struct Consumers
    {
        ALMetalFrameInterpolationPacket current;
        ALMetalRetainedBackground::Lease previous;
        std::shared_ptr<ALMetalRenderTarget> output;
        std::shared_ptr<const void> ordered_ui;
        const void* producer_identity = nullptr;
        // Late native callbacks retain only this small observation record,
        // never the pool/history/budget leases after Surface retirement.
        std::shared_ptr<Observation> observation = std::make_shared<Observation>();
    };
    const ALMetalDevice& device;
    std::unique_ptr<ALMetalFrameInterpolator> effect;
    std::shared_ptr<ALMetalRenderTargetPool> pool;
    ALMetalRetainedBackground::Lease previous_color;
    // Context outlives optional FX history so a missing FX predecessor never
    // hides a real Surface/output transition or misclassifies ordinary expiry.
    std::optional<ALMetalRetainedBackground::Context> spatial_context;
    std::optional<ALMetalRetainedBackground::Context> generic_context;
    std::uint64_t previous_world = 0, previous_source_frame = 0;
    double previous_time = 0., minimum_duration = 0.;
    std::shared_ptr<Consumers> consumers;
    std::shared_ptr<Counters> counters = std::make_shared<Counters>();
    ALMetalFrameInterpolator::Encoding encoding;
    ALMetalRealPresentationSchedule presentation_schedule;
    std::uint64_t gpu_failures = 0;
    bool encoding_attempted = false, cancel_pending_pairs = false;
    bool spatial_real_gap = false, presentation_ready = false;
    bool generic_generation_gap = false;
    bool pending_generation_skip = false;
    ALMetalFrameInterpolationDisposition pending_disposition = ALMetalFrameInterpolationDisposition::real_packet;
    explicit Impl(const ALMetalDevice& d) : device(d) {}
    void suspend(const char* reason, bool invalidate = true)
    {
        if (invalidate)
        {
            cancel_pending_pairs = true;
            if (effect) effect->invalidate();
            previous_color.reset(); previous_world = 0; previous_source_frame = 0; previous_time = 0.;
            spatial_context.reset();
            generic_context.reset(); generic_generation_gap=false;
            pending_generation_skip=false;
            spatial_real_gap = false; pending_disposition = ALMetalFrameInterpolationDisposition::real_packet;
        }
        std::lock_guard lock(counters->mutex);
        if (invalidate)
        {
            ++counters->epoch;
            ++counters->recovery_epoch;
            counters->required_real={}; counters->latest_pair=0;
            counters->value.input_width=counters->value.input_height=0;
            counters->value.output_width=counters->value.output_height=0;
        }
        counters->value.state = counters->value.requested ? "suspended" : "off";
        counters->value.reason = reason;
    }
    void expireSpatialGeneration(const char* reason)
    {
        const bool had_history = previous_color || previous_world;
        if (effect) effect->invalidate();
        pending_generation_skip=false;
        previous_color.reset(); previous_world = 0; previous_source_frame = 0; previous_time = 0.;
        spatial_real_gap = false; pending_disposition = ALMetalFrameInterpolationDisposition::real_packet;
        // Only optional generation metadata retires here. Issued/copying real
        // snapshots still belong to the unchanged Surface generation/epoch.
        std::lock_guard lock(counters->mutex);
        if (had_history) ++counters->epoch;
        counters->value.state="reseed";
        counters->value.reason=reason;
    }
    bool spatialContextMatches(const ALMetalSurface& surface,
        const ALMetalFrameInterpolationPacket& packet) const noexcept
    {
        if (!packet.color_owner || !packet.color_owner->colorTexture()) return false;
        const auto& context=packet.color_owner->context;
        const auto& info=surface.info();
        return context.device && packet.color_owner->colorTexture()->nativeDevice()==device.nativeHandle() &&
            context.surface_identity==&surface && context.surface_generation==info.generation &&
            context.width==info.width && context.height==info.height &&
            context.color_format==(info.extended_dynamic_range ? ALMetalPixelFormat::rgba16_float
                : ALMetalPixelFormat::bgra8_unorm) && context.linear_display==info.extended_dynamic_range &&
            packet.camera.depth_reversed==context.reverse_z &&
            packet.camera.context==ALMetalFrameInterpolatorContext{context.surface_identity,
                context.surface_generation,context.output_epoch,context.linear_display};
    }
};

ALMetalFrameInterpolationBridge::ALMetalFrameInterpolationBridge(const ALMetalDevice& d)
    : mImpl(std::make_unique<Impl>(d)) {}
ALMetalFrameInterpolationBridge::~ALMetalFrameInterpolationBridge() { settle(false); }

bool ALMetalFrameInterpolationBridge::encode(ALMetalSurface& surface, ALMetalCommandBuffer& command,
    const ALMetalTexture& ui, const ALMetalFrameInterpolationPacket* packet, std::string* error,
    bool display_admitted, ALMetalDeferredPresenter::Ticket* presentation_ticket,
    const ALMetalInterpolationUIReplay* ui_replay)
try
{
    auto& p = *mImpl;
    struct CancelGuard { Impl& p; ALMetalSurface& s; ~CancelGuard() {
        if (p.cancel_pending_pairs) { s.cancelPendingPairs("interpolation stream reset/suspended"); p.cancel_pending_pairs=false; }
    }} cancel_guard{p, surface};
    settle(false);
    p.encoding_attempted = false;
    p.presentation_schedule = {};
    {
        std::lock_guard lock(p.counters->mutex);
        p.counters->value.requested = packet && packet->requested;
        p.counters->value.input_width=p.counters->value.input_height=0;
        p.counters->value.output_width=p.counters->value.output_height=0;
        if (!packet || !packet->requested) { p.counters->restart_required = false; p.counters->resume_after_host = 0.; }
    }
    if (!packet || !packet->requested) { p.suspend(""); return true; }
    // Snapshot the actual encoded predecessor before this packet can reset or
    // settle FX history. Retained UI redraws have a newer outer frame ID but
    // still display the source frame owned by the retained color publication.
    p.presentation_schedule.current_source_frame = packet->color_owner
        ? packet->color_owner->source_frame : 0;
    p.presentation_schedule.previous_encoded_source_frame = p.previous_color
        ? p.previous_color->source_frame : 0;
    p.presentation_schedule.retained_ui_redraw = packet->retained_ui_redraw;
    const auto visibility = surface.presentationVisibility();
    // This CA-clock anchor precedes all optional MetalFX preparation/encoding,
    // including typed generation skips and retained real-only UI redraws.
    p.presentation_schedule.ready_host_time = visibility.sampled_host_time;
    if (presentation_ticket && std::isfinite(presentation_ticket->readyHostTime()) &&
        presentation_ticket->readyHostTime()>0.)
        p.presentation_schedule.ready_host_time = presentation_ticket->readyHostTime();
    if (!visibility.known || !visibility.visible)
    { p.suspend(visibility.reason.empty() ? "actual surface visibility unknown" : visibility.reason.c_str()); return true; }
    bool restart = false, cooldown = false;
    {
        std::lock_guard lock(p.counters->mutex);
        auto& c = *p.counters;
        // Only required R is a recovery obligation. Optional G may expire
        // after R without resetting valid history or compatible real display.
        if (std::any_of(c.required_real.begin(), c.required_real.end(), [&](const auto& pending) {
            return pending.pair && std::isfinite(pending.deadline) && pending.deadline>0. &&
                visibility.sampled_host_time > pending.deadline + ALMetalPairedPresentationPolicy::callback_retirement_grace;
        }))
        {
            c.restart_required = true;
            c.value.reason = "required real callback missing after scheduled deadline and grace; cause unknown";
        }
        restart = c.restart_required;
        c.restart_required = false;
        cooldown = visibility.sampled_host_time < c.resume_after_host;
        c.value.scheduled_tail_seconds = surface.pairedPresentationTailSeconds();
    }
    if (restart) { p.suspend("recovering dropped/incomplete paired presentation (cause in diagnostics)"); return true; }
    if (cooldown) { p.suspend("paired presentation recovery cooldown"); return true; }
    if (packet->disposition == ALMetalFrameInterpolationDisposition::spatial_budget_skip ||
        packet->disposition == ALMetalFrameInterpolationDisposition::spatial_display_skip)
    {
        // This is a typed, continuity-checked omission of an optional Spatial
        // transaction, not a reconstruction failure or a new motion packet.
        // Do not cancel the shared Surface epoch: it also owns real-only UI.
        if (!packet->suspension.empty() || !p.spatialContextMatches(surface,*packet) ||
            packet->color_owner->source_frame != packet->source_frame ||
            (p.previous_color && packet->source_frame <= p.previous_source_frame) || packet->camera.world_id ||
            packet->camera.reset || !packet->camera.previous_world_id ||
            packet->motion_owner || packet->generation_credit ||
            (p.spatial_context && *p.spatial_context != packet->color_owner->context) ||
            (p.previous_color && packet->color_owner->context != p.previous_color->context))
        { p.suspend("Spatial pressure skip has invalid pose/presentation context"); return true; }
        p.spatial_context=packet->color_owner->context;
        const bool matching=p.previous_color && packet->camera.previous_world_id==p.previous_world;
        const double elapsed=matching ? packet->world_time_seconds-p.previous_time
            : double(packet->camera.delta_seconds);
        { std::lock_guard lock(p.counters->mutex); p.counters->value.last_actual_delta_seconds=elapsed; }
        const bool expired=!matching || !std::isfinite(elapsed) || elapsed<=0. || elapsed>.2;
        if (expired) p.expireSpatialGeneration("Spatial generation predecessor expired; real-only display remains valid");
        p.pending_disposition = packet->disposition;
        if (!expired)
            p.suspend(packet->disposition == ALMetalFrameInterpolationDisposition::spatial_display_skip
                ? "Deferred display full; optional Spatial generation skipped"
                : "Spatial generation budget busy; real-only display continues", false);
        return true;
    }
    if (packet->retained_ui_redraw && packet->color_owner && p.previous_color &&
        packet->color_owner->context == p.previous_color->context &&
        packet->color_owner->source_frame == p.previous_color->source_frame &&
        packet->color_owner->colorTexture()->nativeHandle() == p.previous_color->colorTexture()->nativeHandle())
    { p.suspend("UI redraw: no new real world", false); return true; }
    if (!packet->suspension.empty()) { p.suspend(packet->suspension.c_str()); return true; }
    if (!packet->color_owner || !packet->motion_owner || !packet->generation_credit ||
        !packet->color_owner->colorTexture() || !packet->motion_owner->colorTexture(0) ||
        !packet->motion_owner->colorTexture(2))
    { p.suspend("no coherent admitted real motion packet"); return true; }
    const auto* color = packet->color_owner->colorTexture();
    const auto* motion = packet->motion_owner->colorTexture(0);
    const auto* depth = packet->motion_owner->colorTexture(2);
    ALMetalFrameInterpolatorDescriptor descriptor;
    descriptor.input_width = motion->width(); descriptor.input_height = motion->height();
    descriptor.output_width = color->width(); descriptor.output_height = color->height();
    descriptor.color_format = descriptor.output_format = color->descriptor().format;
    descriptor.depth_format = depth->descriptor().format;
    // Production UI is applied exactly after world interpolation. The native
    // composited-UI unblending route cannot reconstruct our translucent UI.
    descriptor.composited_ui = ui_replay == nullptr;
    const bool spatial=packet->disposition==ALMetalFrameInterpolationDisposition::spatial_real_packet;
    bool hard_spatial_reset=false;
    bool hard_generic_reset=false;
    if (spatial)
    {
        if (!p.spatialContextMatches(surface,*packet))
        { p.suspend("Spatial motion has invalid presentation context"); return true; }
        hard_spatial_reset=packet->camera.reset ||
            (p.spatial_context && *p.spatial_context!=packet->color_owner->context);
        if (hard_spatial_reset) p.suspend("Spatial pose/presentation context reset");
        p.spatial_context=packet->color_owner->context;
    }
    else
    {
        hard_generic_reset=packet->camera.reset ||
            (p.generic_context && *p.generic_context!=packet->color_owner->context) ||
            (p.previous_color && p.previous_color->context!=packet->color_owner->context);
        if (hard_generic_reset) p.suspend("real pose/presentation context reset");
        p.generic_context=packet->color_owner->context;
        if (p.effect && p.effect->stats().gpu_failures!=p.gpu_failures)
        {
            p.gpu_failures=p.effect->stats().gpu_failures;
            p.suspend("previous interpolation command failed");
            p.generic_context=packet->color_owner->context;
        }
        if (!display_admitted)
        {
            // Temporal/Aurora motion can advance without an optional FX call.
            // Keep the actual FX predecessor; the next mismatching motion
            // predecessor requires a generation seed, never a fabricated pair.
            p.generic_generation_gap=true;
            std::lock_guard lock(p.counters->mutex);
            p.counters->value.state="display skipped";
            p.counters->value.reason="display admission denied; optional generation not encoded";
            return true;
        }
    }
    const auto deny_generation = [&](const char* reason) {
        p.pending_generation_skip=true;
        if (!spatial) p.generic_generation_gap=true;
        std::lock_guard lock(p.counters->mutex);
        p.counters->value.state="generation skipped";
        p.counters->value.reason=reason;
        return true;
    };
    if (ui_replay && !ui_replay->lifetime)
        return deny_generation(ui_replay->unavailable_reason);
    if (presentation_ticket && (!display_admitted ||
        !std::isfinite(presentation_ticket->readyHostTime()) || presentation_ticket->readyHostTime()<=0.))
        return deny_generation("required real snapshot reservation is unavailable; optional generation not encoded");
    // A real stream may restart its world serial. Only the exact retained
    // backing check above identifies a UI redraw; an ID collision alone must
    // not suppress a new stream's reset/epoch transaction.
    std::string local;
    if (!p.effect) p.effect = ALMetalFrameInterpolator::create(p.device, &local);
    if (!p.effect) { p.suspend(local.c_str()); return true; }
    ALMetalFrameInterpolatorRequirements requirements;
    if (!p.effect->prepare(descriptor, requirements, &local)) { p.suspend(local.c_str()); return true; }
    if (p.effect->stats().gpu_failures != p.gpu_failures)
    {
        p.gpu_failures = p.effect->stats().gpu_failures;
        p.suspend("previous interpolation command failed");
    }
    {
        std::lock_guard lock(p.counters->mutex);
        p.counters->value.input_width=descriptor.input_width;
        p.counters->value.input_height=descriptor.input_height;
        p.counters->value.output_width=descriptor.output_width;
        p.counters->value.output_height=descriptor.output_height;
    }
    auto frame = packet->camera;
    const bool native_history_valid = p.effect->stats().history_valid;
    if (!native_history_valid)
    {
        if (!spatial && p.previous_color && !hard_generic_reset) p.generic_generation_gap=true;
    }
    const bool reset = frame.reset || !p.previous_color || !native_history_valid ||
        p.previous_color->context != packet->color_owner->context ||
        frame.previous_world_id != p.previous_world;
    const bool compatible_generation_reset = !spatial && p.generic_generation_gap && !hard_generic_reset;
    frame.reset = reset;
    const auto previous = reset ? packet->color_owner : p.previous_color;
    if (!reset) frame.delta_seconds = float(packet->world_time_seconds - p.previous_time);
    if (spatial)
    { std::lock_guard lock(p.counters->mutex); p.counters->value.last_actual_delta_seconds=frame.delta_seconds; }
    // A generation reset grants no alternate time operand. Even its seed
    // requires the actual finite, positive predecessor interval within 200ms.
    if (!std::isfinite(frame.delta_seconds) || frame.delta_seconds <= 0.f || frame.delta_seconds > .2f)
    {
        if (spatial) p.expireSpatialGeneration("Spatial generation interval expired; waiting for a fresh actual seed interval");
        else p.suspend("real-world time discontinuity");
        return true;
    }
    // Produce optional output offscreen. Native drawables are acquired later;
    // their availability must not prevent the effect from forming a coherent
    // real-frame history. Copy readiness, content and native-tail proof decide
    // whether that output can actually be displayed.
    if (!p.pool) p.pool = ALMetalRenderTargetPool::create(p.device, 256ULL*1024*1024);
    if (!p.pool) { p.suspend("generated target pool unavailable"); return true; }
    ALMetalRenderTargetDescriptor target;
    target.width = descriptor.output_width; target.height = descriptor.output_height;
    target.colors[0].format = descriptor.output_format;
    target.colors[0].shader_read = true;
    target.colors[0].shader_write = alMetalHasUsage(requirements.output_usage, ALMetalTextureUsage::shader_write);
    if (ui_replay)
    {
        target.depth_stencil_format = ui_replay->depth_format;
        target.depth_stencil_shader_read = ui_replay->depth_format != ALMetalPixelFormat::invalid;
    }
    target.label = target.colors[0].label = "Alchemy experimental interpolated display frame";
    std::shared_ptr<ALMetalRenderTarget> output = p.pool->acquire(target, &local, command.resourceUsePlan());
    if (!output) { p.suspend(local.c_str()); return true; }
    auto consumers = std::make_shared<Impl::Consumers>();
    consumers->current = *packet; consumers->previous = previous; consumers->output = output;
    consumers->producer_identity = command.nativeIdentity();
    if (ui_replay) consumers->ordered_ui = ui_replay->lifetime;
    if (!command.retainUntilCompletion(consumers, &local)) { p.suspend(local.c_str()); return true; }
    ALMetalFrameInterpolatorInputs inputs{color, previous->colorTexture(), depth, motion,
        ui_replay ? nullptr : &ui,
        output->colorTexture(0)};
    p.encoding_attempted = true;
    if (!p.effect->encode(command, descriptor, inputs, frame, p.encoding, &local))
    {
        p.suspend(local.c_str());
        if (error) *error = local;
        // These failures are explicit pre-encode rejection paths. Unsupported
        // packets remain real-only. A partially encoded/opaque native failure
        // must instead abandon this complete UI command.
        switch (p.effect->lastFailure())
        {
        case ALMetalFrameInterpolatorFailure::unsupported_device:
        case ALMetalFrameInterpolatorFailure::invalid_descriptor:
        case ALMetalFrameInterpolatorFailure::unsupported_format:
        case ALMetalFrameInterpolatorFailure::creation_failed:
        case ALMetalFrameInterpolatorFailure::unsupported_usage:
        case ALMetalFrameInterpolatorFailure::incompatible_texture:
        case ALMetalFrameInterpolatorFailure::invalid_pair:
        case ALMetalFrameInterpolatorFailure::retention_failed:
            return true;
        default: return false;
        }
    }
    p.consumers = std::move(consumers);
    // A real-only world intervened. Ingest this coherent admitted predecessor
    // pair, but never display its older midpoint after that real world.
    p.presentation_ready = p.encoding.interpolation_ready && !p.spatial_real_gap;
    p.minimum_duration = p.presentation_ready ? double(frame.delta_seconds)*.5 : 0.;
    {
        std::lock_guard lock(p.counters->mutex);
        if (reset) {
            ++p.counters->epoch;
            if (spatial ? hard_spatial_reset : !compatible_generation_reset)
            {
                p.cancel_pending_pairs = true;
                ++p.counters->recovery_epoch;
                p.counters->required_real={}; p.counters->latest_pair=0;
            }
        }
        p.consumers->observation->epoch = p.counters->recovery_epoch;
        p.consumers->observation->desired_interval = p.minimum_duration;
        p.counters->value.state = p.presentation_ready ? "awaiting presentation" :
            p.encoding.interpolation_ready ? "history ingestion" : "warmup";
        p.counters->value.reason = p.presentation_ready ? "" : p.encoding.interpolation_ready
            ? "generated midpoint withheld after an intervening real-only presentation"
            : "two real-only seed calls after reset";
    }
    return true;
}
catch (const std::bad_alloc&)
{
    mImpl->suspend("allocation failure");
    if (error) *error = "Interpolation OOM";
    return !mImpl->encoding_attempted;
}

const ALMetalTexture* ALMetalFrameInterpolationBridge::generated() const noexcept
{
    return mImpl->presentation_ready && mImpl->consumers
        ? mImpl->consumers->output->colorTexture(0) : nullptr;
}
double ALMetalFrameInterpolationBridge::halfInterval() const noexcept { return mImpl->minimum_duration; }
ALMetalRealPresentationSchedule ALMetalFrameInterpolationBridge::presentationSchedule() const
{
    auto schedule = mImpl->presentation_schedule;
    // encode may reset/suspend history after stamping readiness. Publish that
    // final content epoch, without replacing the pre-encode content operands.
    std::lock_guard lock(mImpl->counters->mutex);
    schedule.content_epoch = mImpl->counters->epoch;
    return schedule;
}

std::shared_ptr<const void> ALMetalFrameInterpolationBridge::presentationOwner() const noexcept
{ return mImpl->consumers; }
ALMetalRenderTarget* ALMetalFrameInterpolationBridge::generatedUIOutput(ALMetalCommandBuffer& command) noexcept
{
    auto& p = *mImpl;
    if (!p.presentation_ready || !p.consumers || command.isCommitted() ||
        p.consumers->producer_identity != command.nativeIdentity()) return nullptr;
    return p.consumers->output.get();
}

std::shared_ptr<const ALMetalRenderTarget> ALMetalFrameInterpolationBridge::generatedOwner() const noexcept
{ return mImpl->presentation_ready && mImpl->consumers ? mImpl->consumers->output : nullptr; }

ALMetalSurface::PairObserver ALMetalFrameInterpolationBridge::pairObserver()
{
    auto owner = mImpl->consumers ? mImpl->consumers->observation : std::make_shared<Impl::Observation>();
    auto counters = mImpl->counters;
    if (!mImpl->consumers)
    { std::lock_guard lock(counters->mutex); if (!counters->value.requested) return {}; owner->epoch=counters->recovery_epoch; }
    return [owner, counters](const ALMetalSurfacePairEvent& event) {
        std::lock_guard lock(counters->mutex);
        auto& c = *counters; auto& value = c.value;
        const bool current = owner->epoch == c.recovery_epoch && !event.old_epoch;
        owner->observed_mask |= event.observed_mask;
        if (current && (owner->observed_mask & 2u)) c.retireReal(event.pair_id);
        const auto failure_details = [&] {
            return std::string(current ? "" : "old epoch: ") + event.reason +
                " [native status="+std::to_string(event.native_command_status)+
                ", error="+std::to_string(event.native_error_code)+
                ", visible-known/value="+std::to_string(event.visibility.known)+"/"+std::to_string(event.visibility.visible)+
                ", visibility-age="+std::to_string(event.visibility_age_seconds)+
                ", GPU-start/end="+std::to_string(event.gpu_start_time)+"/"+std::to_string(event.gpu_end_time)+"]";
        };
        if (!current) ++value.old_epoch_callbacks;
        if (event.kind == ALMetalSurfacePairEventKind::optionalExpired)
        { owner->observed_mask |= event.expected_mask & 1u; return; }
        if (event.kind == ALMetalSurfacePairEventKind::skipped)
        {
            // Intentional retirement is terminal without manufacturing a
            // positive callback. A delayed scheduled observer must not re-arm R.
            owner->observed_mask |= 2u;
            // Display pressure must not invalidate successfully committed
            // real-input/MetalFX history or restart its two seed calls.
            if (current) { c.retireReal(event.pair_id); value.state = "display skipped"; value.reason = event.reason; }
            return;
        }
        if (event.kind == ALMetalSurfacePairEventKind::scheduled)
        {
            const bool real_terminal = (owner->observed_mask & 2u) != 0;
            if (current && !real_terminal && !c.watchReal(event.pair_id, event.real_deadline))
            { c.restart_required=true; value.reason="required real watchdog capacity exceeded"; }
            if (current && event.pair_id >= c.latest_pair)
            {
                c.latest_pair = event.pair_id;
                value.last_gpu_completion_time = event.gpu_completion_time;
                value.last_request_time = event.request_time;
                value.generated_deadline = event.generated_deadline;
                value.real_deadline = event.real_deadline;
                value.requested_real_deadline = event.requested_real_deadline;
                value.scheduled_real_lateness = event.real_lateness;
                value.copy_readiness_at_request = event.gpu_readiness_proven;
                value.producer_complete_at_request = event.producer_complete;
                value.native_status_at_request = event.native_command_status;
                // Callback delivery can race an earlier presented callback.
                if (!real_terminal)
                    value.state = "awaiting presentation";
            }
            return;
        }
        if (event.kind == ALMetalSurfacePairEventKind::cancelled ||
            event.kind == ALMetalSurfacePairEventKind::gpuFailed)
        {
            ++value.cancelled;
            value.last_failure=failure_details();
            if (current) { c.restart_required=true; c.retireReal(event.pair_id); value.reason=event.reason; }
            return;
        }
        const bool generated = event.kind == ALMetalSurfacePairEventKind::generatedPresented;
        owner->observed_mask |= generated ? 1u : 2u;
        if (current && !generated) c.retireReal(event.pair_id);
        const double time = event.presented_time;
        if (!std::isfinite(time) || time <= 0.)
        {
            ++value.dropped;
            if (current) {
                value.reason=event.visibility.known && !event.visibility.visible
                    ? "drawable unpresented; actual surface was not visible"
                    : "drawable unpresented; cause unknown (not attributed to compositor)";
                value.last_failure=value.reason+"; "+failure_details();
                // G is optional. Its terminal nonpositive callback retires
                // that observation without cancelling R or committed history.
                if (!generated)
                {
                    c.restart_required=true; c.retireReal(event.pair_id);
                    c.resume_after_host=event.request_time+.25;
                    value.state="suspended";
                }
            }
            if (!generated) return;
        }
        else if (generated) { ++value.generated_presented; owner->generated_time=time; }
        else { ++value.real_presented; owner->real_time=time; }
        if (current && event.pair_id >= c.latest_pair && owner->real_time>0.)
        {
            c.latest_pair=event.pair_id;
            value.last_generated_time=owner->generated_time; value.last_real_time=owner->real_time;
            const bool positive_pair = (event.expected_mask & 1u) != 0 &&
                owner->generated_time>0. && owner->real_time>0.;
            value.last_pair_interval=positive_pair ? owner->real_time-owner->generated_time : 0.;
            value.desired_pair_interval=positive_pair ? owner->desired_interval : 0.;
            // Actual timestamps are retained. The owner-visible run must still
            // qualify cadence against its actual refresh period; positive order
            // alone is no longer labelled active/pacing-qualified.
            value.state=positive_pair ? "generated (cadence pending visible check)" : "real-only presentation observed";
            value.reason=positive_pair
                ? "fixed presentation target; cadence and latency require visible measurement"
                : "fixed presentation target; optional generated presentation omitted or unpresented";
            if (positive_pair && value.last_pair_interval<=0.)
            { c.restart_required=true; value.state="suspended"; value.reason="paired drawable order failed"; }
        }
    };
}

std::function<void(double)> ALMetalFrameInterpolationBridge::presentedHandler(bool)
{
    auto counters=mImpl->counters;
    { std::lock_guard lock(counters->mutex); if (!counters->value.requested) return {}; }
    return [counters](double time) {
        std::lock_guard lock(counters->mutex);
        if (std::isfinite(time) && time>0.) ++counters->value.real_presented;
        else ++counters->value.dropped;
    };
}

void ALMetalFrameInterpolationBridge::settle(bool committed, const std::string* failure,
    bool presentation_admitted) noexcept
{
    auto& p = *mImpl;
    if (!p.encoding.ticket)
    {
        std::lock_guard lock(p.counters->mutex);
        if (committed && p.counters->value.requested)
        {
            ++p.counters->value.real_submitted;
            if (p.pending_generation_skip && presentation_admitted) p.spatial_real_gap=true;
            if (p.pending_disposition == ALMetalFrameInterpolationDisposition::spatial_budget_skip ||
                p.pending_disposition == ALMetalFrameInterpolationDisposition::spatial_display_skip)
            {
                if (presentation_admitted) p.spatial_real_gap = true;
                if (p.pending_disposition == ALMetalFrameInterpolationDisposition::spatial_budget_skip)
                    ++p.counters->value.spatial_budget_skipped;
                else ++p.counters->value.spatial_display_skipped;
            }
        }
        p.pending_disposition = ALMetalFrameInterpolationDisposition::real_packet;
        p.pending_generation_skip = false;
        p.presentation_ready = false;
        return;
    }
    std::string submission_error;
    if (committed && p.effect->submitted(p.encoding.ticket,&submission_error))
    {
        p.previous_color = p.consumers->current.color_owner;
        p.previous_world = p.consumers->current.camera.world_id;
        p.previous_source_frame = p.consumers->current.source_frame;
        p.previous_time = p.consumers->current.world_time_seconds;
        p.spatial_real_gap = false; // Only actual producer commitment retires the gap.
        p.generic_generation_gap = false;
        std::lock_guard lock(p.counters->mutex);
        ++p.counters->value.real_submitted;
        if (p.encoding.interpolation_ready)
        {
            ++p.counters->value.generated_encoded;
            if (p.presentation_ready) ++p.counters->value.generated_submitted;
            else ++p.counters->value.generated_withheld;
        }
    }
    else
    {
        p.effect->abandon(p.encoding.ticket);
        p.suspend(!submission_error.empty() ? submission_error.c_str() :
            failure && !failure->empty() ? failure->c_str() : "interpolation/UI command did not commit");
    }
    p.encoding = {}; p.consumers.reset(); p.minimum_duration = 0.; p.presentation_ready = false;
}
ALMetalFrameInterpolationStatus ALMetalFrameInterpolationBridge::status() const
{
    std::lock_guard lock(mImpl->counters->mutex); return mImpl->counters->value;
}
