/**
 * @file alrenderframerate.h
 * @brief CPU-submitted render transactions per elapsed wall second.
 * SPDX-License-Identifier: LGPL-2.1-only
 */
#pragma once

#include <cmath>
#include <cstdint>
#include <limits>

// The clock and submitted-frame delta belong to the caller. Event-loop turns
// and callback demand add no frames. Later present drops/deadline misses do not
// undo CPU submission; GPU completion, scanout and world freshness are separate.
// A fixed-size wall-time window keeps this independent of how often idle runs.
class ALRenderFrameRate final
{
public:
    static constexpr double window_seconds = 0.25;

    void reset() noexcept { *this = {}; }

    double update(double now, std::uint64_t submitted = 0) noexcept
    {
        if (!std::isfinite(now) || now < 0.)
        {
            reset();
            return 0.;
        }
        if (!mStarted || now < mLastTime)
        {
            // The first observation establishes a time origin. No elapsed
            // interval exists in which to place an earlier submission.
            mStarted = true;
            mStart = mLastTime = now;
            mFrames = 0;
            mRate = 0.;
            return mRate;
        }
        mLastTime = now;
        const auto room = std::numeric_limits<std::uint64_t>::max() - mFrames;
        mFrames += submitted > room ? room : submitted;
        const double elapsed = now - mStart;
        if (elapsed >= window_seconds)
        {
            mRate = static_cast<double>(mFrames) / elapsed;
            mFrames = 0;
            mStart = now;
        }
        return mRate;
    }

private:
    bool mStarted = false;
    double mStart = 0., mLastTime = 0., mRate = 0.;
    std::uint64_t mFrames = 0;
};
