/**
 * @file llstatbar_test.cpp
 * @brief Tests for the stat bar's range and tick selection
 *
 * $LicenseInfo:firstyear=2026&license=viewerlgpl$
 * Second Life Viewer Source Code
 * Copyright (C) 2026, Rye <rye@alchemyviewer.org>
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
 * $/LicenseInfo$
 */

#include "linden_common.h"

#include "../llstatbar.h"

#include "lltimer.h"
#include "alheadlessui_fixture.h"

#include <catch2/catch_test_macros.hpp>

#include <cmath>

namespace
{
    struct llstatbar_data
    {
        // A range the bar could be asked to scale to, and what came back.
        struct Scaled
        {
            F32 mMin  = 0.f;
            F32 mMax  = 0.f;
            F32 mTick = 0.f;
        };

        static Scaled scale(F32 min, F32 max)
        {
            Scaled out;
            out.mMin = min;
            out.mMax = max;
            LLStatBar::calcAutoScaleRange(out.mMin, out.mMax, out.mTick);
            return out;
        }

        static bool finite(F32 v)
        {
            return std::isfinite(v);
        }
    };

    // A range with no width has no spacing to report. The bar guards on the
    // result being positive before it walks any ticks at all.
    TEST_CASE_METHOD(llstatbar_data, "llstatbar: calcTickValue over a range with no width gives no spacing", "[llstatbar]")
    {
        CHECK(LLStatBar::calcTickValue(0.f, 0.f) == 0.f);
        CHECK(LLStatBar::calcTickValue(7.f, 7.f) == 0.f);
    }

    // The first candidate tick can land exactly on zero, whose logarithm is not
    // a number llceil can turn into an integer. Unguarded it comes back as the
    // bottom of S32, and negating it a line later wraps to near the top -- which
    // is where the loop under it starts counting from, one pow() per step.
    //
    // The trigger is min == -(max - min) / divisor, and it only shows when min
    // is not itself a whole number. When it is, the first step of that loop
    // finds min already integral and breaks, and the walk never happens. Both
    // shapes are here: the first two hit the bad path, the rest are the benign
    // ones that would pass either way and are only here to hold the boundary.
    //
    // Returning promptly is the test, and it has to be asserted as time. Both
    // versions answer 0.5 here -- the run of two billion pow() calls arrives at
    // the same divisor it started from -- so there is no wrong value to catch.
    // What separates them is eleven seconds against a millisecond, which is why
    // the bound below can be four orders of magnitude loose and still hold.
    TEST_CASE_METHOD(llstatbar_data, "llstatbar: calcTickValue returns promptly when the first tick lands on zero", "[llstatbar]")
    {
        LLTimer timer;
        timer.start();

        // range 3 over divisor 6 puts the first tick at -0.5 + 0.5.
        const F32 tick = LLStatBar::calcTickValue(-0.5f, 2.5f);
        CHECK(finite(tick));
        CHECK(tick > 0.f);

        // Same shape, divisor of 4: range 2 puts the first tick at -0.5 + 0.5.
        UNSCOPED_INFO("divisor of 4");
        CHECK(finite(LLStatBar::calcTickValue(-0.5f, 1.5f)));

        // Benign shapes: min is a whole number, so the walk breaks on its first
        // step whether or not the digit count that set its start was garbage.
        // Here to hold the boundary, not to catch anything.
        UNSCOPED_INFO("whole-numbered min");
        CHECK(finite(LLStatBar::calcTickValue(-1.f, 5.f)));
        UNSCOPED_INFO("scaled up");
        CHECK(finite(LLStatBar::calcTickValue(-100.f, 500.f)));
        UNSCOPED_INFO("scaled down");
        CHECK(finite(LLStatBar::calcTickValue(-0.01f, 0.05f)));

        UNSCOPED_INFO("a tick landing on zero does not walk the whole of S32");
        CHECK(timer.getElapsedTimeF32() < 2.f);
    }

    TEST_CASE_METHOD(llstatbar_data, "llstatbar: calcTickValue over a tiny range about zero is finite and not negative", "[llstatbar]")
    {
        // Bounds a tiny distance either side of zero: normal floats still,
        // not denormal ones, which start below about 1.2e-38.
        const F32 tick = LLStatBar::calcTickValue(-1e-30f, 1e-30f);
        CHECK(finite(tick));
        CHECK(tick >= 0.f);
    }

    TEST_CASE_METHOD(llstatbar_data, "llstatbar: calcTickValue over a huge range is finite and positive", "[llstatbar]")
    {
        const F32 tick = LLStatBar::calcTickValue(0.f, 1e30f);
        CHECK(finite(tick));
        CHECK(tick > 0.f);
    }

    // The scaled range always contains zero, whichever side the data sits on.
    // Bar lengths are read as magnitudes from it, so a range that excluded zero
    // would draw every bar from an arbitrary floor.
    TEST_CASE_METHOD(llstatbar_data, "llstatbar: the scaled range contains zero whichever side the data sits on", "[llstatbar]")
    {
        const Scaled positive = scale(20.f, 80.f);
        CHECK(positive.mMin <= 0.f);
        CHECK(positive.mMax >= 80.f);

        const Scaled negative = scale(-80.f, -20.f);
        CHECK(negative.mMax >= 0.f);
        CHECK(negative.mMin <= -80.f);

        const Scaled spanning = scale(-30.f, 45.f);
        CHECK(spanning.mMin <= -30.f);
        CHECK(spanning.mMax >= 45.f);
    }

    // The bounds are widened, never narrowed: data outside the drawn range is
    // data drawn off the end of the bar.
    TEST_CASE_METHOD(llstatbar_data, "llstatbar: calcAutoScaleRange widens the bounds and never narrows them", "[llstatbar]")
    {
        const F32 samples[][2] = {
            {   0.f,    1.f },
            {   0.f,   99.f },
            {   0.f,  100.f },
            {   0.f,  101.f },
            {  -1.f,    1.f },
            { -55.f,    5.f },
            {   1.f, 1000.f },
            {  -0.3f,   0.7f },
        };

        for (const auto& sample : samples)
        {
            const Scaled out = scale(sample[0], sample[1]);
            CAPTURE(sample[0], sample[1]);
            REQUIRE(out.mMin <= llmin(0.f, sample[0]));
            REQUIRE(out.mMax >= llmax(0.f, sample[1]));
            REQUIRE(finite(out.mMin));
            REQUIRE(finite(out.mMax));
            REQUIRE(finite(out.mTick));
            REQUIRE(out.mTick >= 0.f);
        }
    }

    // Handed its bounds the wrong way round, the range still comes back ordered.
    // The caller lerps two independently animated values into these, and nothing
    // upstream guarantees which is larger on a given frame.
    TEST_CASE_METHOD(llstatbar_data, "llstatbar: bounds handed the wrong way round come back ordered", "[llstatbar]")
    {
        const Scaled reversed = scale(60.f, 10.f);
        CHECK(reversed.mMin <= reversed.mMax);
        CHECK(reversed.mMin <= 0.f);
        CHECK(reversed.mMax >= 0.f);
    }

    // A range with nothing in it must not produce a spacing the tick walk would
    // step forever on, and must stay finite. No spacing at all is what the bar
    // walks no ticks for.
    TEST_CASE_METHOD(llstatbar_data, "llstatbar: an empty range scales to finite bounds and no tick spacing", "[llstatbar]")
    {
        const Scaled empty = scale(0.f, 0.f);
        CHECK(finite(empty.mMin));
        CHECK(finite(empty.mMax));
        CHECK(empty.mTick == 0.f);
    }

    // Both bounds on the same side of zero and equal: the degenerate case the
    // widening walk has no candidate for.
    TEST_CASE_METHOD(llstatbar_data, "llstatbar: equal bounds away from zero scale to take in zero and the data", "[llstatbar]")
    {
        const Scaled flat_positive = scale(42.f, 42.f);
        CHECK(flat_positive.mMin <= 0.f);
        CHECK(flat_positive.mMax >= 42.f);

        const Scaled flat_negative = scale(-42.f, -42.f);
        CHECK(flat_negative.mMax >= 0.f);
        CHECK(flat_negative.mMin <= -42.f);
    }

    // Scaling a range that is already the output of a scale must not keep
    // widening it. The bar re-scales every frame from its own animated bounds,
    // so a range that grew on each pass would run away.
    TEST_CASE_METHOD(llstatbar_data, "llstatbar: scaling a scaled range again leaves it as it was", "[llstatbar]")
    {
        Scaled once = scale(0.f, 73.f);
        Scaled twice = scale(once.mMin, once.mMax);
        CHECK(twice.mMin == once.mMin);
        CHECK(twice.mMax == once.mMax);
    }
}


// Exercise the exact cached-source refresh/history path used before drawing;
// no font draw, GPU state or alternative statistics implementation is involved.
struct LLStatBarTestAccess
{
    static void refresh(LLStatBar& bar, bool due, S32 frames) { bar.refreshCachedSource(due, frames); }
    static F32 value(const LLStatBar& bar) { return bar.mLastDisplayValue; }
    static F32 mean(const LLStatBar& bar) { return bar.mCachedMean; }
    static F32 minimum(const LLStatBar& bar) { return bar.mCachedMin; }
    static F32 maximum(const LLStatBar& bar) { return bar.mCachedMax; }
    static bool history(const LLStatBar& bar, size_t age, F32& value) { return bar.cachedHistoryValue(age, value); }
    static bool provider(const LLStatBar& bar) { return bar.mCachedSourceProvider != nullptr; }
    static bool hasHistory(const LLStatBar& bar) { return bar.cachedSourceHasHistory(); }
};

namespace
{
unsigned provider_calls = 0;
LLStatBar::CachedSource provider_source;
LLStatBar::CachedSource cachedStatSource()
{
    ++provider_calls;
    return provider_source;
}
}

TEST_CASE("llstatbar: cached values and native history share one refresh without sampling", "[llstatbar]")
{
    ll_test::HeadlessUI::get();
    LLStatBar::Params params;
    params.label = "frame (median)";
    params.unit_label = "ms";
    params.decimal_digits = 1;
    LLStatBar bar(params);
    const std::array<F64, 4> seconds{{.01, .04, 0., .02}};
    provider_source = {15., 17.5, seconds.data(), seconds.size(), 1000.};
    provider_calls = 0;
    bar.setCachedSourceProvider(&cachedStatSource);
    LLStatBarTestAccess::refresh(bar, true, 3);
    CHECK(provider_calls == 1);
    CHECK(LLStatBarTestAccess::value(bar) == 15.f);
    CHECK(LLStatBarTestAccess::mean(bar) == 17.5f);
    CHECK(LLStatBarTestAccess::minimum(bar) == 0.f);
    CHECK(LLStatBarTestAccess::maximum(bar) == 40.f);
    F32 value = -1.f;
    REQUIRE(LLStatBarTestAccess::history(bar, 0, value)); CHECK(value == 20.f);
    REQUIRE(LLStatBarTestAccess::history(bar, 1, value)); CHECK(value == 0.f);
    REQUIRE(LLStatBarTestAccess::history(bar, 3, value)); CHECK(value == 10.f);
    CHECK_FALSE(LLStatBarTestAccess::history(bar, 4, value));
    provider_source.value = 25.;
    for (unsigned idle = 0; idle < 100; ++idle) LLStatBarTestAccess::refresh(bar, false, 3);
    CHECK(provider_calls == 1); CHECK(LLStatBarTestAccess::value(bar) == 15.f);
    LLStatBarTestAccess::refresh(bar, true, 1);
    CHECK(provider_calls == 2); CHECK(LLStatBarTestAccess::value(bar) == 25.f);
    CHECK(LLStatBarTestAccess::minimum(bar) == 20.f); CHECK(LLStatBarTestAccess::maximum(bar) == 20.f);
    bar.setCachedSourceProvider(nullptr);
    LLStatBarTestAccess::refresh(bar, true, 3);
    CHECK(provider_calls == 2); CHECK_FALSE(LLStatBarTestAccess::provider(bar));
}

TEST_CASE("llstatbar: unavailable cached timing stays unknown with no invented history", "[llstatbar]")
{
    ll_test::HeadlessUI::get();
    LLStatBar::Params params;
    params.label = "jitter";
    LLStatBar bar(params);
    provider_source = {};
    bar.setCachedSourceProvider(&cachedStatSource);
    LLStatBarTestAccess::refresh(bar, true, 20);
    CHECK(std::isnan(LLStatBarTestAccess::value(bar)));
    F32 value = 0.f;
    CHECK_FALSE(LLStatBarTestAccess::history(bar, 0, value));
    const std::array<F64, 2> seconds{{.01, std::numeric_limits<F64>::quiet_NaN()}};
    provider_source = {10., 10., seconds.data(), seconds.size(), 1000.};
    LLStatBarTestAccess::refresh(bar, true, 20);
    CHECK(LLStatBarTestAccess::minimum(bar) == 10.f);
    CHECK(LLStatBarTestAccess::maximum(bar) == 10.f);
    CHECK_FALSE(LLStatBarTestAccess::history(bar, 0, value));
    REQUIRE(LLStatBarTestAccess::history(bar, 1, value)); CHECK(value == 10.f);
}

TEST_CASE("llstatbar: borrowed history length stays current without repolling the provider", "[llstatbar]")
{
    ll_test::HeadlessUI::get();
    LLStatBar::Params params;
    params.label = "frame (mean)";
    LLStatBar bar(params);
    const std::array<F64, 4> seconds{{.01, .02, .03, .04}};
    size_t live_count = 4;
    provider_source = {25., 25., seconds.data(), seconds.size(), 1000., &live_count};
    provider_calls = 0;
    bar.setCachedSourceProvider(&cachedStatSource);
    LLStatBarTestAccess::refresh(bar, true, 4);
    F32 value = -1.f;
    REQUIRE(LLStatBarTestAccess::history(bar, 0, value)); CHECK(value == 40.f);
    live_count = 0;
    CHECK_FALSE(LLStatBarTestAccess::history(bar, 0, value));
    live_count = 1;
    REQUIRE(LLStatBarTestAccess::history(bar, 0, value)); CHECK(value == 10.f);
    CHECK_FALSE(LLStatBarTestAccess::history(bar, 1, value));
    live_count = 3;
    REQUIRE(LLStatBarTestAccess::history(bar, 0, value)); CHECK(value == 30.f);
    CHECK(provider_calls == 1); // No per-draw callback, timer or history copy.
    provider_source.history_scale = std::numeric_limits<F64>::quiet_NaN();
    LLStatBarTestAccess::refresh(bar, true, 4);
    CHECK_FALSE(LLStatBarTestAccess::history(bar, 0, value));
}

TEST_CASE("llstatbar: an unavailable fresh summary retains its native history graph", "[llstatbar]")
{
    ll_test::HeadlessUI::get();
    LLStatBar::Params params;
    params.label = "frame (mean)";
    LLStatBar bar(params);
    const std::array<F64, 2> seconds{{.01, .04}};
    size_t count = seconds.size();
    const F64 unknown = std::numeric_limits<F64>::quiet_NaN();
    provider_source = {unknown, unknown, seconds.data(), count, 1000., &count};
    bar.setCachedSourceProvider(&cachedStatSource);
    LLStatBarTestAccess::refresh(bar, true, 20);
    CHECK(std::isnan(LLStatBarTestAccess::value(bar)));
    CHECK(std::isnan(LLStatBarTestAccess::mean(bar)));
    CHECK(LLStatBarTestAccess::hasHistory(bar));
    F32 value = 0.f;
    REQUIRE(LLStatBarTestAccess::history(bar, 0, value)); CHECK(value == 40.f);
    count = 0;
    CHECK_FALSE(LLStatBarTestAccess::hasHistory(bar));
}
