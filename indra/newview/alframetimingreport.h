/**
 * @file alframetimingreport.h
 * @brief Current graphical timing snapshot for LLStats.getPerfData.
 * SPDX-License-Identifier: LGPL-2.1-only
 */
#pragma once

#include "../almetal/almetalframetiming.h"
#include "llsd.h"

// Empty fields are unavailable. Keep numeric payloads finite even at startup,
// after a discontinuity or when a particular graphical stream has stalled.
inline LLSD frameTimingReport(const ALMetalFrameTiming::Snapshot& timing)
{
    LLSD out = LLSD::emptyMap();
    auto put = [&](const char* key, double value)
    {
        if (std::isfinite(value)) out[key] = value;
    };
    put("fps", timing.rate());
    put("frame_time_ms", timing.meanMS());
    put("frame_time_median_ms", timing.medianMS());
    put("frame_time_jitter_ms", timing.jitterMS());
    put("frametime_95th_ms", timing.frame_p95 * 1000.);
    put("frametime_99th_ms", timing.frame_p99 * 1000.);
    put("frametime_stddev_ms", timing.frame_stddev * 1000.);
    put("jitter_95th_ms", timing.jitter_p95 * 1000.);
    put("jitter_99th_ms", timing.jitter_p99 * 1000.);
    put("jitter_stddev_ms", timing.jitter_stddev * 1000.);
    put("jitter_cumulative_ms", timing.cumulative_jitter * 1000.);
    put("normalized_jitter_session", timing.normalized_session);
    put("normalized_jitter_period", timing.normalized_period);
    put("normalized_frametime_variation", timing.normalized_variation);
    put("frame_time_jitter_events_per_minute", timing.events_per_minute);
    put("frame_time_jitter_events_last_minute", timing.events_last_minute);
    if (std::isfinite(timing.cumulative_jitter)) put("frametime_jitter_events", timing.events);
    out["intervals"] = static_cast<LLSD::Integer>(timing.interval_samples);
    out["clipped"] = timing.clipped;
    return out;
}
