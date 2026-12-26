/**
 * @file aloriginalcadence.h
 * @brief Clock input for AutoFPS, independent of application recorder ticks.
 * SPDX-License-Identifier: LGPL-2.1-only
 */
#pragma once

#include <cmath>

// Preserve the recorder's exponential smoothing, once per confirmed original.
// Completion may be observed on a service tick. Only a rendering iteration
// with current avatar costs may consume that sample, and only once.
class ALOriginalCadence
{
public:
    void confirm(double time, bool foreground, unsigned periods) noexcept
    {
        if (!foreground || !std::isfinite(time) || time <= 0. || !periods)
        {
            *this = {};
            return;
        }
        if (time <= last) return;
        if (last)
        {
            const double interval = time - last;
            smoothed = smoothed ? smoothed + (interval - smoothed) / periods : interval;
            ready = true;
        }
        last = time;
    }

    double consume(bool rendered) noexcept
    {
        if (!rendered || !ready) return 0.;
        ready = false;
        return smoothed;
    }

private:
    double last = 0., smoothed = 0.;
    bool ready = false;
};
