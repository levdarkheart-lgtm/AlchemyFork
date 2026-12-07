/**
 * @file alrenderframerate_test.cpp
 * @brief Render FPS stays independent of event-loop service frequency.
 * SPDX-License-Identifier: LGPL-2.1-only
 */
#include "linden_common.h"
#include "../alrenderframerate.h"
#include "lltrace.h"
#include "lltracerecording.h"
#include "lltracethreadrecorder.h"
#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <algorithm>
#include <array>
#include <limits>
#include <vector>

namespace
{
using Catch::Matchers::WithinAbs;
struct Event
{
    double time;
    std::uint64_t submitted;
    bool idle;
};

struct RestoreTrace
{
    LLTrace::ThreadRecorder* recorder = LLTrace::get_thread_recorder();
    LLTrace::CountAccumulator* counts = LLThreadLocalSingletonPointer<LLTrace::CountAccumulator>::getInstance();
    LLTrace::SampleAccumulator* samples = LLThreadLocalSingletonPointer<LLTrace::SampleAccumulator>::getInstance();
    LLTrace::EventAccumulator* events = LLThreadLocalSingletonPointer<LLTrace::EventAccumulator>::getInstance();
    ~RestoreTrace()
    {
        LLTrace::set_thread_recorder(recorder);
        LLThreadLocalSingletonPointer<LLTrace::CountAccumulator>::setInstance(counts);
        LLThreadLocalSingletonPointer<LLTrace::SampleAccumulator>::setInstance(samples);
        LLThreadLocalSingletonPointer<LLTrace::EventAccumulator>::setInstance(events);
    }
};
LLTrace::CountStatHandle<> rendered_count("ppd816_rendered_count");
LLTrace::CountStatHandle<> maintenance_count("ppd816_maintenance_count");
LLTrace::SampleStatHandle<> rendered_fps("ppd816_rendered_fps");
}

TEST_CASE("Render FPS counts the same transactions under 120, 3535 and 10000 Hz service loops",
          "[render-frame-rate][ppd816]")
{
    for (const unsigned loop_rate : {120u, 3535u, 10000u})
    {
        INFO("outer-loop rate=" << loop_rate);
        ALRenderFrameRate rate;
        CHECK(rate.update(0.) == 0.);
        std::vector<Event> events;
        // The same CPU-submitted render stream in every arm. Extra turns
        // represent real idle/network service without another render frame.
        for (unsigned frame = 1; frame <= 240; ++frame)
            events.push_back({static_cast<double>(frame) / 120., 1, false});
        for (unsigned turn = 1; turn <= 2 * loop_rate; ++turn)
            events.push_back({static_cast<double>(turn) / loop_rate, 0, true});
        std::sort(events.begin(), events.end(), [](const Event& a, const Event& b)
        {
            return a.time < b.time || (a.time == b.time && a.submitted > b.submitted);
        });
        std::uint64_t submitted = 0, idle_network_turns = 0;
        for (const auto& event : events)
        {
            submitted += event.submitted;
            idle_network_turns += event.idle;
            const double observed = rate.update(event.time, event.submitted);
            if (event.time >= ALRenderFrameRate::window_seconds)
                CHECK_THAT(observed, WithinAbs(120., 1e-9));
        }
        CHECK(submitted == 240);
        CHECK(idle_network_turns == 2 * loop_rate);
        // The old unconditional per-turn counter would report this different
        // quantity. Keep the 3535 control explicit rather than clamping its FPS.
        CHECK(idle_network_turns / 2 == loop_rate);
        CHECK_THAT(rate.update(2.), WithinAbs(120., 1e-9));
    }
}

TEST_CASE("Render FPS divides actual counts by elapsed time including blocked windows",
          "[render-frame-rate][ppd816]")
{
    ALRenderFrameRate rate;
    CHECK(rate.update(10.) == 0.);
    CHECK(rate.update(10.125, 7) == 0.);
    CHECK(rate.update(10.125) == 0.); // A second observation adds no frame.
    CHECK_THAT(rate.update(10.5, 9), WithinAbs(32., 1e-12));
    CHECK_THAT(rate.update(10.75, 8), WithinAbs(32., 1e-12));
    // A long owner block is elapsed time, not a nominal 250 ms measurement.
    CHECK_THAT(rate.update(12.75, 1), WithinAbs(.5, 1e-12));
}

TEST_CASE("Render FPS decays during no-demand service and resumes without an idle-loop spike",
          "[render-frame-rate][ppd816]")
{
    ALRenderFrameRate rate;
    rate.update(0.);
    CHECK_THAT(rate.update(.25, 30), WithinAbs(120., 1e-12));
    for (unsigned turn = 1; turn <= 2500; ++turn)
        rate.update(.25 + static_cast<double>(turn) / 10000.);
    CHECK(rate.update(.5) == 0.);
    CHECK(rate.update(10.5) == 0.);
    CHECK_THAT(rate.update(10.75, 15), WithinAbs(60., 1e-12));
    rate.reset();
    CHECK(rate.update(20., 5000) == 0.); // No time interval before the new origin.
    CHECK_THAT(rate.update(20.25, 1), WithinAbs(4., 1e-12));
}

TEST_CASE("Render FPS rejects invalid or backwards clocks and bounds its count",
          "[render-frame-rate][ppd816]")
{
    ALRenderFrameRate rate;
    rate.update(1.);
    CHECK_THAT(rate.update(1.25, 10), WithinAbs(40., 1e-12));
    CHECK(rate.update(1., 99) == 0.);
    CHECK_THAT(rate.update(1.25, 1), WithinAbs(4., 1e-12));
    for (double invalid : {std::numeric_limits<double>::quiet_NaN(),
                           std::numeric_limits<double>::infinity(), -1.})
    {
        CHECK(rate.update(invalid, 99) == 0.);
        CHECK(rate.update(2.) == 0.);
    }
    rate.update(2.125, std::numeric_limits<std::uint64_t>::max());
    CHECK_THAT(rate.update(2.25, 1),
        WithinAbs(static_cast<double>(std::numeric_limits<std::uint64_t>::max()) / .25, 1.));
}

TEST_CASE("Render FPS sample survives outer trace periods without conflating them with frames",
          "[render-frame-rate][ppd816][LLTrace]")
{
    RestoreTrace restore;
    LLTrace::ThreadRecorder recorder;
    LLTrace::PeriodicRecording periods(200, LLTrace::PeriodicRecording::STARTED);
    ALRenderFrameRate rate;
    rate.update(0.);
    REQUIRE(rate.update(.25, 30) == 120.);
    for (unsigned turn = 1; turn <= 1000; ++turn)
    {
        // Actual LLTrace still has one period and one maintenance event per
        // idle turn. These no-demand turns have no submitted-frame count.
        LLTrace::add(maintenance_count, 1.);
        LLTrace::sample(rendered_fps, rate.update(.25 + static_cast<double>(turn) / 10000.));
        periods.nextPeriod();
    }
    CHECK(periods.getLastRecording().getSum(rendered_count) == 0.);
    CHECK(periods.getLastRecording().getSum(maintenance_count) == 1.);
    CHECK(periods.getLastRecording().getMean(rendered_fps) == 120.);
    CHECK(periods.getPeriodMedian(rendered_fps, 50) == 120.);
    // This is why the remaining UI/API rate readers must use FPS_SAMPLE,
    // rather than deriving a rate from counts in outer-loop periods.
    CHECK(periods.getPeriodMedianPerSec(rendered_count, 50) == 0.);
    const double paused_rate = rate.update(1.);
    REQUIRE(paused_rate == 0.);
    LLTrace::sample(rendered_fps, paused_rate);
    periods.nextPeriod();
    // A sample first accounts for elapsed time at its PREVIOUS value. The
    // just-completed period may therefore average the earlier120FPS and0FPS,
    // even though the latest value is already exactly0. The next complete
    // zero-valued period has no earlier120FPS interval to include.
    CHECK(periods.getLastRecording().getLastValue(rendered_fps) == 0.);
    const double transition_mean = periods.getLastRecording().getMean(rendered_fps);
    CHECK(transition_mean >= 0.);
    CHECK(transition_mean <= 120.);
    periods.nextPeriod();
    CHECK(periods.getLastRecording().getLastValue(rendered_fps) == 0.);
    CHECK(periods.getLastRecording().getMean(rendered_fps) == 0.);
}
