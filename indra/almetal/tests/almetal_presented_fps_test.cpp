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
    counter.observe(101.); // One timestamp cannot supply two elapsed intervals.
    CHECK(counter.snapshot(101.).samples == 50);
}

TEST_CASE("Presented FPS handles mixed cadence and excludes future observations", "[presented-fps]")
{
    ALMetalPresentedFPS counter;
    counter.setEnabled(true, 100.);
    for (double time : {100.01, 100.02, 100.04, 100.08, 100.09, 100.5, 101.})
        counter.observe(time);
    CHECK(counter.snapshot(100.5).samples == 6);
    CHECK(std::abs(counter.snapshot(100.5).fps - 5. / .49) < 1.e-10);
    CHECK(counter.snapshot(101.).samples == 7);
    CHECK(std::abs(counter.snapshot(101.).fps - 6. / .99) < 1.e-10);
}

TEST_CASE("Service ticks cannot inflate presented FPS and a stall expires to zero", "[presented-fps]")
{
    ALMetalPresentedFPS counter;
    counter.setEnabled(true, 100.);
    for (unsigned index = 1; index <= 25; ++index) counter.observe(100. + .04 * index);
    for (unsigned tick = 0; tick != 250; ++tick)
    {
        CHECK(counter.snapshot(101.).samples == 25);
        CHECK(std::abs(counter.snapshot(101.).fps - 25.) < 1.e-10);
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
    CHECK(current.fps == 0.);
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
    CHECK(std::abs(result.fps - 2. / .6) < 1.e-10);
    for (double invalid : {0., 99., std::numeric_limits<double>::infinity(),
                           std::numeric_limits<double>::quiet_NaN()})
        CHECK(counter.snapshot(invalid).fps == 0.);
}

TEST_CASE("Presented FPS ring pressure estimates the retained cadence and recovers after expiry", "[presented-fps]")
{
    ALMetalPresentedFPS counter;
    counter.setEnabled(true, 100.);
    for (unsigned index = 1; index <= 4096; ++index) counter.observe(100. + index / 4096.);
    const auto full = counter.snapshot(101.);
    CHECK(full.samples == ALMetalPresentedFPS::capacity);
    CHECK(full.clipped);
    CHECK(std::isfinite(full.fps));
    CHECK(std::abs(full.fps - 4096.) < 1.e-8);
    const auto stale = counter.snapshot(102.);
    CHECK(stale.samples == 0);
    CHECK(stale.fps == 0.);
    CHECK_FALSE(stale.clipped);
    // Lifetime wraps do not permanently mark an ordinary fresh window clipped.
    for (unsigned index = 0; index <= 30; ++index) counter.observe(102. + index / 30.);
    const auto normal = counter.snapshot(103.);
    CHECK(normal.samples == 30);
    CHECK(normal.fps == 30.);
    CHECK_FALSE(normal.clipped);
    const auto details = counter.snapshot(103., true);
    CHECK(details.intervals_valid);
    CHECK(std::isnan(details.frame_p95)); // Five-second history still truncated.
    CHECK(std::isfinite(counter.snapshot(106.5, true).frame_p95));

    ALMetalPresentedFPS coincident;
    coincident.setEnabled(true, 100.);
    for (std::size_t index = 0; index != ALMetalPresentedFPS::capacity; ++index)
        coincident.observe(101.);
    const auto zero_span = coincident.snapshot(101.);
    CHECK(zero_span.samples == 1);
    CHECK_FALSE(zero_span.clipped);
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
    CHECK(finished.fps == 1024.);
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
    CHECK(wrapped.samples == 512);
    CHECK_FALSE(wrapped.clipped);
    CHECK(std::isfinite(wrapped.fps));
}

TEST_CASE("Presented interval statistics are opt in and need completed intervals", "[presented-fps]")
{
    ALMetalPresentedFPS counter;
    counter.setEnabled(true, 100.);
    counter.observe(100.25);
    const auto fps_only = counter.snapshot(100.5);
    CHECK(fps_only.fps == 0.);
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

TEST_CASE("Out of order presented events coalesce duplicate display timestamps", "[presented-fps]")
{
    ALMetalPresentedFPS counter;
    counter.setEnabled(true, 100.);
    for (double time : {100.5, 100.25, 101.5, 100.75, 100.25, 100.5,
                        0., -1., std::numeric_limits<double>::quiet_NaN(),
                        std::numeric_limits<double>::infinity()}) counter.observe(time);
    const auto ties = counter.snapshot(101., true);
    CHECK(ties.samples == 3);
    CHECK(ties.fps == counter.snapshot(101.).fps);
    CHECK(ties.interval_samples == 2);
    CHECK(ties.mean_interval_seconds == .25);
    CHECK(ties.median_interval_seconds == .25);
    CHECK(ties.mean_jitter_seconds == 0.);

    ALMetalPresentedFPS coincident;
    coincident.setEnabled(true, 100.);
    for (unsigned index = 0; index != 3; ++index) coincident.observe(100.5);
    const auto zeros = coincident.snapshot(101., true);
    CHECK(zeros.samples == 1);
    CHECK(zeros.interval_samples == 0);
    CHECK_FALSE(zeros.intervals_valid);
    CHECK_FALSE(zeros.jitter_valid);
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

TEST_CASE("Presented plot history keeps chronological intervals without duplicate callbacks", "[presented-fps]")
{
    ALMetalPresentedFPS counter;
    ALMetalPresentedFPS::IntervalHistory history;
    counter.setEnabled(true, 100.);
    for (double time : {100.5, 100.25, 100.75, 100.25, 100.5}) counter.observe(time);
    const auto summary = counter.snapshot(101., true, &history);
    CHECK(summary.interval_samples == 2);
    CHECK(summary.mean_interval_seconds == .25);
    CHECK(summary.mean_jitter_seconds == 0.);
    CHECK(history.interval_samples == 2);
    CHECK(history.jitter_samples == 1);
    CHECK_FALSE(history.clipped);
    CHECK(history.interval_seconds[0] == .25);
    CHECK(history.interval_seconds[1] == .25);
    CHECK(history.jitter_seconds[0] == 0.);

    const auto history_only = counter.snapshot(101., false, &history);
    CHECK(history_only.fps == summary.fps);
    CHECK(history_only.samples == summary.samples);
    CHECK(history_only.interval_samples == 0);
    CHECK_FALSE(history_only.intervals_valid);
    CHECK_FALSE(history_only.jitter_valid);
    CHECK(history.interval_samples == 2);
    CHECK(history.jitter_samples == 1);
}

TEST_CASE("Presented plot history retains old native intervals independently of fresh summaries", "[presented-fps]")
{
    ALMetalPresentedFPS counter;
    ALMetalPresentedFPS::IntervalHistory history;
    counter.setEnabled(true, 100.);
    for (double time : {100.125, 100.25, 105., 105.25}) counter.observe(time);
    const auto first = counter.snapshot(105., true, &history);
    CHECK(first.interval_samples == 1);
    CHECK(first.mean_interval_seconds == 4.75);
    CHECK_FALSE(first.jitter_valid);
    CHECK(history.interval_samples == 2);
    CHECK(history.jitter_samples == 1);
    CHECK(history.interval_seconds[0] == .125);
    CHECK(history.interval_seconds[1] == 4.75);
    CHECK(history.jitter_seconds[0] == 4.625);
    const auto next = counter.snapshot(105.25, true, &history);
    CHECK(next.interval_samples == 2);
    CHECK(next.mean_interval_seconds == 2.5);
    CHECK(next.mean_jitter_seconds == 4.5);
    CHECK(history.interval_samples == 3);
    CHECK(history.jitter_samples == 2);
    CHECK(history.interval_seconds[2] == .25);
    CHECK(history.jitter_seconds[1] == 4.5);
    const auto stalled = counter.snapshot(107., true, &history);
    CHECK(stalled.samples == 0);
    CHECK_FALSE(stalled.intervals_valid);
    CHECK_FALSE(stalled.jitter_valid);
    CHECK(history.interval_samples == 3);
    CHECK(history.jitter_samples == 2);
}

TEST_CASE("Presented plot history resets counts on unavailable clocks and enable epochs", "[presented-fps]")
{
    ALMetalPresentedFPS counter;
    ALMetalPresentedFPS::IntervalHistory history;
    history.interval_seconds[0] = 123.;
    history.jitter_seconds[0] = 456.;
    history.interval_samples = 12;
    history.jitter_samples = 11;
    history.clipped = true;
    counter.snapshot(101., true, &history);
    CHECK(history.interval_samples == 0);
    CHECK(history.jitter_samples == 0);
    CHECK_FALSE(history.clipped);
    CHECK(history.interval_seconds[0] == 123.); // Counts reset; arrays are not cleared/copied.
    CHECK(history.jitter_seconds[0] == 456.);

    counter.setEnabled(true, 100.);
    counter.observe(100.25);
    counter.observe(100.5);
    counter.snapshot(101., true, &history);
    CHECK(history.interval_samples == 1);
    for (double invalid : {0., 100., std::numeric_limits<double>::quiet_NaN(),
                           std::numeric_limits<double>::infinity()})
    {
        history.interval_samples = 12;
        history.jitter_samples = 11;
        history.clipped = true;
        counter.snapshot(invalid, true, &history);
        CHECK(history.interval_samples == 0);
        CHECK(history.jitter_samples == 0);
        CHECK_FALSE(history.clipped);
    }
    counter.setEnabled(false, 102.);
    counter.snapshot(102., false, &history);
    CHECK(history.interval_samples == 0);
    counter.setEnabled(true, 103.);
    counter.observe(102.75);
    counter.observe(103.);
    counter.observe(103.25);
    counter.observe(105.); // Future timestamps cannot supply a history endpoint.
    counter.snapshot(103.5, true, &history);
    CHECK(history.interval_samples == 0);
    CHECK(history.jitter_samples == 0);
    counter.observe(103.75);
    counter.snapshot(104., true, &history);
    CHECK(history.interval_samples == 1);
    CHECK(history.interval_seconds[0] == .5);
    CHECK(history.jitter_samples == 0);
    CHECK_FALSE(history.clipped);
}

TEST_CASE("Presented plot history stays bounded after timestamp storage wraps", "[presented-fps]")
{
    ALMetalPresentedFPS counter;
    ALMetalPresentedFPS::IntervalHistory history;
    counter.setEnabled(true, 100.);
    for (unsigned index = 1; index <= 2048; ++index) counter.observe(100. + index / 2048.);
    const auto full = counter.snapshot(101., true, &history);
    CHECK(full.clipped);
    CHECK(history.clipped);
    CHECK(history.interval_samples == history.interval_seconds.size());
    CHECK(history.jitter_samples == history.jitter_seconds.size());
    CHECK(std::all_of(history.interval_seconds.begin(), history.interval_seconds.end(),
        [](double interval) { return interval == 1. / 2048.; }));
    CHECK(std::all_of(history.jitter_seconds.begin(), history.jitter_seconds.end(),
        [](double jitter) { return jitter == 0.; }));

    const auto stalled = counter.snapshot(102., true, &history);
    CHECK_FALSE(stalled.clipped); // Fresh-window capacity and retained-history capacity differ.
    CHECK_FALSE(stalled.intervals_valid);
    CHECK(history.clipped);
    CHECK(history.interval_samples == ALMetalPresentedFPS::capacity - 1);
    CHECK(history.jitter_samples == ALMetalPresentedFPS::capacity - 2);
    counter.setEnabled(false, 102.);
    counter.snapshot(102., true, &history);
    CHECK_FALSE(history.clipped);
    CHECK(history.interval_samples == 0);
    CHECK(history.jitter_samples == 0);
}

#include "../almetaloriginalframes.h"
#include <cstdio>

TEST_CASE("Elapsed intervals preserve fractional FPS and sub-Hz production", "[presented-fps][frame-timing]")
{
    struct Example { double rate; const char* text; };
    for (auto e : {Example{.5, "0.5"}, {1., "1.0"}, {4., "4.0"}, {13.42, "13.4"},
                   {22.30, "22.3"}, {23.976, "24.0"}, {29.97, "30.0"}, {30., "30.0"},
                   {59.94, "59.9"}, {60., "60.0"}, {90., "90.0"}, {119.88, "119.9"},
                   {120., "120.0"}, {144., "144.0"}})
    {
        CAPTURE(e.rate);
        ALMetalPresentedFPS counter;
        counter.setEnabled(true, 1.);
        for (int i = 0; i <= 3 * e.rate + 5; ++i)
        {
            const double t = 600000. + i / e.rate;
            counter.observe(t);
            const auto stats = counter.snapshot(t, true);
            if (!i) { CHECK_FALSE(stats.intervals_valid); continue; }
            // Host seconds around 600000 have ~0.12 ns spacing.
            REQUIRE(std::abs(stats.rate() - e.rate) < 3.e-6);
            char text[24];
            std::snprintf(text, sizeof(text), "%.1f", stats.rate());
            REQUIRE(std::string(text) == e.text);
        }
    }
}

TEST_CASE("Independent 100 Hz ticks, 20 originals and 35 displayed with 15 generated", "[presented-fps][frame-timing]")
{
    ALApplicationTickRate ticks;
    ALMetalFrameTiming original;
    ALMetalPresentedFPS display;
    display.setEnabled(true, 9.);
    for (int i = 0; i <= 200; ++i)
    {
        const double t = 10. + i / 100.;
        ticks.observe(t);
        if (i % 5 == 0) { original.observe(t); display.observe(t); }
    }
    // Offset generated images from every real timestamp. Deliberately
    // deliver out of order across a snapshot boundary.
    display.snapshot(11., true);
    for (int i = 29; i >= 0; --i) display.observe(10.01 + i / 15., true);
    const auto d = display.snapshot(12., true);
    CHECK(ticks.rate() == 100.);
    CHECK(original.snapshot(12.).rate() == 20.);
    CHECK(d.rate() == 35.);
    REQUIRE(d.generated_valid);
    CHECK(std::abs(d.generated_fps - 15.) < 1.e-10);
}

TEST_CASE("A 64 ms rendering tick and 9 ms service tick produce a regular 73 ms original", "[frame-timing]")
{
    ALApplicationTickRate ticks;
    ALMetalFrameTiming original;
    for (int i = 0; i <= 40; ++i)
    {
        const double t = 1. + i * .073;
        ticks.observe(t);
        original.observe(t);
        ticks.observe(t + .064);
    }
    const auto stats = original.snapshot(original.latest());
    CHECK(std::abs(stats.rate() - 1000. / 73.) < 1.e-10);
    CHECK(std::abs(stats.meanMS() - 73.) < 1.e-10);
    CHECK(stats.jitterMS() < 1.e-10);
    CHECK(ticks.rate() > 25.);
    CHECK(stats.events == 0);
}

TEST_CASE("Frame and jitter distributions are distinct and worsening counts immediately", "[frame-timing]")
{
    ALMetalFrameTiming timing;
    for (int ms : {0, 16, 32, 64, 80, 96}) timing.observe(100. + ms * .001);
    const auto s = timing.snapshot(100.1);
    auto close = [](double a, double b) { CHECK(std::abs(a - b) < 1.e-8); };
    close(s.meanMS(), 19.2);
    close(s.medianMS(), 16.);
    close(s.jitterMS(), 8.);
    close(s.cumulative_jitter, .032);
    close(s.frame_stddev, .0064);
    close(s.jitter_stddev, .008);
    close(s.normalized_variation, 1. / 3.);
    close(s.normalized_session, 1. / 3.);
    close(s.normalized_period, 1. / 3.);
    close(s.frame_p95, .0288);
    close(s.frame_p99, .03136);
    close(s.jitter_p95, .016);
    close(s.jitter_p99, .016);
    CHECK(s.events == 1);
    close(s.events_per_minute, 625.);
    CHECK(s.events_last_minute == 1.);
    CHECK(timing.snapshot(160.063).events_last_minute == 1.);
    CHECK(timing.snapshot(160.064).events_last_minute == 0.);
    CHECK(timing.snapshot(160.064).events == 1);
    timing.reset();
    for (auto t : {1., 2., 3.25, 4., 5.}) timing.observe(t, .25);
    CHECK(timing.snapshot(3.25).events == 0);
    CHECK(timing.snapshot(5.).events == 1);
}

TEST_CASE("World submission settlement excludes abandoned worlds, redraws and old sources", "[frame-timing]")
{
    using Queue = ALMetalOriginalFrames<int>;
    Queue q;
    CHECK_FALSE(q.submitted(1, 1., 0, true));
    CHECK(q.submitted(1, 1., 1, true));
    CHECK_FALSE(q.submitted(1, 1.1, 1, true));
    CHECK_FALSE(q.claimDisplay(1, 0));
    CHECK(q.claimDisplay(1, 1));
    CHECK_FALSE(q.claimDisplay(1, 1));
    CHECK(q.submitted(2, 1.1, 2, true));
    CHECK(q.submitted(3, 1.2, 3, false));
    CHECK_FALSE(q.submitted(2, 1.3, 2, true));
    std::vector<double> times;
    auto record = [&](double t, bool foreground) { times.push_back(t); CHECK(foreground == (t == 1.)); };
    q.drain([](int) { return Queue::Result::pending; }, record);
    CHECK(times.empty());
    q.drain([](int token) { return token == 2 ? Queue::Result::failed : Queue::Result::completed; }, record);
    REQUIRE(times.size() == 2);
    CHECK(times.front() == 1.);
    CHECK(times.back() == 1.2);
    CHECK(q.submitted(4, 1.3, 4, true));
    q = {};
    q.drain([](int) { return Queue::Result::completed; }, record);
    CHECK(times.size() == 2);
    CHECK_FALSE(q.claimDisplay(4, 4));
}

TEST_CASE("Mode changes reject late callbacks without erasing session evidence", "[presented-fps][frame-timing]")
{
    ALMetalPresentedFPS counter;
    counter.setEnabled(true, 1.);
    const auto ticket = counter.epoch();
    for (double t : {2., 2.125, 2.375}) counter.observeInEpoch(ticket, t, false);
    CHECK(counter.snapshot(2.4).events == 1);
    counter.discontinuity(4.);
    counter.observeInEpoch(ticket, 4.1, true);
    counter.observeInEpoch(counter.epoch(), 4.25, false);
    auto first = counter.snapshot(4.5, true);
    CHECK(first.samples == 1);
    CHECK_FALSE(first.intervals_valid);
    CHECK_FALSE(first.generated_valid);
    counter.observe(4.5);
    counter.observe(4.75);
    const auto s = counter.snapshot(4.75, true);
    CHECK(s.rate() == 4.);
    CHECK(s.jitterMS() == 0.);
    CHECK(s.events == 1);
    CHECK(s.cumulative_jitter == .125);
    CHECK(s.normalized_period == 0.);
}

TEST_CASE("Long sessions retire bounded periods without losing events or crossing gaps", "[frame-timing]")
{
    ALMetalFrameTiming t;
    double now = 3000000.;
    t.observe(now);
    for (int i = 1; i <= 20000; ++i)
    {
        now += (i % 2 ? .015625 : .03125);
        t.observe(now);
        if (i % 250 == 0)
        {
            const auto s = t.snapshot(now, true, nullptr, 3.);
            CHECK(s.events == i / 2);
            CHECK(s.frame_p95 == .03125);
            CHECK(s.jitter_p95 == .015625);
            CHECK_FALSE(s.clipped);
        }
    }
    const auto final = t.snapshot(now);
    CHECK(final.events_last_minute == 1280.);
    CHECK(final.events_per_minute == 1280.);
    CHECK(final.cumulative_jitter == 19999 * .015625);
    CHECK_FALSE(t.observe(now));
    CHECK_FALSE(t.observe(1.));
}
