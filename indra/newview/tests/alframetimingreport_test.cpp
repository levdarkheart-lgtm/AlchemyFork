/** Deterministic production timing consumers. SPDX-License-Identifier: LGPL-2.1-only */
#include "linden_common.h"
#include "../alframetimingreport.h"
#include "../aloriginalcadence.h"
#include <catch2/catch_test_macros.hpp>

TEST_CASE("LLStats graphical timing report uses finite numerical fields and milliseconds", "[frame-timing]")
{
    ALMetalFrameTiming clock;
    const auto empty = frameTimingReport(clock.snapshot(10.));
    CHECK_FALSE(empty.has("fps"));
    CHECK_FALSE(empty.has("frame_time_jitter_ms"));
    clock.observe(10.);
    clock.observe(10.125);
    const auto warm = frameTimingReport(clock.snapshot(10.125));
    CHECK(warm["fps"].asReal() == 8.);
    CHECK(warm["frame_time_ms"].asReal() == 125.);
    CHECK_FALSE(warm.has("frame_time_jitter_ms"));
    clock.observe(10.375);
    const auto full = frameTimingReport(clock.snapshot(10.375));
    CHECK(full["intervals"].asInteger() == 2);
    CHECK(full["frame_time_median_ms"].asReal() == 187.5);
    CHECK(full["frame_time_jitter_ms"].asReal() == 125.);
    CHECK(full["jitter_cumulative_ms"].asReal() == 125.);
    CHECK(full["frametime_stddev_ms"].asReal() == 62.5);
    CHECK(full["normalized_frametime_variation"].asReal() == 1. / 3.);
    CHECK(full["frametime_jitter_events"].asReal() == 1.);
    CHECK(full["frame_time_jitter_events_per_minute"].asReal() == 160.);
    CHECK_FALSE(frameTimingReport(clock.snapshot(12.)).has("fps"));
}

TEST_CASE("AutoFPS consumes a confirmed foreground interval once, never a service tick", "[frame-timing]")
{
    ALOriginalCadence input;
    input.confirm(1., true, 50);
    CHECK(input.consume(true) == 0.);
    input.confirm(1.073, true, 50);
    CHECK(input.consume(false) == 0.);
    CHECK(std::abs(input.consume(true) - .073) < 1.e-12);
    CHECK(input.consume(true) == 0.);
    input.confirm(1.073, true, 50);
    CHECK(input.consume(true) == 0.);
    input.confirm(1.173, true, 50);
    CHECK(std::abs(input.consume(true) - (.073 + .027 / 50.)) < 1.e-12);
    input.confirm(1.3, false, 50);
    CHECK(input.consume(true) == 0.);
    input.confirm(10., true, 50);
    CHECK(input.consume(true) == 0.);
    input.confirm(10.125, true, 50);
    CHECK(input.consume(true) == .125);
}
