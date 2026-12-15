/**
 * @file almetalpairedpresentationpolicy.h
 * @brief Pure host-deadline policy for opt-in paired presentation.
 * Copyright (C) 2026, Alchemy Viewer Project
 * SPDX-License-Identifier: LGPL-2.1-only
 */
#pragma once
#include <algorithm>
#include <cmath>

struct ALMetalPairedPresentationPolicy
{
    struct Deadlines { double generated = 0., real = 0.; };
    static constexpr double scheduling_lead = .001;
    static constexpr double maximum_half_interval = .1;
    static constexpr double maximum_future_lead = .5;
    static constexpr double callback_retirement_grace = .5;
    double previous_real_deadline = 0.;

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
