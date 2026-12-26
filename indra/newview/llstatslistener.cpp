/**
 * @file llstatslistener.cpp
 * @brief EventAPI interface for querying performance statistics
 *
 * $LicenseInfo:firstyear=2026&license=viewerlgpl$
 * Second Life Viewer Source Code
 * Copyright (C) 2026, Linden Research, Inc.
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation;
 * version 2.1 of the License only.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA  02110-1301  USA
 *
 * Linden Research, Inc., 945 Battery Street, San Francisco, CA  94111  USA
 * $/LicenseInfo$
 */

#include "llstatslistener.h"

#include "llinventorymodel.h"
#include "llinventorymodelbackgroundfetch.h"
#include "llimagegl.h"
#include "llviewerstats.h"
#include "alframetimingreport.h"

namespace
{
template <typename STAT, typename EXTRACTOR>
LLSD collectPeriodArray(LLTrace::PeriodicRecording& recording,
                        size_t num_periods,
                        const STAT& stat,
                        EXTRACTOR extractor)
{
    LLSD values = LLSD::emptyArray();
    for (size_t i = 1; i <= num_periods; ++i)
    {
        LLTrace::Recording& period = recording.getPrevRecording(i);
        if (period.hasValue(stat))
        {
            values.append((F64)extractor(period, stat));
        }
    }
    return values;
}

template <typename STAT, typename EXTRACTOR>
void setPeriodArray(LLSD& out,
                    const char* key,
                    LLTrace::Recording& last,
                    LLTrace::PeriodicRecording& recording,
                    size_t num_periods,
                    const STAT& stat,
                    EXTRACTOR extractor)
{
    if (last.hasValue(stat))
    {
        out[key] = collectPeriodArray(recording, num_periods, stat, extractor);
    }
}
}

LLStatsListener::LLStatsListener()
    : LLEventAPI("LLStats", "Query performance statistics")
{
    add("getPerfData",
        "Get performance data from the frame recording buffer, plus texture memory\n"
        "and inventory loading timing information.\n"
        "Reply contains [\"stats\"] with nested group maps.",
        &LLStatsListener::getPerfData,
        llsd::map("reply", LLSD()));
}

void LLStatsListener::getPerfData(LLSD const & evt)
{
    LLEventAPI::Response response(LLSD(), evt);

    // get_frame_recording() is a PeriodicRecording with 200 periods
    LLTrace::PeriodicRecording& recording = LLTrace::get_frame_recording();
    LLTrace::Recording& last = recording.getLastRecording();

    size_t num_periods = recording.getNumRecordedPeriods();
    F64 total_duration = recording.getDuration().value();

    LLSD stats;
    stats["total_periods_duration"] = total_duration;
    stats["num_periods"] = (LLSD::Integer)num_periods;

    LLSD frametime;

    // Keep legacy array keys and newest-first LLTrace period ordering.
    // These are held graphical readings, never a count of application ticks.
    // A period without a valid observation does not fabricate a zero.
    using Metric = LLViewerStats::Metric;
    using namespace LLStatViewer;
    auto series = [&](const char* key, Metric metric, const auto& handle)
    {
        LLSD values = LLSD::emptyArray();
        const U32 bit = 1u << static_cast<U32>(metric);
        for (size_t i = 1; i <= num_periods; ++i)
        {
            auto& period = recording.getPrevRecording(i);
            if (!period.hasValue(TIMING_VALIDITY) || !period.hasValue(handle) ||
                !(period.getLastValue(TIMING_VALIDITY) & bit)) continue;
            const F64 value = (F64)period.getLastValue(handle);
            if (std::isfinite(value)) values.append(value);
        }
        frametime[key] = values;
    };
    series("fps", Metric::Displayed, PRESENTED_FPS);
    frametime["displayed_fps"] = frametime["fps"];
    series("original_fps", Metric::Original, ORIGINAL_FPS);
    series("generated_fps", Metric::Generated, GENERATED_FPS);
    series("frame_time_ms", Metric::Mean, FRAMETIME);
    series("frame_time_jitter_ms", Metric::Jitter, FRAMETIME_JITTER);
    series("jitter_cumulative_ms", Metric::Cumulative, FRAMETIME_JITTER_CUMULATIVE);
    series("jitter_99th_ms", Metric::Jitter99, FRAMETIME_JITTER_99TH);
    series("jitter_95th_ms", Metric::Jitter95, FRAMETIME_JITTER_95TH);
    series("jitter_stddev_ms", Metric::JitterDeviation, FRAMETIME_JITTER_STDDEV);
    series("frametime_99th_ms", Metric::Frame99, FRAMETIME_99TH);
    series("frametime_95th_ms", Metric::Frame95, FRAMETIME_95TH);
    series("frametime_stddev_ms", Metric::FrameDeviation, FRAMETIME_STDDEV);
    series("frametime_jitter_events", Metric::Events, FRAMETIME_JITTER_EVENTS);
    series("original_frame_time_ms", Metric::OriginalMean, ORIGINAL_MEAN);
    series("original_frame_time_jitter_ms", Metric::OriginalJitter, ORIGINAL_JITTER);
    setPeriodArray(frametime, "do_frame_time_us", last, recording, num_periods, DOFRAME_TIME_US,
        [](LLTrace::Recording& period, const auto& stat) { return period.getMean(stat); });
    setPeriodArray(frametime, "application_tick_interval_ms", last, recording, num_periods, APPLICATION_INTERVAL,
        [](LLTrace::Recording& period, const auto& stat) { return period.getLastValue(stat); });

    const auto& viewer = LLViewerStats::instance();
    const auto& d = viewer.displayed();
    auto scalar = [&](const char* name, F64 value)
    {
        if (std::isfinite(value)) frametime[name] = value;
    };
    scalar("application_tick_hz", viewer.applicationHz());
    scalar("normalized_jitter_session", d.normalized_session);
    scalar("normalized_jitter_period", d.normalized_period);
    scalar("normalized_frametime_variation", d.normalized_variation);
    scalar("frame_time_jitter_events_per_minute", d.events_per_minute);
    scalar("frame_time_jitter_events_last_minute", d.events_last_minute);
    frametime["displayed"] = frameTimingReport(d);
    frametime["original"] = frameTimingReport(viewer.originals());

    stats["frametime"] = frametime;

    LLSD other;

    // Packet loss
    setPeriodArray(other, "packet_loss_percent", last, recording, num_periods, LLStatViewer::PACKETS_LOST_PERCENT,
        [](LLTrace::Recording& period, const auto& stat) { return period.getMean(stat); });

    // Sim ping
    setPeriodArray(other, "sim_ping_ms", last, recording, num_periods, LLStatViewer::SIM_PING,
        [](LLTrace::Recording& period, const auto& stat) { return period.getMean(stat); });

    // Triangle rendering
    setPeriodArray(other, "ktris_per_frame", last, recording, num_periods, LLStatViewer::TRIANGLES_DRAWN,
        [](LLTrace::Recording& period, const auto& stat) { return period.getSum(stat); });
    setPeriodArray(other, "ktris_per_sec", last, recording, num_periods, LLStatViewer::TRIANGLES_DRAWN,
        [](LLTrace::Recording& period, const auto& stat) { return period.getPerSec(stat); });

    // Object counts
    setPeriodArray(other, "num_objects", last, recording, num_periods, LLStatViewer::NUM_OBJECTS,
        [](LLTrace::Recording& period, const auto& stat) { return period.getMean(stat); });
    setPeriodArray(other, "num_active_objects", last, recording, num_periods, LLStatViewer::NUM_ACTIVE_OBJECTS,
        [](LLTrace::Recording& period, const auto& stat) { return period.getMean(stat); });

    stats["other"] = other;

    // texture memory usage
    LLSD memory;
    memory["texture_bytes_alloc_mb"] = (F64)LLImageGL::getTextureBytesAllocated() / 1024.0 / 512.0;
    stats["memory"] = memory;

    LLSD inventory;
    // library skeleton cache load duration
    inventory["skeleton_load_time_library_seconds"] = gInventory.getLibrarySkeletonLoadTime();
    // agent skeleton cache load duration
    inventory["skeleton_load_time_agent_seconds"] = gInventory.getAgentSkeletonLoadTime();
    // initial recursive inventory/library background fetch duration
    inventory["initial_fetch_time_seconds"] = LLInventoryModelBackgroundFetch::instance().getInitialFetchDuration();
    inventory["fetch_completed"] = LLInventoryModelBackgroundFetch::instance().isEverythingFetched();
    stats["inventory"] = inventory;

    response["stats"] = stats;
}
