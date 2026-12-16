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
