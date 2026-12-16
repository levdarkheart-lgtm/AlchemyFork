/**
 * @file almetalpairedpresentationpolicy.h
 * @brief Pure host-deadline policy for opt-in paired presentation.
 * Copyright (C) 2026, Alchemy Viewer Project
 * SPDX-License-Identifier: LGPL-2.1-only
 */
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>

// Immutable real-world identity and the CA host-clock observation made when
// its UI is ready, before any optional interpolation encoding. UI redraw serials
// are not world-content identities.
struct ALMetalRealPresentationSchedule
{
    double ready_host_time = 0.;
    std::uint64_t content_epoch = 0, current_source_frame = 0, previous_encoded_source_frame = 0;
    bool retained_ui_redraw = false;
};

struct ALMetalPairedPresentationPolicy
{
    struct Deadlines { double generated = 0., real = 0.; };
    static constexpr double scheduling_lead = .001;
    static constexpr double maximum_half_interval = .1;
    static constexpr double maximum_future_lead = .5;
    static constexpr double callback_retirement_grace = .5;
    // Engineering allowance after real UI readiness, not a measured cure or a
    // bound on earlier rendering, native acquisition, GPU or display latency.
    static constexpr double real_latency_budget = .050;
    struct IssuedState
    {
        double last_native_deadline = 0.;
        std::uint64_t content_epoch = 0, source_frame = 0;
    };
    struct RealFirstDeadlines
    {
        double requested_real = 0., generated = 0., real = 0.;
        // Scheduled excess over the fixed target; actual display lateness is
        // observable only from the native presented callback.
        double real_lateness = 0.;
        bool generated_selected = false;
    };
    double previous_real_deadline = 0.;

    // The Surface decides by the fixed generated opportunity deadline within
    // R's unchanged target, and updates content only after irreversible issue.
    // This helper neither waits for generated work nor mutates either state.
    static double generatedDecisionTime(const ALMetalRealPresentationSchedule& schedule, double half_interval) noexcept
    {
        if (!std::isfinite(schedule.ready_host_time) || schedule.ready_host_time <= 0. ||
            !std::isfinite(half_interval) || half_interval <= 0. || half_interval > maximum_half_interval) return 0.;
        return schedule.ready_host_time + real_latency_budget - half_interval - scheduling_lead;
    }

    static bool planRealFirst(double now, const ALMetalRealPresentationSchedule& schedule,
        const IssuedState& issued, bool generated_copied, double half_interval,
        RealFirstDeadlines& result) noexcept
    {
        result = {};
        if (!std::isfinite(now) || now <= 0. || !std::isfinite(schedule.ready_host_time) ||
            schedule.ready_host_time <= 0. || schedule.ready_host_time > now ||
            !std::isfinite(issued.last_native_deadline) || issued.last_native_deadline < 0.) return false;
        const bool same_epoch = schedule.content_epoch != 0 && schedule.content_epoch == issued.content_epoch;
        // A generation-only reseed can change content_epoch while compatible
        // real presentation survives. Only a hard Surface/context reset clears
        // the issued source barrier; equal-source UI redraws remain valid.
        if (schedule.current_source_frame && issued.source_frame &&
            schedule.current_source_frame < issued.source_frame) return false;

        const double requested = schedule.ready_host_time + real_latency_budget;
        const double real = std::max({requested, now + scheduling_lead,
            issued.last_native_deadline + scheduling_lead});
        if (!std::isfinite(requested) || requested <= schedule.ready_host_time ||
            !std::isfinite(real) || real <= now || real <= issued.last_native_deadline ||
            real - now > maximum_future_lead) return false;
        result.requested_real = requested;
        result.real = real;
        result.real_lateness = real - requested;

        // Native FX continuity A->C is independent of display eligibility. If
        // real B has already issued after A, never replay the A->C midpoint.
        if (generated_copied && !schedule.retained_ui_redraw && same_epoch && issued.source_frame &&
            schedule.previous_encoded_source_frame == issued.source_frame &&
            schedule.current_source_frame > schedule.previous_encoded_source_frame &&
            std::isfinite(half_interval) && half_interval > 0. && half_interval <= maximum_half_interval)
        {
            const double generated = requested - half_interval;
            if (std::isfinite(generated) && generated >= now + scheduling_lead &&
                generated > issued.last_native_deadline)
            {
                result.generated = generated;
                result.generated_selected = true;
            }
        }
        return true;
    }

    // Deferred late-copy opportunity: this clock is the successful R-copy
    // completion observation, not UI submission or a whole-frame timestamp.
    static double copyReadyDecisionTime(double real_ready, double half_interval) noexcept
    {
        if (!std::isfinite(real_ready) || real_ready <= 0. || !std::isfinite(half_interval) ||
            half_interval <= 0. || half_interval > maximum_half_interval) return 0.;
        return real_ready + real_latency_budget - half_interval - scheduling_lead;
    }
    static bool planCopyReady(double now, double real_ready,
        const ALMetalRealPresentationSchedule& schedule, const IssuedState& issued,
        bool generated_copied, double half_interval, RealFirstDeadlines& result) noexcept
    {
        result = {};
        if (!std::isfinite(now) || now <= 0. || !std::isfinite(real_ready) || real_ready <= 0. ||
            real_ready > now || !std::isfinite(issued.last_native_deadline) || issued.last_native_deadline < 0. ||
            (schedule.current_source_frame && issued.source_frame && schedule.current_source_frame < issued.source_frame)) return false;
        result.requested_real = real_ready + real_latency_budget; // Maximum additional owner hold.
        result.real = std::max(now + scheduling_lead, issued.last_native_deadline + scheduling_lead);
        if (!std::isfinite(result.requested_real) || result.requested_real <= real_ready ||
            !std::isfinite(result.real) || result.real <= now || result.real <= issued.last_native_deadline ||
            result.real - now > maximum_future_lead) return false;
        if (generated_copied && !schedule.retained_ui_redraw && schedule.content_epoch &&
            schedule.content_epoch == issued.content_epoch && issued.source_frame &&
            schedule.previous_encoded_source_frame == issued.source_frame &&
            schedule.current_source_frame > issued.source_frame && std::isfinite(half_interval) &&
            half_interval > 0. && half_interval <= maximum_half_interval)
        {
            const double real = result.real + half_interval;
            if (std::isfinite(real) && real <= result.requested_real)
            { result.generated = result.real; result.real = real; result.generated_selected = true; }
        }
        result.real_lateness = std::max(0., result.real - result.requested_real);
        return true;
    }

    void reset() noexcept { previous_real_deadline = 0.; }
    static bool unobservedRetirementDue(double now, double last_deadline,
        bool gpu_complete, bool both_callbacks_observed) noexcept
    {
        return gpu_complete && !both_callbacks_observed && std::isfinite(now) &&
            std::isfinite(last_deadline) && last_deadline > 0. &&
            now > last_deadline + callback_retirement_grace;
    }
    bool plan(double now, double half_interval, Deadlines& result) noexcept
    {
        result = {};
        if (!std::isfinite(now) || now <= 0. || !std::isfinite(half_interval) ||
            half_interval <= 0. || half_interval > maximum_half_interval ||
            !std::isfinite(previous_real_deadline) || previous_real_deadline < 0.) return false;
        const double generated = std::max(now + scheduling_lead,
            previous_real_deadline == 0. ? 0. : previous_real_deadline + half_interval);
        const double real = generated + half_interval;
        if (!std::isfinite(generated) || !std::isfinite(real) || generated <= now ||
            real <= generated || real - now > maximum_future_lead) return false;
        result = {generated, real};
        previous_real_deadline = real;
        return true;
    }
};
