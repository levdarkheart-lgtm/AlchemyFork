/**
 * @file alimpostorangle.h
 * @brief View-dependent orientation of an avatar impostor.
 * $LicenseInfo:firstyear=2026&license=viewerlgpl$
 * Copyright (C) 2026, Alchemy Viewer Project
 * Licensed under the GNU Lesser General Public License version 2.1 only.
 * $/LicenseInfo$
 */
#pragma once

#include <cmath>
#include <limits>
#include <numbers>

struct ALImpostorAngle
{
    float yaw = std::numeric_limits<float>::quiet_NaN();
    float weightedPitch = 0.f;
    float weight = 0.f;

    bool changedFrom(const ALImpostorAngle& baked, float threshold) const noexcept
    {
        constexpr float pi = std::numbers::pi_v<float>;
        if (!(std::abs(yaw) <= pi && std::abs(baked.yaw) <= pi && std::isfinite(threshold)))
        {
            return true;
        }

        // Choose the closest atan2 representative to the last successful bake.
        // At an exact half-turn retain the original sign. Each sample has its
        // own weight, so the weighted difference has no fixed wrapping period.
        float current = yaw;
        const float delta = yaw - baked.yaw;
        if (delta > pi)
        {
            current -= 2.f * pi;
        }
        else if (delta < -pi)
        {
            current += 2.f * pi;
        }

        // Keep the strict comparison. Unordered inputs also request a refresh.
        return !(std::abs(current * weight - baked.yaw * baked.weight) <= threshold &&
                 std::abs(weightedPitch - baked.weightedPitch) <= threshold &&
                 std::abs(weight - baked.weight) <= threshold);
    }
};
