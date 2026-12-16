/** Pure native-timestamp sampling tests; no drawable or physical scanout claim. */
#include "../almetalpresentedfps.h"
#include <catch2/catch_test_macros.hpp>

#include <atomic>
#include <cmath>
#include <limits>
#include <thread>
#include <vector>

TEST_CASE("Presented FPS is disabled until enabled with a valid native clock", "[presented-fps]")
{
    ALMetalPresentedFPS counter;
    CHECK_FALSE(counter.enabled());
    counter.observe(100.1);
    CHECK(counter.snapshot(101.).samples == 0);
    for (double invalid : {0., -1., std::numeric_limits<double>::infinity(),
                           std::numeric_limits<double>::quiet_NaN()})
    {
        counter.setEnabled(true, invalid);
        CHECK_FALSE(counter.enabled());
        CHECK(counter.snapshot(101.).fps == 0.);
    }
    counter.setEnabled(true, 100.);
    CHECK(counter.enabled());
    CHECK(counter.snapshot(100.).fps == 0.);
}

TEST_CASE("Presented FPS counts real and generated events using native time", "[presented-fps]")
{
    ALMetalPresentedFPS counter;
    counter.setEnabled(true, 100.);
    for (unsigned index = 1; index <= 50; ++index)
        counter.observe(100. + .02 * index); // Alternating R/G; neither has a special weight.
    const auto half = counter.snapshot(100.5);
    CHECK(half.samples == 25);
    CHECK(std::abs(half.fps - 50.) < 1.e-10);
    const auto full = counter.snapshot(101.);
    CHECK(full.samples == 50);
    CHECK(std::abs(full.fps - 50.) < 1.e-10);
    CHECK_FALSE(full.clipped);

    counter.observe(101.);
    counter.observe(101.); // Two distinct drawables may have the same timestamp.
    CHECK(counter.snapshot(101.).samples == 52);
}

TEST_CASE("Presented FPS handles mixed cadence and excludes future observations", "[presented-fps]")
{
    ALMetalPresentedFPS counter;
    counter.setEnabled(true, 100.);
    for (double time : {100.01, 100.02, 100.04, 100.08, 100.09, 100.5, 101.})
        counter.observe(time);
    CHECK(counter.snapshot(100.5).samples == 6);
    CHECK(counter.snapshot(100.5).fps == 12.);
    CHECK(counter.snapshot(101.).samples == 7);
    CHECK(counter.snapshot(101.).fps == 7.);
}

TEST_CASE("Service ticks cannot inflate presented FPS and a stall expires to zero", "[presented-fps]")
{
    ALMetalPresentedFPS counter;
    counter.setEnabled(true, 100.);
    for (unsigned index = 1; index <= 25; ++index) counter.observe(100. + .04 * index);
    for (unsigned tick = 0; tick != 250; ++tick)
    {
        CHECK(counter.snapshot(101.).samples == 25);
        CHECK(counter.snapshot(101.).fps == 25.);
    }
    CHECK(counter.snapshot(101.5).samples == 13);
    CHECK(counter.snapshot(102.).samples == 0);
    CHECK(counter.snapshot(102.).fps == 0.);
    CHECK(counter.snapshot(110.).fps == 0.);
}

TEST_CASE("Enable transitions exclude old timestamps without resetting callback reservations", "[presented-fps]")
{
    ALMetalPresentedFPS counter;
    counter.setEnabled(true, 100.);
    counter.observe(100.25);
    counter.setEnabled(true, 100.5); // An already-enabled UI refresh is not a reset.
    counter.observe(100.75);
    CHECK(counter.snapshot(101.).fps == 2.);
    counter.setEnabled(false, 101.);
    counter.observe(102.1);
    CHECK(counter.snapshot(102.5).fps == 0.);
    counter.setEnabled(true, 102.);
    counter.observe(101.9); // Delayed native callback from the previous epoch.
    counter.observe(102.); // The enable boundary is exclusive.
    counter.observe(102.25);
    const auto current = counter.snapshot(102.5);
    CHECK(current.samples == 1);
    CHECK(current.fps == 2.);
}

TEST_CASE("Presented FPS filters invalid clocks and supports out of order delivery", "[presented-fps]")
{
    ALMetalPresentedFPS counter;
    counter.setEnabled(true, 100.);
    for (double time : {0., -1., std::numeric_limits<double>::infinity(),
                        std::numeric_limits<double>::quiet_NaN(),
                        99., 100., 100.8, 100.2, 101.1, 100.6}) counter.observe(time);
    const auto result = counter.snapshot(101.);
    CHECK(result.samples == 3);
    CHECK(result.fps == 3.);
    for (double invalid : {0., 99., std::numeric_limits<double>::infinity(),
                           std::numeric_limits<double>::quiet_NaN()})
        CHECK(counter.snapshot(invalid).fps == 0.);
}

TEST_CASE("Presented FPS ring pressure estimates the retained cadence and recovers after expiry", "[presented-fps]")
{
    ALMetalPresentedFPS counter;
    counter.setEnabled(true, 100.);
    for (unsigned index = 1; index <= 2000; ++index) counter.observe(100. + .0005 * index);
    const auto full = counter.snapshot(101.);
    CHECK(full.samples == ALMetalPresentedFPS::capacity);
    CHECK(full.clipped);
    CHECK(std::isfinite(full.fps));
    CHECK(std::abs(full.fps - 2000.) < 1.e-8);
    const auto stale = counter.snapshot(102.);
    CHECK(stale.samples == 0);
    CHECK(stale.fps == 0.);
    CHECK_FALSE(stale.clipped);
    // Lifetime wraps do not permanently mark an ordinary fresh window clipped.
    for (unsigned index = 1; index <= 30; ++index) counter.observe(102. + index / 30.);
    const auto normal = counter.snapshot(103.);
    CHECK(normal.samples == 30);
    CHECK(normal.fps == 30.);
    CHECK_FALSE(normal.clipped);

    ALMetalPresentedFPS coincident;
    coincident.setEnabled(true, 100.);
    for (std::size_t index = 0; index != ALMetalPresentedFPS::capacity; ++index)
        coincident.observe(101.);
    const auto zero_span = coincident.snapshot(101.);
    CHECK(zero_span.samples == ALMetalPresentedFPS::capacity);
    CHECK(zero_span.clipped);
    CHECK(std::isfinite(zero_span.fps));
}

TEST_CASE("Concurrent presentation callbacks publish coherent bounded timestamps", "[presented-fps]")
{
    ALMetalPresentedFPS counter;
    counter.setEnabled(true, 100.);
    std::atomic<bool> start{false};
    std::vector<std::thread> writers;
    for (unsigned writer = 0; writer != 8; ++writer)
        writers.emplace_back([&, writer] {
            while (!start.load(std::memory_order_acquire)) std::this_thread::yield();
            for (unsigned index = 1; index <= 64; ++index)
                counter.observe(100. + (writer * 64 + index) / 1024.);
        });
    start.store(true, std::memory_order_release);
    for (unsigned sample = 0; sample != 100; ++sample)
    {
        const auto concurrent = counter.snapshot(101.);
        CHECK(std::isfinite(concurrent.fps));
        CHECK(concurrent.samples <= 512);
    }
    for (auto& writer : writers) writer.join();
    const auto finished = counter.snapshot(101.);
    CHECK(finished.samples == 512);
    CHECK(finished.fps == 512.);
    CHECK_FALSE(finished.clipped);
    const auto intervals = counter.snapshot(101., true);
    CHECK(intervals.interval_samples == 511);
    CHECK(intervals.mean_interval_seconds == 1. / 1024.);
    CHECK(intervals.median_interval_seconds == 1. / 1024.);
    CHECK(intervals.mean_jitter_seconds == 0.);

    writers.clear();
    for (unsigned writer = 0; writer != 8; ++writer)
        writers.emplace_back([&] {
            for (unsigned index = 0; index != 2048; ++index) counter.observe(100.5);
        });
    for (auto& writer : writers) writer.join();
    const auto wrapped = counter.snapshot(101.);
    CHECK(wrapped.samples == ALMetalPresentedFPS::capacity);
    CHECK(wrapped.clipped);
    CHECK(std::isfinite(wrapped.fps));
}

TEST_CASE("Presented interval statistics are opt in and need completed intervals", "[presented-fps]")
{
    ALMetalPresentedFPS counter;
    counter.setEnabled(true, 100.);
    counter.observe(100.25);
    const auto fps_only = counter.snapshot(100.5);
    CHECK(fps_only.fps == 2.);
    CHECK_FALSE(fps_only.intervals_valid);
    CHECK_FALSE(fps_only.jitter_valid);
    CHECK(fps_only.interval_samples == 0);
    CHECK(fps_only.mean_interval_seconds == 0.);
    CHECK(fps_only.median_interval_seconds == 0.);
    CHECK(fps_only.mean_jitter_seconds == 0.);
    const auto first = counter.snapshot(100.5, true);
    CHECK_FALSE(first.intervals_valid);
    CHECK(first.interval_samples == 0);
    CHECK(first.mean_interval_seconds == 0.);
    CHECK(first.median_interval_seconds == 0.);
    CHECK(first.mean_jitter_seconds == 0.);

    counter.observe(100.5);
    for (unsigned tick = 0; tick != 20; ++tick)
    {
        const auto completed = counter.snapshot(100.5, true);
        CHECK(completed.interval_samples == 1);
        CHECK(completed.intervals_valid);
        CHECK_FALSE(completed.jitter_valid);
        CHECK(completed.mean_interval_seconds == .25);
        CHECK(completed.median_interval_seconds == .25);
        CHECK(completed.mean_jitter_seconds == 0.);
    }
    const auto stalled = counter.snapshot(101.5, true);
    CHECK(stalled.fps == 0.);
    CHECK(stalled.interval_samples == 0);
    CHECK_FALSE(stalled.intervals_valid);
    CHECK_FALSE(stalled.jitter_valid);
    CHECK(stalled.mean_interval_seconds == 0.);
    CHECK(stalled.median_interval_seconds == 0.);
    CHECK(stalled.mean_jitter_seconds == 0.);
}

TEST_CASE("Uniform presented intervals preserve completed cadence and predecessor at cutoff", "[presented-fps]")
{
    ALMetalPresentedFPS counter;
    counter.setEnabled(true, 100.);
    for (unsigned index = 1; index <= 8; ++index) counter.observe(100. + .125 * index);
    const auto uniform = counter.snapshot(101., true);
    CHECK(uniform.fps == counter.snapshot(101.).fps);
    CHECK(uniform.samples == 8);
    CHECK(uniform.interval_samples == 7);
    CHECK(uniform.intervals_valid);
    CHECK(uniform.jitter_valid);
    CHECK(uniform.mean_interval_seconds == .125);
    CHECK(uniform.median_interval_seconds == .125);
    CHECK(uniform.mean_jitter_seconds == 0.);

    // The .25 timestamp is outside the selected endpoint window but remains
    // the actual predecessor of its first selected endpoint, .375.
    const auto cutoff = counter.snapshot(101.25, true);
    CHECK(cutoff.samples == 6);
    CHECK(cutoff.interval_samples == 6);
    CHECK(cutoff.mean_interval_seconds == .125);
    CHECK(cutoff.median_interval_seconds == .125);
    CHECK(cutoff.mean_jitter_seconds == 0.);
}

TEST_CASE("Presented jitter compares chronological intervals before median sorting", "[presented-fps]")
{
    ALMetalPresentedFPS counter;
    counter.setEnabled(true, 100.);
    for (double time : {100.125, 100.25, 100.5, 100.625, 100.875}) counter.observe(time);
    const auto alternating = counter.snapshot(101., true);
    CHECK(alternating.interval_samples == 4);
    CHECK(alternating.mean_interval_seconds == .1875);
    CHECK(alternating.median_interval_seconds == .1875);
    CHECK(alternating.mean_jitter_seconds == .125);
    CHECK(alternating.jitter_valid);
}

TEST_CASE("Out of order presented events retain zero intervals between equal timestamps", "[presented-fps]")
{
    ALMetalPresentedFPS counter;
    counter.setEnabled(true, 100.);
    for (double time : {100.5, 100.25, 101.5, 100.75, 100.25, 100.5,
                        0., -1., std::numeric_limits<double>::quiet_NaN(),
                        std::numeric_limits<double>::infinity()}) counter.observe(time);
    const auto ties = counter.snapshot(101., true);
    CHECK(ties.samples == 5);
    CHECK(ties.fps == counter.snapshot(101.).fps);
    CHECK(ties.interval_samples == 4);
    CHECK(ties.mean_interval_seconds == .125);
    CHECK(ties.median_interval_seconds == .125);
    CHECK(ties.mean_jitter_seconds == .25);

    ALMetalPresentedFPS coincident;
    coincident.setEnabled(true, 100.);
    for (unsigned index = 0; index != 3; ++index) coincident.observe(100.5);
    const auto zeros = coincident.snapshot(101., true);
    CHECK(zeros.samples == 3);
    CHECK(zeros.interval_samples == 2);
    CHECK(zeros.intervals_valid);
    CHECK(zeros.jitter_valid);
    CHECK(zeros.mean_interval_seconds == 0.);
    CHECK(zeros.median_interval_seconds == 0.);
    CHECK(zeros.mean_jitter_seconds == 0.);
}

TEST_CASE("Presented endpoint selection retains real completed long gaps", "[presented-fps]")
{
    ALMetalPresentedFPS counter;
    counter.setEnabled(true, 100.);
    for (double time : {100.125, 100.25, 105., 105.25}) counter.observe(time);
    const auto long_gap = counter.snapshot(105., true);
    CHECK(long_gap.samples == 1);
    CHECK(long_gap.interval_samples == 1);
    CHECK(long_gap.intervals_valid);
    CHECK_FALSE(long_gap.jitter_valid);
    CHECK(long_gap.mean_interval_seconds == 4.75);
    CHECK(long_gap.median_interval_seconds == 4.75);
    CHECK(long_gap.mean_jitter_seconds == 0.);
    const auto recovered = counter.snapshot(105.25, true);
    CHECK(recovered.interval_samples == 2);
    CHECK(recovered.mean_interval_seconds == 2.5);
    CHECK(recovered.median_interval_seconds == 2.5);
    CHECK(recovered.mean_jitter_seconds == 4.5);
    CHECK(recovered.jitter_valid);
}

TEST_CASE("Presented interval warmup and reenable never invent a predecessor", "[presented-fps]")
{
    ALMetalPresentedFPS counter;
    counter.setEnabled(true, 100.);
    counter.observe(100.25);
    counter.observe(100.5);
    CHECK(counter.snapshot(101., true).interval_samples == 1);
    counter.setEnabled(false, 102.);
    CHECK_FALSE(counter.snapshot(102., true).intervals_valid);
    counter.setEnabled(true, 103.);
    counter.observe(102.75); // Old epoch; cannot supply the fresh predecessor.
    counter.observe(103.); // Enable time is not a presentation predecessor.
    counter.observe(103.25);
    const auto first = counter.snapshot(103.5, true);
    CHECK(first.samples == 1);
    CHECK(first.interval_samples == 0);
    CHECK_FALSE(first.intervals_valid);
    counter.observe(103.75);
    const auto second = counter.snapshot(104., true);
    CHECK(second.samples == 2);
    CHECK(second.interval_samples == 1);
    CHECK(second.mean_interval_seconds == .5);
    CHECK(second.median_interval_seconds == .5);
    CHECK_FALSE(second.jitter_valid);
    for (double invalid : {0., 103., std::numeric_limits<double>::quiet_NaN(),
                           std::numeric_limits<double>::infinity()})
    {
        const auto result = counter.snapshot(invalid, true);
        CHECK_FALSE(result.intervals_valid);
        CHECK_FALSE(result.jitter_valid);
        CHECK(result.mean_interval_seconds == 0.);
        CHECK(result.median_interval_seconds == 0.);
        CHECK(result.mean_jitter_seconds == 0.);
    }
}

TEST_CASE("Presented interval capacity reports the retained subset without estimating missing intervals", "[presented-fps]")
{
    ALMetalPresentedFPS counter;
    counter.setEnabled(true, 100.);
    for (unsigned index = 1; index <= 2048; ++index) counter.observe(100. + index / 2048.);
    const auto full = counter.snapshot(101., true);
    CHECK(full.fps == counter.snapshot(101.).fps);
    CHECK(full.clipped);
    CHECK(full.samples == ALMetalPresentedFPS::capacity);
    CHECK(full.interval_samples == ALMetalPresentedFPS::capacity - 1);
    CHECK(full.mean_interval_seconds == 1. / 2048.);
    CHECK(full.median_interval_seconds == 1. / 2048.);
    CHECK(full.mean_jitter_seconds == 0.);
    const auto expired = counter.snapshot(102., true);
    CHECK_FALSE(expired.clipped);
    CHECK_FALSE(expired.intervals_valid);
    CHECK(expired.interval_samples == 0);
    CHECK(expired.mean_interval_seconds == 0.);
    CHECK(expired.median_interval_seconds == 0.);
    CHECK(expired.mean_jitter_seconds == 0.);
}
