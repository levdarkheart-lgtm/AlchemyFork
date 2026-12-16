/**
 * @file altoolbarautohideclock.h
 * @brief Per-toolbar animation elapsed time, independent of idle-only ticks.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#pragma once

#include <algorithm>
#include <cmath>
#include <optional>

class ALToolbarAutoHideClock final
{
public:
    // Sample only when this toolbar's animation is actually updated. The
    // existing half-life curve must consume the entire interval since that
    // update, even if input/network idle ticks occurred without drawing UI.
    float advance(double now_seconds, double half_life_seconds) noexcept
    {
        if (!std::isfinite(now_seconds) || now_seconds < 0.)
        {
            reset();
            return 0.f;
        }
        const auto previous = mLastUpdate;
        mLastUpdate = now_seconds;
        if (!previous || now_seconds <= *previous) return 0.f;
        const double elapsed = now_seconds - *previous;
        if (!std::isfinite(elapsed) || !std::isfinite(half_life_seconds) || half_life_seconds <= 0.)
            return 0.f;
        return static_cast<float>(std::clamp(1. - std::exp2(-elapsed / half_life_seconds), 0., 1.));
    }

    void reset() noexcept { mLastUpdate.reset(); }

private:
    std::optional<double> mLastUpdate;
};
