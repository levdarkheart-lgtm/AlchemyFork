/**
 * @file alnativeframebudget_test.cpp
 * @brief Shared streaming/probe admission and actual owner-retirement contracts.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#include "linden_common.h"
#include "../alnativeframebudget.h"
#include "../../llimage/alimagedecodescheduler.h"
#include <catch2/catch_test_macros.hpp>
#include <algorithm>
#include <array>
#include <atomic>
#include <memory>
#include <vector>
#include <limits>
#include <thread>

namespace
{
using Budget = ALNativeFrameBudget;
Budget::FrameInputs frame(Budget::Frame id)
{
    Budget::FrameInputs input;
    input.frame = id;
    input.frame_interval_ns = 50'000'000;
    input.required_main_cpu_ns = 20'000'000;
    return input;
}

Budget::Limits small()
{
    Budget::Limits limits;
    limits.uploads_per_frame = 2;
    limits.uploads_in_flight = 2;
    limits.upload_bytes_per_frame = 16;
    limits.upload_bytes_in_flight = 16;
    limits.maximum_deferral_frames = 3;
    return limits;
}
Budget::Limits smallScene()
{
    auto limits = small();
    limits.scene_publications_per_frame = 2;
    limits.scene_publications_in_flight = 2;
    limits.scene_bytes_per_frame = 16;
    limits.scene_bytes_in_flight = 32;
    return limits;
}

TEST_CASE("Decode ahead remains available under main-only CPU or GPU wait pressure",
          "[native-frame-budget][decode-ahead][PPD-486][PPD-490]")
{
    constexpr auto GiB = std::uint64_t{1024} * 1024 * 1024;
    for (bool gpu_wait : {false, true})
    {
        INFO("main-only GPU wait=" << gpu_wait);
        Budget budget;
        auto input = frame(10);
        input.os_available_bytes = 16 * GiB;
        input.process_headroom_bytes = 24 * GiB;
        input.required_main_cpu_ns = gpu_wait ? 5'000'000 : 45'000'000;
        budget.beginFrame(input);
        if (gpu_wait) REQUIRE(budget.recordRequiredMainGpuWait(10, 41'000'000, 1'000'000));
        REQUIRE(budget.snapshot().main_busy);
        REQUIRE_FALSE(budget.snapshot().memory_pressure);
        CHECK(budget.snapshot().streaming.queued_input_bytes == 0);
        CHECK(budget.snapshot().uploads_in_flight == 0);
        CHECK(budget.snapshot().scene_publications_in_flight == 0);
        CHECK(budget.snapshot().preparation_in_flight == 0);
        for (unsigned current : {2u, 4u, 6u}) CHECK(budget.decodeCeiling(2, current, 6) == 6);
        // Main ownership still throttles optional work. The upload caller
        // retains its elapsed-time bound independently of this policy.
        CHECK_FALSE(budget.tryAcquire(Budget::Work::ordinary_probe, 0, 10));
        CHECK_FALSE(budget.tryAcquire(Budget::Work::hero_probe, 0, 10));
        CHECK_FALSE(budget.tryAcquire(Budget::Work::scene_publication, 1, 10));
        auto upload = budget.tryAcquire(Budget::Work::upload, 4, 10);
        REQUIRE(upload);
        CHECK(upload.reason == Budget::Reason::admitted);
        CHECK(budget.tryAcquire(Budget::Work::upload, 4, 10));
        CHECK(budget.snapshot().main_busy);
    }
}

TEST_CASE("Actual budget and decoder scheduler separate decode ahead from CPU thermal adaptation",
          "[native-frame-budget][decode-ahead][PPD-486]")
{
    using Scheduler = ALImageDecodeScheduler;
    constexpr auto GiB = std::uint64_t{1024} * 1024 * 1024;
    Budget budget;
    auto input = frame(1);
    input.os_available_bytes = 16 * GiB;
    input.process_headroom_bytes = 24 * GiB;
    input.required_main_cpu_ns = 45'000'000;
    budget.beginFrame(input);
    REQUIRE(budget.snapshot().main_busy);
    auto now = Scheduler::TimePoint{};
    const auto clock = [&] { return now; };
    const auto limits = Scheduler::Limits::fromTopology(10, {8, 2});
    REQUIRE(limits.minimum == 2);
    REQUIRE(limits.baseline == 4);
    REQUIRE(limits.maximum == 6);
    Scheduler::Pressure cool;
    cool.cpu_valid = true;
    cool.system_busy = 0.2;
    cool.main_thread_busy = 0.95; // Main alone does not imply all cores busy.
    cool.thermal_level = 0;
    for (bool adaptive : {false, true})
    {
        Scheduler gate(limits, adaptive, clock);
        auto stats = gate.snapshot();
        gate.setDownstreamCeiling(budget.decodeCeiling(stats.minimum, stats.current, stats.maximum));
        CHECK(gate.snapshot().downstream_ceiling == 6);
        CHECK(gate.snapshot().current == (adaptive ? 4 : 6));
        for (unsigned half_seconds = 1; half_seconds <= 6; ++half_seconds)
        {
            now += std::chrono::milliseconds(500);
            gate.tick(now, cool);
        }
        CHECK(gate.snapshot().current == (adaptive ? 4 : 6));
    }
    now = Scheduler::TimePoint{};
    Scheduler cpu(limits, true, clock);
    auto busy = cool;
    busy.system_busy = 0.95;
    busy.main_thread_busy = 0.90;
    for (unsigned half_seconds = 1; half_seconds <= 5; ++half_seconds)
    {
        now += std::chrono::milliseconds(500);
        cpu.setDownstreamCeiling(budget.decodeCeiling(2, cpu.snapshot().current, 6));
        cpu.tick(now, busy);
    }
    CHECK(cpu.snapshot().current == 2);
    CHECK(cpu.snapshot().transition_reason == "cpu-pressure");
    for (bool low_power : {false, true})
    {
        Scheduler capped(limits, true, clock);
        auto pressure = cool;
        pressure.low_power = low_power;
        pressure.thermal_level = low_power ? 0 : 2;
        capped.setDownstreamCeiling(budget.decodeCeiling(2, 4, 6));
        capped.tick(now, pressure);
        CHECK(capped.snapshot().current == 2);
        CHECK(capped.snapshot().transition_reason == (low_power ? "low-power" : "thermal-serious"));
    }
}

TEST_CASE("Decode ahead follows known CPU headroom with an explicit unknown fallback",
          "[native-frame-budget][decode-ahead][PPD-486]")
{
    constexpr auto MiB = std::uint64_t{1024} * 1024;
    constexpr auto GiB = MiB * 1024;
    std::uint64_t previous_target = 0;
    // Representative available-memory observations on32/64GiB machines;
    // installed RAM is not invented as currently available memory.
    for (unsigned physical_gib : {32u, 64u})
    {
        Budget budget;
        auto input = frame(1);
        input.os_available_bytes = physical_gib / 2 * GiB;
        input.process_headroom_bytes = physical_gib * 3 / 4 * GiB;
        budget.beginFrame(input);
        auto stats = budget.snapshot();
        REQUIRE(stats.decode_ahead_headroom_known);
        CHECK(stats.decode_ahead_target_bytes == input.os_available_bytes / 8 - 64 * MiB);
        CHECK(stats.decode_ahead_target_bytes > previous_target);
        previous_target = stats.decode_ahead_target_bytes;
        CHECK(stats.decode_ahead_release_bytes == stats.decode_ahead_target_bytes * 3 / 4);
        Budget::StreamingBacklog ready;
        ready.queued_requests = 6842;
        ready.queued_input_bytes = 64 * MiB;
        ready.pending_publications = 100;
        ready.pressure_requests = 100;
        budget.updateStreaming(ready);
        CHECK(budget.decodeCeiling(2, 4, 6) == 6); // Counts and GPU windows do not size CPU decode-ahead.
        ready.queued_input_bytes = stats.decode_ahead_target_bytes;
        budget.updateStreaming(ready);
        CHECK(budget.decodeCeiling(2, 4, 6) == 2);
        CHECK(budget.snapshot().decode_ahead_pressure);
    }
    Budget unknown;
    CHECK_FALSE(unknown.snapshot().decode_ahead_headroom_known);
    CHECK(unknown.snapshot().decode_ahead_target_bytes == 64 * MiB);
    CHECK(unknown.decodeCeiling(2, 4, 6) == 6);
    auto input = frame(1);
    input.process_headroom_bytes = 1024 * MiB; // One known source is useful; unknown OS stays unknown.
    unknown.beginFrame(input);
    CHECK(unknown.snapshot().decode_ahead_headroom_known);
    CHECK(unknown.snapshot().decode_ahead_target_bytes == 64 * MiB);
    input.frame = 2;
    input.process_headroom_bytes = 128 * MiB;
    unknown.beginFrame(input);
    CHECK(unknown.snapshot().memory_pressure);
    CHECK(unknown.decodeCeiling(2, 4, 6) == 2);
    CHECK(unknown.snapshot().decode_ahead_target_bytes == 0);
    input.frame = 3;
    input.process_headroom_bytes = input.minimum_headroom_bytes;
    unknown.beginFrame(input);
    CHECK_FALSE(unknown.snapshot().memory_pressure);
    for (unsigned i = 0; i < 5; ++i) CHECK(unknown.decodeCeiling(2, 4, 6) == 2); // Zero target cannot oscillate.
    input.frame = 4;
    input.process_headroom_bytes = 8 * GiB;
    unknown.beginFrame(input);
    CHECK(unknown.decodeCeiling(2, 2, 6) == 6);
}

TEST_CASE("Decode estimates combine with ready raw bytes and hysteresis without borrowing GPU credits",
          "[native-frame-budget][decode-ahead][PPD-486]")
{
    Budget budget(smallScene());
    auto input = frame(1);
    input.minimum_headroom_bytes = 20;
    input.os_available_bytes = 100;
    input.process_headroom_bytes = 200;
    budget.beginFrame(input);
    REQUIRE(budget.snapshot().decode_ahead_target_bytes == 10);
    REQUIRE(budget.snapshot().decode_ahead_release_bytes == 7);
    auto upload1 = budget.tryAcquire(Budget::Work::upload, 8);
    auto upload2 = budget.tryAcquire(Budget::Work::upload, 8);
    REQUIRE(upload1); REQUIRE(upload2);
    CHECK_FALSE(budget.tryAcquire(Budget::Work::upload, 1));
    CHECK(budget.decodeCeiling(2, 4, 6) == 6); // Real upload capacity remains full but raw CPU headroom is free.
    auto preparation = budget.tryAcquire(Budget::Work::preparation);
    auto scene = budget.tryAcquire(Budget::Work::scene_publication, 1);
    REQUIRE(preparation); REQUIRE(scene);
    CHECK(budget.decodeCeiling(2, 4, 6) == 6);
    auto estimate = budget.beginDecodeEstimate(6);
    CHECK(budget.snapshot().decode_estimates_in_flight == 1);
    CHECK(budget.snapshot().decode_estimated_bytes_in_flight == 6);
    Budget::StreamingBacklog ready;
    ready.queued_requests = 1000;
    ready.queued_input_bytes = 4;
    budget.updateStreaming(ready);
    CHECK(budget.snapshot().decode_estimated_bytes_in_flight == 6); // Main queue refresh cannot erase worker debt.
    CHECK(budget.snapshot().decode_ahead_pressure_bytes == 10);
    CHECK(budget.decodeCeiling(2, 4, 6) == 2);
    ready.queued_input_bytes = 3;
    budget.updateStreaming(ready);
    CHECK(budget.snapshot().decode_ahead_pressure_bytes == 9);
    CHECK(budget.decodeCeiling(2, 4, 6) == 2); // Below entry threshold still inside hysteresis.
    ready.queued_input_bytes = 1;
    budget.updateStreaming(ready);
    CHECK(budget.decodeCeiling(2, 2, 6) == 6); // Exact release boundary.
    ready.queued_input_bytes = 3;
    budget.updateStreaming(ready);
    CHECK(budget.decodeCeiling(2, 4, 6) == 6); // No chatter until target reached again.
    ready.queued_input_bytes = 4;
    budget.updateStreaming(ready);
    CHECK(budget.decodeCeiling(2, 4, 6) == 2);
    estimate.reset();
    CHECK(budget.decodeCeiling(2, 2, 6) == 6);
    CHECK(budget.snapshot().decode_estimates_in_flight == 0);
    ready.queued_input_bytes = 10;
    budget.updateStreaming(ready);
    CHECK(budget.decodeCeiling(0, 4, 3) == 1);
    CHECK(budget.decodeCeiling(7, 4, 3) == 7);
    budget.beginDrain();
    CHECK(budget.decodeCeiling(2, 2, 6) == 6);
    CHECK(budget.snapshot().uploads_in_flight == 2); // Drain does not revoke owners.
}

TEST_CASE("Decode estimate ownership survives moves errors overflow and concurrent completion",
          "[native-frame-budget][decode-ahead][PPD-486]")
{
    Budget budget;
    auto first = budget.beginDecodeEstimate(std::numeric_limits<std::uint64_t>::max() - 10);
    auto second = budget.beginDecodeEstimate(20);
    CHECK(budget.snapshot().decode_estimates_in_flight == 2);
    CHECK(budget.snapshot().decode_estimate_saturated);
    CHECK(budget.snapshot().decode_ahead_pressure_saturated);
    first.reset();
    CHECK(budget.snapshot().decode_estimated_bytes_in_flight == 20);
    CHECK_FALSE(budget.snapshot().decode_estimate_saturated);
    CHECK_FALSE(budget.snapshot().decode_ahead_pressure);
    Budget::DecodeEstimate moved(std::move(second));
    CHECK(budget.snapshot().decode_estimates_in_flight == 1);
    first = budget.beginDecodeEstimate(30);
    moved = std::move(first); // Retires old20 exactly once, transferring30.
    CHECK(budget.snapshot().decode_estimated_bytes_in_flight == 30);
    CHECK(budget.snapshot().decode_estimates_in_flight == 1);
    moved.reset(); moved.reset();
    CHECK(budget.snapshot().decode_estimates_in_flight == 0);
    {
        auto unknown = budget.beginDecodeEstimate(0, false);
        CHECK(budget.snapshot().decode_unknown_estimates_in_flight == 1);
        CHECK(budget.snapshot().decode_ahead_pressure_saturated);
        CHECK(budget.decodeCeiling(2, 4, 6) == 2);
    }
    CHECK(budget.snapshot().decode_unknown_estimates_in_flight == 0);
    try
    {
        auto failed = budget.beginDecodeEstimate(100);
        throw 1;
    }
    catch (int) {}
    CHECK(budget.snapshot().decode_estimates_in_flight == 0);
    CHECK(budget.snapshot().decode_estimated_bytes_in_flight == 0);
    Budget::DecodeEstimate outliving;
    {
        Budget temporary;
        outliving = temporary.beginDecodeEstimate(1);
    }
    outliving.reset(); // Shared state survives the public budget owner.
    constexpr unsigned count = 16;
    std::atomic<unsigned> entered{0};
    std::atomic<bool> release{false};
    std::vector<std::thread> workers;
    for (unsigned i = 0; i < count; ++i)
        workers.emplace_back([&]
        {
            auto active = budget.beginDecodeEstimate(4 * 1024 * 1024);
            entered.fetch_add(1, std::memory_order_release);
            while (!release.load(std::memory_order_acquire)) std::this_thread::yield();
        });
    while (entered.load(std::memory_order_acquire) != count) std::this_thread::yield();
    CHECK(budget.snapshot().decode_estimates_in_flight == count);
    CHECK(budget.snapshot().decode_estimated_bytes_in_flight == 64 * 1024 * 1024);
    CHECK(budget.decodeCeiling(2, 4, 6) == 2);
    release.store(true, std::memory_order_release);
    for (auto& worker : workers) worker.join();
    CHECK(budget.snapshot().decode_estimates_in_flight == 0);
    CHECK(budget.snapshot().decode_estimated_bytes_in_flight == 0);
    CHECK(budget.decodeCeiling(2, 2, 6) == 6);
}
}

TEST_CASE("Native frame budget keeps upload credits until their final completion owner retires",
          "[native-frame-budget]")
{
    Budget budget(small());
    budget.beginFrame(frame(1));
    auto first = budget.tryAcquire(Budget::Work::upload, 8);
    auto second = budget.tryAcquire(Budget::Work::upload, 8);
    REQUIRE(first); REQUIRE(second);
    auto native_completion_owner = first.credit;
    first.credit.reset();
    budget.beginFrame(frame(2));
    CHECK_FALSE(budget.tryAcquire(Budget::Work::upload, 1));
    CHECK(budget.snapshot().upload_bytes_in_flight == 16);
    native_completion_owner.reset();
    CHECK(budget.snapshot().upload_bytes_in_flight == 8);
    auto replacement = budget.tryAcquire(Budget::Work::upload, 8);
    REQUIRE(replacement);
    second.credit.reset(); replacement.credit.reset();
    CHECK(budget.snapshot().uploads_in_flight == 0);
    CHECK(budget.snapshot().retired == 3);
}

TEST_CASE("Native upload count defaults to32 and signed live values stay bounded",
          "[native-frame-budget][upload-setting]")
{
    Budget defaults;
    defaults.beginFrame(frame(1));
    for (unsigned i = 0; i != 32; ++i)
        REQUIRE(defaults.tryAcquire(Budget::Work::upload, 1));
    CHECK(defaults.tryAcquire(Budget::Work::upload, 1).reason == Budget::Reason::frame_work);

    const std::pair<std::int32_t, unsigned> cases[] = {
        {std::numeric_limits<std::int32_t>::min(), 1}, {-1, 1}, {0, 1},
        {1, 1}, {16, 16}, {32, 32}, {64, 64}, {65, 64},
        {std::numeric_limits<std::int32_t>::max(), 64}};
    for (const auto& [requested, expected] : cases)
    {
        INFO("requested upload count=" << requested);
        Budget budget;
        CHECK(budget.setUploadsPerFrame(requested) == expected);
        CHECK_FALSE(budget.snapshot().initialized);
        budget.beginFrame(frame(1));
        for (unsigned i = 0; i != expected; ++i)
            REQUIRE(budget.tryAcquire(Budget::Work::upload, 1));
        CHECK(budget.tryAcquire(Budget::Work::upload, 1).reason == Budget::Reason::frame_work);
        CHECK(budget.snapshot().retired == expected);
    }
}

TEST_CASE("Live upload edits never refill the frame or revoke held credits",
          "[native-frame-budget][upload-setting]")
{
    auto limits = small();
    limits.uploads_in_flight = 4;
    limits.upload_bytes_per_frame = limits.upload_bytes_in_flight = 64;
    Budget budget(limits);
    budget.beginFrame(frame(10));
    auto held = budget.tryAcquire(Budget::Work::upload, 8);
    REQUIRE(held);
    REQUIRE(budget.tryAcquire(Budget::Work::upload, 8));
    CHECK(budget.tryAcquire(Budget::Work::upload, 1).reason == Budget::Reason::frame_work);

    const auto before = budget.snapshot();
    CHECK(budget.setUploadsPerFrame(1) == 1);
    CHECK(budget.tryAcquire(Budget::Work::upload, 1).reason == Budget::Reason::frame_work);
    CHECK(budget.setUploadsPerFrame(4) == 4);
    const auto after = budget.snapshot();
    CHECK(after.uploads_this_frame == before.uploads_this_frame);
    CHECK(after.upload_bytes_this_frame == before.upload_bytes_this_frame);
    CHECK(after.uploads_in_flight == before.uploads_in_flight);
    CHECK(after.upload_bytes_in_flight == before.upload_bytes_in_flight);
    CHECK(after.admitted == before.admitted);
    CHECK(after.retired == before.retired);
    REQUIRE(budget.tryAcquire(Budget::Work::upload, 8));
    REQUIRE(budget.tryAcquire(Budget::Work::upload, 8));
    CHECK(budget.snapshot().uploads_this_frame == 4);
    budget.setUploadsPerFrame(4);
    budget.beginFrame(frame(10));
    budget.beginFrame(frame(9));
    CHECK(budget.tryAcquire(Budget::Work::upload, 1).reason == Budget::Reason::frame_work);
    budget.setUploadsPerFrame(1);
    budget.beginFrame(frame(11));
    REQUIRE(budget.tryAcquire(Budget::Work::upload, 8));
    CHECK(budget.tryAcquire(Budget::Work::upload, 1).reason == Budget::Reason::frame_work);
    CHECK(budget.snapshot().uploads_in_flight == 1);
    held.credit.reset();
    CHECK(budget.snapshot().uploads_in_flight == 0);
    CHECK(budget.snapshot().retired == budget.snapshot().admitted);
    budget.beginDrain();
    budget.setUploadsPerFrame(64);
    CHECK(budget.snapshot().draining);
}

TEST_CASE("A64 upload allowance retains independent in-flight and byte bounds",
          "[native-frame-budget][upload-setting]")
{
    Budget budget;
    budget.setUploadsPerFrame(64);
    budget.beginFrame(frame(1));
    std::vector<Budget::Lease> held;
    for (unsigned i = 0; i != 32; ++i)
    {
        auto upload = budget.tryAcquire(Budget::Work::upload, 1);
        REQUIRE(upload);
        held.push_back(upload.credit);
    }
    CHECK(budget.tryAcquire(Budget::Work::upload, 1).reason == Budget::Reason::in_flight);
    held.clear();
    for (unsigned i = 0; i != 32; ++i)
        REQUIRE(budget.tryAcquire(Budget::Work::upload, 1));
    CHECK(budget.tryAcquire(Budget::Work::upload, 1).reason == Budget::Reason::frame_work);
    CHECK(budget.snapshot().uploads_this_frame == 64);

    constexpr auto MiB = std::uint64_t{1024} * 1024;
    for (Budget::Frame f : {2, 3})
    {
        budget.beginFrame(frame(f));
        for (unsigned i = 0; i != 2; ++i)
        {
            auto upload = budget.tryAcquire(Budget::Work::upload, 16 * MiB);
            REQUIRE(upload);
            held.push_back(upload.credit);
        }
        const auto expected = f == 2 ? Budget::Reason::frame_work : Budget::Reason::in_flight;
        CHECK(budget.tryAcquire(Budget::Work::upload, 1).reason == expected);
    }
    budget.beginFrame(frame(4));
    CHECK(budget.snapshot().uploads_in_flight == 4);
    CHECK(budget.snapshot().upload_bytes_in_flight == 64 * MiB);
    CHECK(budget.tryAcquire(Budget::Work::upload, 1).reason == Budget::Reason::in_flight);
    held.clear();
    CHECK(budget.snapshot().retired == budget.snapshot().admitted);
    REQUIRE(budget.tryAcquire(Budget::Work::upload, 1));
}

TEST_CASE("Native frame budget progresses oversized uploads without permitting concurrent byte overflow",
          "[native-frame-budget]")
{
    Budget budget(small());
    budget.beginFrame(frame(7));
    auto oversized = budget.tryAcquire(Budget::Work::upload, 64);
    REQUIRE(oversized);
    CHECK_FALSE(budget.tryAcquire(Budget::Work::upload, 1));
    budget.beginFrame(frame(8));
    CHECK_FALSE(budget.tryAcquire(Budget::Work::upload, 1));
    oversized.credit.reset();
    CHECK(budget.tryAcquire(Budget::Work::upload, 1));
    Budget overflow;
    auto maximum = overflow.tryAcquire(Budget::Work::upload, Budget::unknown_bytes);
    REQUIRE(maximum);
    CHECK_FALSE(overflow.tryAcquire(Budget::Work::upload, 1));
}

TEST_CASE("Native frame budget shares main and streaming debt while guaranteeing aged view progress",
          "[native-frame-budget][PPD-490]")
{
    Budget budget(small());
    auto input = frame(10);
    input.required_main_cpu_ns = 45'000'000;
    budget.beginFrame(input);
    CHECK(budget.decodeCeiling(2, 4, 6) == 6); // Main pressure still paces optional views, not parallel decoding.
    auto upload = budget.tryAcquire(Budget::Work::upload, 4, 10);
    REQUIRE(upload);
    CHECK(upload.reason == Budget::Reason::admitted);
    CHECK(budget.tryAcquire(Budget::Work::upload, 4, 10));
    CHECK_FALSE(budget.tryAcquire(Budget::Work::ordinary_probe, 0, 10));
    auto ordinary = budget.tryAcquire(Budget::Work::ordinary_probe, 0, 7);
    auto hero = budget.tryAcquire(Budget::Work::hero_probe, 0, 7);
    REQUIRE(ordinary); REQUIRE(hero);
    CHECK(ordinary.reason == Budget::Reason::progress);
    CHECK_FALSE(budget.tryAcquire(Budget::Work::ordinary_probe, 0, 7));
    budget.beginFrame(frame(11));
    Budget::StreamingBacklog backlog;
    backlog.queued_requests = 2;
    backlog.queued_input_bytes = budget.snapshot().decode_ahead_target_bytes;
    backlog.oldest_request_frame = 7;
    budget.updateStreaming(backlog);
    CHECK(budget.decodeCeiling(2, 4, 6) == 2);
    budget.updateStreaming({});
    CHECK(budget.decodeCeiling(2, 4, 6) == 6);
    auto preparation = budget.tryAcquire(Budget::Work::preparation);
    REQUIRE(preparation);
    CHECK(budget.decodeCeiling(2, 4, 6) == 6); // Preparation owns a separate CPU/byte lane.
}

TEST_CASE("Nested frames cannot refill native work and draining does not require future ticks",
          "[native-frame-budget]")
{
    Budget budget(small());
    budget.beginFrame(frame(3));
    { auto a = budget.tryAcquire(Budget::Work::upload, 8); REQUIRE(a); }
    { auto b = budget.tryAcquire(Budget::Work::upload, 8); REQUIRE(b); }
    budget.beginFrame(frame(3));
    budget.beginFrame(frame(2));
    CHECK_FALSE(budget.tryAcquire(Budget::Work::upload, 1));
    CHECK(budget.snapshot().frame == 3);
    budget.beginDrain();
    CHECK(budget.tryAcquire(Budget::Work::upload, 1));
    CHECK(budget.decodeCeiling(2, 2, 6) == 6);
    CHECK_FALSE(budget.tryAcquire(Budget::Work::preparation));
    CHECK_FALSE(budget.tryAcquire(Budget::Work::ordinary_probe));
}

TEST_CASE("Native completion credits safely outlive the frame policy owner",
          "[native-frame-budget]")
{
    Budget::Lease completion;
    {
        Budget budget;
        budget.beginFrame(frame(1));
        completion = budget.tryAcquire(Budget::Work::upload, 1024).credit;
        REQUIRE(completion);
    }
    completion.reset();
    SUCCEED("Completion retirement does not borrow the destroyed policy owner");
}

TEST_CASE("A single large native upload retains its own credit independently of CPU decode ahead",
          "[native-frame-budget][PPD-121]")
{
    Budget budget;
    budget.beginFrame(frame(1));
    CHECK(budget.decodeCeiling(2, 4, 6) == 6);
    auto upload = budget.tryAcquire(Budget::Work::upload, 64ULL * 1024 * 1024);
    REQUIRE(upload);
    const auto occupied = budget.snapshot();
    CHECK(occupied.streaming.queued_requests == 0);
    CHECK(occupied.streaming.queued_input_bytes == 0);
    CHECK(occupied.uploads_in_flight == 1);
    CHECK(occupied.uploads_in_flight < Budget::Limits{}.uploads_in_flight);
    CHECK(budget.decodeCeiling(2, 4, 6) == 6);
    CHECK_FALSE(budget.tryAcquire(Budget::Work::upload, 1));

    // Submission/publication does not release the credit held by its actual
    // completion owner. CPU decode-ahead does not consume that GPU lane.
    auto completion_owner = upload.credit;
    upload.credit.reset();
    budget.beginFrame(frame(2));
    CHECK(budget.decodeCeiling(2, 4, 6) == 6);
    CHECK(budget.snapshot().retired == 0);
    completion_owner.reset();
    CHECK(budget.snapshot().upload_bytes_in_flight == 0);
    CHECK(budget.snapshot().retired == 1);
    CHECK(budget.decodeCeiling(2, 2, 6) == 6);
    CHECK(budget.tryAcquire(Budget::Work::upload, 1));
}

TEST_CASE("An optional update group shares one credit across every selected face command",
          "[native-frame-budget]")
{
    Budget budget(small());
    auto input = frame(10);
    input.required_main_cpu_ns = 45'000'000;
    budget.beginFrame(input);
    auto ordinary = budget.tryAcquire(Budget::Work::ordinary_probe, 0, 7);
    auto hero = budget.tryAcquire(Budget::Work::hero_probe, 0, 7);
    REQUIRE(ordinary); REQUIRE(hero);
    std::vector<Budget::Lease> selected_faces(6, ordinary.credit);
    ordinary.credit.reset();
    CHECK(budget.snapshot().optional_views_in_flight == 2);
    CHECK(budget.snapshot().optional_views_this_frame == 2);
    for (unsigned face = 0; face < 5; ++face) selected_faces[face].reset();
    CHECK(budget.snapshot().optional_views_in_flight == 2);
    selected_faces.back().reset();
    CHECK(budget.snapshot().optional_views_in_flight == 1);
    hero.credit.reset();
    CHECK(budget.snapshot().optional_views_in_flight == 0);
    CHECK(budget.snapshot().retired == 2);
}

TEST_CASE("Native source publication credits retain independent scene debt through final retirement",
          "[native-frame-budget][scene-publication]")
{
    Budget budget(smallScene());budget.beginFrame(frame(1));
    auto first = budget.tryAcquire(Budget::Work::scene_publication, 8, 1);
    auto upload = budget.tryAcquire(Budget::Work::upload, 4);
    auto probe = budget.tryAcquire(Budget::Work::ordinary_probe);
    auto preparation = budget.tryAcquire(Budget::Work::preparation);
    REQUIRE(first);REQUIRE(upload);REQUIRE(probe);REQUIRE(preparation);
    CHECK(first.credit->work() == Budget::Work::scene_publication);
    CHECK(first.credit->logicalBytes() == 8);
    auto completion_owner = first.credit;first.credit.reset();
    auto second = budget.tryAcquire(Budget::Work::scene_publication, 8, 1);REQUIRE(second);
    auto state = budget.snapshot();
    CHECK(state.scene_publications_in_flight == 2);CHECK(state.scene_bytes_in_flight == 16);
    CHECK(state.scene_publications_this_frame == 2);CHECK(state.scene_bytes_this_frame == 16);
    CHECK(state.uploads_in_flight == 1);CHECK(state.upload_bytes_in_flight == 4);
    CHECK(state.uploads_this_frame == 1);CHECK(state.upload_bytes_this_frame == 4);
    CHECK(state.optional_views_in_flight == 1);CHECK(state.optional_views_this_frame == 1);
    CHECK(state.preparation_in_flight == 1);CHECK(state.streaming.pending_publications == 0);
    second.credit.reset();
    CHECK(budget.snapshot().scene_publications_in_flight == 1);
    CHECK(budget.snapshot().scene_bytes_in_flight == 8);
    CHECK(budget.tryAcquire(Budget::Work::scene_publication, 1, 1).reason == Budget::Reason::frame_work);
    budget.beginFrame(frame(2));state = budget.snapshot();
    CHECK(state.scene_publications_this_frame == 0);CHECK(state.scene_bytes_this_frame == 0);
    CHECK(state.scene_publications_in_flight == 1);CHECK(state.scene_bytes_in_flight == 8);
    auto replacement = budget.tryAcquire(Budget::Work::scene_publication, 16, 2);REQUIRE(replacement);
    CHECK(budget.snapshot().scene_bytes_in_flight == 24);
    completion_owner.reset();
    CHECK(budget.snapshot().scene_bytes_in_flight == 16);
    CHECK(budget.snapshot().uploads_in_flight == 1);CHECK(budget.snapshot().optional_views_in_flight == 1);
    replacement.credit.reset();state = budget.snapshot();
    CHECK(state.scene_publications_in_flight == 0);CHECK(state.scene_bytes_in_flight == 0);
    CHECK(state.scene_publications_this_frame == 1);CHECK(state.scene_bytes_this_frame == 16);
}

TEST_CASE("Native source publication enforces separate frame and active byte ceilings",
          "[native-frame-budget][scene-publication]")
{
    auto limits = smallScene();limits.scene_publications_per_frame = limits.scene_publications_in_flight = 8;
    limits.scene_bytes_in_flight = 24;Budget budget(limits);budget.beginFrame(frame(1));
    auto first = budget.tryAcquire(Budget::Work::scene_publication, 10);REQUIRE(first);
    CHECK(budget.tryAcquire(Budget::Work::scene_publication, 7).reason == Budget::Reason::frame_work);
    auto second = budget.tryAcquire(Budget::Work::scene_publication, 6);REQUIRE(second);
    CHECK(budget.snapshot().scene_bytes_this_frame == 16);
    budget.beginFrame(frame(2));
    CHECK(budget.tryAcquire(Budget::Work::scene_publication, 9).reason == Budget::Reason::in_flight);
    auto third = budget.tryAcquire(Budget::Work::scene_publication, 8);REQUIRE(third);
    CHECK(budget.snapshot().scene_bytes_in_flight == 24);
    CHECK(budget.snapshot().uploads_in_flight == 0);CHECK(budget.snapshot().upload_bytes_in_flight == 0);
    CHECK(budget.decodeCeiling(2, 4, 6) == 6); // Scene bytes retain their own owner limit.
    auto upload = budget.tryAcquire(Budget::Work::upload, 8);REQUIRE(upload);
    first.credit.reset();second.credit.reset();
    CHECK(budget.snapshot().scene_bytes_in_flight == 8);
    auto fourth = budget.tryAcquire(Budget::Work::scene_publication, 8);REQUIRE(fourth);
    CHECK(budget.snapshot().scene_bytes_this_frame == 16);
    CHECK(budget.snapshot().scene_bytes_in_flight == 16);
    CHECK(budget.snapshot().upload_bytes_in_flight == 8);
}

TEST_CASE("Aged dirty source work progresses during busy or pressured frames without borrowing other lanes",
          "[native-frame-budget][scene-publication]")
{
    Budget budget(smallScene());auto busy = frame(10);busy.required_main_cpu_ns = 45'000'000;
    budget.beginFrame(busy);
    CHECK(budget.tryAcquire(Budget::Work::scene_publication, 8, 10).reason == Budget::Reason::frame_work);
    auto source = budget.tryAcquire(Budget::Work::scene_publication, 8, 7);REQUIRE(source);
    CHECK(source.reason == Budget::Reason::progress);
    CHECK(budget.tryAcquire(Budget::Work::scene_publication, 8, 7).reason == Budget::Reason::frame_work);
    auto upload = budget.tryAcquire(Budget::Work::upload, 4, 10);
    auto ordinary = budget.tryAcquire(Budget::Work::ordinary_probe, 0, 7);
    auto hero = budget.tryAcquire(Budget::Work::hero_probe, 0, 7);
    REQUIRE(upload);REQUIRE(ordinary);REQUIRE(hero);
    CHECK(budget.snapshot().uploads_this_frame == 1);CHECK(budget.snapshot().optional_views_this_frame == 2);
    source.credit.reset();
    CHECK_FALSE(budget.tryAcquire(Budget::Work::scene_publication, 1, 7)); // one progress batch per frame, even after abandon.
    auto pressured = frame(11);pressured.os_available_bytes = 0;budget.beginFrame(pressured);
    CHECK(budget.tryAcquire(Budget::Work::scene_publication, 8, 11).reason == Budget::Reason::memory_pressure);
    auto aged = budget.tryAcquire(Budget::Work::scene_publication, 8, 8);REQUIRE(aged);
    CHECK(aged.reason == Budget::Reason::progress);CHECK(budget.snapshot().scene_publications_this_frame == 1);
    budget.beginFrame(frame(12));
    auto fresh = budget.tryAcquire(Budget::Work::scene_publication, 8, 12);REQUIRE(fresh);
    CHECK(fresh.reason == Budget::Reason::admitted);
    CHECK(budget.tryAcquire(Budget::Work::scene_publication, 1, 0).reason == Budget::Reason::in_flight);
    CHECK(budget.snapshot().scene_bytes_in_flight == 16);
}

TEST_CASE("An oversized source batch progresses alone but can never exceed the hard scene metadata ceiling",
          "[native-frame-budget][scene-publication]")
{
    auto limits = smallScene();limits.scene_bytes_per_frame = 8;Budget budget(limits);budget.beginFrame(frame(1));
    auto small = budget.tryAcquire(Budget::Work::scene_publication, 4);REQUIRE(small);
    CHECK_FALSE(budget.tryAcquire(Budget::Work::scene_publication, 24));
    small.credit.reset();CHECK_FALSE(budget.tryAcquire(Budget::Work::scene_publication, 24));
    budget.beginFrame(frame(2));
    auto oversized = budget.tryAcquire(Budget::Work::scene_publication, 24);REQUIRE(oversized);
    CHECK(oversized.reason == Budget::Reason::progress);
    CHECK(budget.snapshot().scene_bytes_this_frame == 24);CHECK(budget.snapshot().scene_bytes_in_flight == 24);
    CHECK(budget.tryAcquire(Budget::Work::scene_publication, 1).reason == Budget::Reason::in_flight);
    budget.beginFrame(frame(3));
    CHECK(budget.tryAcquire(Budget::Work::scene_publication, 1).reason == Budget::Reason::in_flight);
    auto queued_owner = oversized.credit;oversized.credit.reset();
    CHECK_FALSE(budget.tryAcquire(Budget::Work::scene_publication, 1));
    auto upload = budget.tryAcquire(Budget::Work::upload, 4);REQUIRE(upload);
    auto probe = budget.tryAcquire(Budget::Work::ordinary_probe);REQUIRE(probe);
    queued_owner.reset();
    CHECK(budget.snapshot().scene_bytes_in_flight == 0);
    CHECK(budget.tryAcquire(Budget::Work::scene_publication, 33).reason == Budget::Reason::in_flight);
    auto recovered = budget.tryAcquire(Budget::Work::scene_publication, 8);REQUIRE(recovered);
    CHECK(budget.snapshot().upload_bytes_in_flight == 4);CHECK(budget.snapshot().optional_views_in_flight == 1);
}

TEST_CASE("Source publication startup bounds checked sums and stale frame plans cannot wrap or refill debt",
          "[native-frame-budget][scene-publication]")
{
    Budget startup(smallScene());
    auto first = startup.tryAcquire(Budget::Work::scene_publication, 8);REQUIRE(first);
    auto second = startup.tryAcquire(Budget::Work::scene_publication, 8);REQUIRE(second);
    CHECK(startup.decodeCeiling(2, 4, 6) == 6);
    CHECK_FALSE(startup.tryAcquire(Budget::Work::scene_publication, 1));
    first.credit.reset();second.credit.reset();
    CHECK(startup.decodeCeiling(2, 4, 6) == 6);
    CHECK(startup.tryAcquire(Budget::Work::scene_publication, 1).reason == Budget::Reason::frame_work);
    startup.beginFrame(frame(3));
    {auto source = startup.tryAcquire(Budget::Work::scene_publication, 8);REQUIRE(source);}
    {auto source = startup.tryAcquire(Budget::Work::scene_publication, 8);REQUIRE(source);}
    startup.beginFrame(frame(3));startup.beginFrame(frame(2));
    CHECK(startup.snapshot().frame == 3);CHECK(startup.snapshot().scene_bytes_this_frame == 16);
    CHECK_FALSE(startup.tryAcquire(Budget::Work::scene_publication, 1));
    CHECK(startup.decodeCeiling(2, 4, 6) == 6); // Frame/source credit accounting is independent of decode-ahead.

    auto limits = smallScene();limits.scene_bytes_per_frame = limits.scene_bytes_in_flight = Budget::unknown_bytes;
    Budget checked(limits);auto maximum = checked.tryAcquire(Budget::Work::scene_publication, Budget::unknown_bytes);REQUIRE(maximum);
    CHECK(checked.snapshot().scene_bytes_in_flight == Budget::unknown_bytes);
    CHECK(checked.decodeCeiling(2, 4, 6) == 6);
    CHECK_FALSE(checked.tryAcquire(Budget::Work::scene_publication, 1));
    maximum.credit.reset();CHECK(checked.snapshot().scene_bytes_in_flight == 0);
    CHECK(checked.decodeCeiling(2, 4, 6) == 6);
    CHECK(checked.snapshot().scene_bytes_this_frame == Budget::unknown_bytes);
    CHECK(checked.tryAcquire(Budget::Work::scene_publication, 1).reason == Budget::Reason::frame_work);
    checked.beginFrame(frame(1));CHECK(checked.tryAcquire(Budget::Work::scene_publication, 1));
}

TEST_CASE("Actual source and preparation credits do not replace the CPU decode ahead memory lane",
          "[native-frame-budget][scene-publication]")
{
    Budget budget;budget.beginFrame(frame(1));std::vector<Budget::Lease> sources;
    CHECK(budget.decodeCeiling(2, 4, 6) == 6);
    sources.push_back(budget.tryAcquire(Budget::Work::scene_publication, 1).credit);REQUIRE(sources.back());
    CHECK(budget.decodeCeiling(2, 4, 6) == 6);
    auto preparation = budget.tryAcquire(Budget::Work::preparation);REQUIRE(preparation);
    CHECK(budget.decodeCeiling(2, 4, 6) == 6);
    for(unsigned i = 0; i < 3; ++i)
    {sources.push_back(budget.tryAcquire(Budget::Work::scene_publication, 1).credit);REQUIRE(sources.back());}
    CHECK(budget.decodeCeiling(2, 4, 6) == 6);CHECK(budget.decodeCeiling(0, 4, 3) == 3);
    CHECK(budget.decodeCeiling(7, 4, 3) == 7);
    auto state = budget.snapshot();CHECK(state.uploads_in_flight == 0);CHECK(state.upload_bytes_in_flight == 0);
    CHECK(state.streaming.pending_publications == 0);CHECK(state.optional_views_in_flight == 0);
    sources.clear();CHECK(budget.decodeCeiling(2, 4, 6) == 6);
    preparation.credit.reset();CHECK(budget.decodeCeiling(2, 4, 6) == 6);
    budget.beginFrame(frame(2));
    auto large = budget.tryAcquire(Budget::Work::scene_publication, Budget::Limits{}.scene_bytes_in_flight);REQUIRE(large);
    CHECK(budget.snapshot().scene_publications_in_flight == 1);CHECK(budget.decodeCeiling(2, 4, 6) == 6);
    large.credit.reset();CHECK(budget.decodeCeiling(2, 4, 6) == 6);
}

TEST_CASE("Scene credits survive policy destruction and draining admits no new source publication",
          "[native-frame-budget][scene-publication]")
{
    Budget::Lease command_owner;
    {
        Budget budget(smallScene());budget.beginFrame(frame(1));
        auto source = budget.tryAcquire(Budget::Work::scene_publication, 8);REQUIRE(source);
        command_owner = source.credit;source.credit.reset();budget.beginDrain();
        CHECK(budget.tryAcquire(Budget::Work::scene_publication, 1).reason == Budget::Reason::draining);
        budget.beginFrame(frame(2));CHECK_FALSE(budget.tryAcquire(Budget::Work::scene_publication, 1));
        CHECK(budget.snapshot().scene_bytes_in_flight == 8);
        CHECK(budget.tryAcquire(Budget::Work::upload, 1)); // existing shutdown upload behavior is retained.
        CHECK(budget.decodeCeiling(2, 4, 6) == 6);
    }
    command_owner.reset();
    SUCCEED("Actual command credit retires without borrowing the destroyed policy owner");
}

TEST_CASE("Optional cohort stability requires distinct outer frames without consuming credits",
          "[native-frame-budget][cohort-compilation][cohort-stability]")
{
    using Owner=ALNativeCohortCompilationAdmission;
    Budget budget(smallScene());Owner owner;const Owner::ProducerStamp producer{17,1};
    budget.beginFrame(frame(0));const auto untouched=budget.snapshot();
    CHECK_FALSE(owner.deferUnstableRevision(0)); // default remains immediate
    REQUIRE(owner.deferUnstableRevision(0,producer));CHECK(owner.pendingSince()==0);
    CHECK(owner.lastConsideredFrame()==0);CHECK_FALSE(owner.lastAdmittedFrame());
    for(unsigned view=0;view<4;++view)CHECK(owner.deferUnstableRevision(0,producer));
    CHECK_FALSE(owner.tryAcquire(budget,8));
    CHECK(budget.snapshot().admitted==untouched.admitted);CHECK(budget.snapshot().deferred==untouched.deferred);
    CHECK(budget.snapshot().scene_publications_this_frame==0);
    budget.beginFrame(frame(1));REQUIRE_FALSE(owner.deferUnstableRevision(1,producer));
    {
        auto credit=owner.tryAcquire(budget,8);REQUIRE(credit);CHECK(owner.lastAdmittedFrame()==1);
        CHECK(owner.deferUnstableRevision(1,producer));CHECK_FALSE(owner.tryAcquire(budget,8));
        owner.publicationCompleted();CHECK_FALSE(owner.pending());
    }
    CHECK(budget.snapshot().scene_publications_in_flight==0);
    // Cache-only loss does not change the producer stamp or require two more
    // observations. A skipped outer frame is distinct; adjacency is not needed.
    budget.beginFrame(frame(8));REQUIRE_FALSE(owner.deferUnstableRevision(8,producer));
    auto reused=owner.tryAcquire(budget,8);REQUIRE(reused);CHECK(owner.pendingSince()==8);
    CHECK(owner.lastConsideredFrame()==8);CHECK(owner.deferUnstableRevision(7,Owner::ProducerStamp{99,1}));
    CHECK(owner.lastConsideredFrame()==8);CHECK(owner.pendingSince()==8);
    owner.publicationCompleted();CHECK_FALSE(owner.pending());
    CHECK(owner.deferUnstableRevision(7,Owner::ProducerStamp{99,1}));
    CHECK_FALSE(owner.pending());CHECK(owner.lastConsideredFrame()==8); // PPD239: no false old pending age.
}

TEST_CASE("Cohort stability resets for a new revision or publisher and ignores stale observations",
          "[native-frame-budget][cohort-compilation][cohort-stability]")
{
    using Owner=ALNativeCohortCompilationAdmission;
    Budget budget(smallScene());Owner owner;
    budget.beginFrame(frame(0));CHECK(owner.deferUnstableRevision(0,Owner::ProducerStamp{41,1}));
    budget.beginFrame(frame(1));CHECK(owner.deferUnstableRevision(1,Owner::ProducerStamp{41,2}));
    CHECK(owner.pendingSince()==0);CHECK(owner.lastConsideredFrame()==1);
    CHECK(owner.deferUnstableRevision(0,Owner::ProducerStamp{41,1}));
    budget.beginFrame(frame(2));REQUIRE_FALSE(owner.deferUnstableRevision(2,Owner::ProducerStamp{41,2}));
    // Observation alone does not grant service or move consideration. A
    // regressing observation cannot replace this newer stamp's evidence.
    CHECK(owner.deferUnstableRevision(1,Owner::ProducerStamp{41,3}));
    CHECK(owner.lastConsideredFrame()==1);CHECK_FALSE(owner.lastAdmittedFrame());
    REQUIRE_FALSE(owner.deferUnstableRevision(2,Owner::ProducerStamp{41,2}));
    {auto granted=owner.tryAcquire(budget,8);REQUIRE(granted);}
    budget.beginFrame(frame(3));CHECK(owner.deferUnstableRevision(3,Owner::ProducerStamp{42,2}));
    CHECK(owner.pendingSince()==0);CHECK(owner.lastAdmittedFrame()==2);
    budget.beginFrame(frame(4));REQUIRE_FALSE(owner.deferUnstableRevision(4,Owner::ProducerStamp{42,2}));
    {auto granted=owner.tryAcquire(budget,8);REQUIRE(granted);owner.publicationCompleted();}
    budget.beginFrame(frame(5));CHECK(owner.deferUnstableRevision(5,Owner::ProducerStamp{0,2}));
    CHECK(budget.snapshot().scene_publications_this_frame==0);
    budget.beginFrame(frame(6));REQUIRE_FALSE(owner.deferUnstableRevision(6,Owner::ProducerStamp{42,2}));
    budget.beginDrain();CHECK_FALSE(owner.tryAcquire(budget,8));CHECK(owner.pendingSince()==5);
    CHECK(budget.snapshot().scene_publications_in_flight==0);
}

TEST_CASE("Stable failed CPU cohorts retain fairness with later page and bank publication",
          "[native-frame-budget][cohort-compilation][cohort-stability][PPD-214]")
{
    using Owner=ALNativeCohortCompilationAdmission;
    for(bool pressure:{false,true})
    {
        CAPTURE(pressure);Budget budget(smallScene());std::array<Owner,65> cpu;
        bool pages=false,commands=false;std::optional<Budget::Frame> command_pending;
        Budget::Lease page_completion,command_completion;unsigned services=0,unstable=0;
        for(Budget::Frame id=0;id<24;++id)
        {
            auto input=frame(id);if(pressure)input.os_available_bytes=0;else input.required_main_cpu_ns=45'000'000;
            budget.beginFrame(input);std::array<unsigned,65> order;
            for(unsigned i=0;i<order.size();++i){order[i]=i;cpu[i].notePending(id);}
            std::sort(order.begin(),order.end(),[&](unsigned a,unsigned b){return cpu[a].priority(a)<cpu[b].priority(b);});
            for(unsigned i:order)
            {
                // Half the optional owners never stabilize. They must not
                // reserve a busy progress turn or manufacture budget denials.
                const Owner::ProducerStamp stamp{U64(i)+1,i%2?id+1:1};
                const auto before=budget.snapshot();
                if(cpu[i].deferUnstableRevision(id,stamp))
                {
                    ++unstable;CHECK(budget.snapshot().admitted==before.admitted);
                    CHECK(budget.snapshot().deferred==before.deferred);continue;
                }
                auto admitted=cpu[i].tryAcquire(budget,8);if(admitted){++services;CHECK(cpu[i].pendingSince()==0);}
                // No completed publication: local credit retires on failure,
                // preserving original pending age and last-service fairness.
            }
            if(!pages)
            {
                auto credit=budget.tryAcquire(Budget::Work::scene_publication,8,0);
                if(credit){pages=true;page_completion=credit.credit;command_pending=id;}
            }
            if(pages&&!commands)
            {
                auto credit=budget.tryAcquire(Budget::Work::scene_publication,8,*command_pending);
                if(credit){commands=true;command_completion=credit.credit;}
            }
            if(commands){page_completion.reset();command_completion.reset();}
            CHECK(budget.snapshot().scene_publications_this_frame<=1);
            CHECK(budget.snapshot().scene_publications_in_flight<=2);
        }
        REQUIRE(pages);REQUIRE(commands);CHECK(services>0);CHECK(unstable>24);
        CHECK(budget.snapshot().scene_publications_in_flight==0);
    }
}

TEST_CASE("Cohort compilation is considered once across main and probe and owns no idle credit",
          "[native-frame-budget][cohort-compilation]")
{
    Budget budget(smallScene());budget.beginFrame(frame(0));
    ALNativeCohortCompilationAdmission owner;
    owner.notePending(0);
    REQUIRE(owner.pendingSince());CHECK(*owner.pendingSince() == 0);
    {
        auto main = owner.tryAcquire(budget, 8);REQUIRE(main);
        CHECK(main.credit->work() == Budget::Work::scene_publication);
        CHECK(budget.snapshot().scene_bytes_in_flight == 8);
        // A failed compile retires its local CPU credit, not its pending age.
    }
    CHECK(budget.snapshot().scene_publications_in_flight == 0);
    CHECK(owner.pending());CHECK(owner.lastAdmittedFrame() == 0);
    const auto after_main = budget.snapshot();
    CHECK_FALSE(owner.tryAcquire(budget, 8)); // ordinary/hero probe, same outer frame
    CHECK(budget.snapshot().admitted == after_main.admitted);
    CHECK(budget.snapshot().deferred == after_main.deferred);
    CHECK(budget.snapshot().scene_publications_this_frame == 1);

    budget.beginFrame(frame(1));owner.notePending(1); // another dirty revision
    CHECK(owner.pendingSince() == 0);
    {
        auto retry = owner.tryAcquire(budget, 8);REQUIRE(retry);
        owner.publicationCompleted();
        CHECK_FALSE(owner.pending());
        CHECK(budget.snapshot().scene_publications_in_flight == 1);
    }
    CHECK(budget.snapshot().scene_publications_in_flight == 0);
    CHECK(owner.lastAdmittedFrame() == 1);
    CHECK(owner.lastConsideredFrame() == 1);
    // Caller warm lookup does not enqueue or request admission at all.
    for (Budget::Frame id = 2; id <= 4; ++id)
    {
        budget.beginFrame(frame(id));
        if (owner.pending()) FAIL("Completed warm owner must not request compilation");
        CHECK(budget.snapshot().scene_publications_this_frame == 0);
        CHECK(budget.snapshot().admitted == after_main.admitted + 1);
    }
    owner.notePending(4);
    CHECK(owner.pendingSince() == 4);
    { auto changed = owner.tryAcquire(budget, 8);REQUIRE(changed);owner.publicationCompleted(); }
    // Even successful publication followed by another same-frame change is
    // not a second compilation opportunity for the other view.
    owner.notePending(4);
    CHECK_FALSE(owner.tryAcquire(budget, 8));
    CHECK(budget.snapshot().scene_publications_this_frame == 1);
}

TEST_CASE("Failed cohort publication requeues behind older unserved owners with stable ties",
          "[native-frame-budget][cohort-compilation]")
{
    auto limits = smallScene();limits.scene_publications_per_frame = 1;
    Budget budget(limits);
    std::array<ALNativeCohortCompilationAdmission, 3> owners;
    const std::array<std::uint64_t, 3> identities{30, 10, 20};
    for (auto& owner : owners) owner.notePending(1);
    const std::array<std::size_t, 6> expected{1, 2, 0, 1, 2, 0};
    for (std::size_t iteration = 0; iteration < expected.size(); ++iteration)
    {
        budget.beginFrame(frame(10 + iteration));
        std::array<std::size_t, 3> order{0, 1, 2};
        std::sort(order.begin(), order.end(), [&](auto a, auto b)
        { return owners[a].priority(identities[a]) < owners[b].priority(identities[b]); });
        CHECK(order.front() == expected[iteration]);
        unsigned admitted = 0;
        for (const auto index : order)
        {
            const auto old_service = owners[index].lastAdmittedFrame();
            auto decision = owners[index].tryAcquire(budget, 8);
            if (decision)
            {
                ++admitted;CHECK(index == expected[iteration]);
                CHECK(owners[index].lastAdmittedFrame() == 10 + iteration);
                // Deliberately fail every publication. Never clear pending.
            }
            else CHECK(owners[index].lastAdmittedFrame() == old_service);
        }
        CHECK(admitted == 1);
        CHECK(budget.snapshot().scene_publications_this_frame == 1);
        CHECK(budget.snapshot().scene_publications_in_flight == 0);
        for (const auto& owner : owners) CHECK(owner.pendingSince() == 1);
    }
}

TEST_CASE("Aged cohort owners use the existing pressure progress lane without starvation by failed service",
          "[native-frame-budget][cohort-compilation]")
{
    Budget budget(smallScene());
    std::array<ALNativeCohortCompilationAdmission, 2> owners;
    owners[0].notePending(1);owners[1].notePending(2);
    for (Budget::Frame id = 3; id <= 5; ++id)
    {
        auto input = frame(id);input.required_main_cpu_ns = 45'000'000;
        budget.beginFrame(input);
        std::array<std::size_t, 2> order{0, 1};
        std::sort(order.begin(), order.end(), [&](auto a, auto b)
        { return owners[a].priority(a) < owners[b].priority(b); });
        unsigned admitted = 0;
        for (const auto index : order)
        {
            auto decision = owners[index].tryAcquire(budget, 8);
            if (!decision) continue;
            ++admitted;CHECK(decision.reason == Budget::Reason::progress);
            CHECK(index == (id == 4 ? 0 : 1));
        }
        CHECK(admitted == (id == 3 ? 0 : 1));
    }
    CHECK(owners[0].pendingSince() == 1);CHECK(owners[1].pendingSince() == 2);
    CHECK(owners[0].lastAdmittedFrame() == 4);CHECK(owners[1].lastAdmittedFrame() == 5);
}

TEST_CASE("Hard cohort denial leaves service priority intact and cannot retry in a later view",
          "[native-frame-budget][cohort-compilation]")
{
    Budget budget(smallScene());budget.beginFrame(frame(5));
    ALNativeCohortCompilationAdmission large, other;
    large.notePending(1);other.notePending(2);
    auto rejected = large.tryAcquire(budget, 33);
    CHECK_FALSE(rejected);CHECK(rejected.reason == Budget::Reason::in_flight);
    CHECK_FALSE(large.lastAdmittedFrame());
    CHECK(large.priority(4).unserved_since == 1);
    CHECK(budget.snapshot().scene_publications_this_frame == 0);
    { auto unaffected = other.tryAcquire(budget, 8);REQUIRE(unaffected); }
    CHECK_FALSE(large.tryAcquire(budget, 8));
    CHECK_FALSE(large.lastAdmittedFrame());
    large.notePending(5);CHECK(large.pendingSince() == 1);
    budget.beginFrame(frame(6));
    {
        auto sole_large = large.tryAcquire(budget, 24);REQUIRE(sole_large);
        CHECK(sole_large.reason == Budget::Reason::progress);
        CHECK(budget.snapshot().scene_bytes_in_flight == 24);
    }
    CHECK(large.pendingSince() == 1);CHECK(large.lastAdmittedFrame() == 6);
    CHECK(budget.snapshot().scene_bytes_in_flight == 0);
    budget.beginDrain();budget.beginFrame(frame(7));
    CHECK(large.tryAcquire(budget, 8).reason == Budget::Reason::draining);
    CHECK(large.lastAdmittedFrame() == 6);CHECK(large.pendingSince() == 1);
}

TEST_CASE("Saturated cohort work is rejected before admission and aggregate byte overflow stays bounded",
          "[native-frame-budget][cohort-compilation]")
{
    auto limits = smallScene();
    limits.scene_bytes_per_frame = limits.scene_bytes_in_flight = Budget::unknown_bytes;
    Budget budget(limits);budget.beginFrame(frame(7));
    ALNativeCohortCompilationAdmission overflow, remainder;
    overflow.notePending(1);
    CHECK_FALSE(overflow.tryAcquire(budget, Budget::unknown_bytes));
    CHECK_FALSE(overflow.lastAdmittedFrame());CHECK(overflow.pendingSince() == 1);
    CHECK(budget.snapshot().admitted == 0);CHECK(budget.snapshot().scene_bytes_in_flight == 0);
    CHECK_FALSE(overflow.tryAcquire(budget, 1));
    budget.beginFrame(frame(8));
    {
        auto maximum = overflow.tryAcquire(budget, Budget::unknown_bytes - 1);REQUIRE(maximum);
        CHECK(budget.snapshot().scene_bytes_in_flight == Budget::unknown_bytes - 1);
        CHECK(remainder.tryAcquire(budget, 2).reason == Budget::Reason::in_flight);
        CHECK_FALSE(remainder.lastAdmittedFrame());
    }
    CHECK(budget.snapshot().scene_bytes_in_flight == 0);
    CHECK(budget.snapshot().scene_bytes_this_frame == Budget::unknown_bytes - 1);
    budget.beginFrame(frame(9));
    { auto recovered = remainder.tryAcquire(budget, 2);REQUIRE(recovered); }
    CHECK(remainder.pendingSince() == 8);CHECK(remainder.lastAdmittedFrame() == 9);
}

TEST_CASE("Busy CPU compilation cannot starve later native page and command publication",
          "[native-frame-budget][cohort-compilation][scene-publication][PPD-214]")
{
    for(unsigned count:{1u,2u,65u})for(bool pressure:{false,true})for(bool dirty_again:{false,true})
    {
        CAPTURE(count,pressure,dirty_again);auto limits=smallScene();Budget budget(limits);
        std::vector<ALNativeCohortCompilationAdmission> cpu(count);
        for(auto& owner:cpu)owner.notePending(0);
        bool pages=false,commands=false;Budget::Frame page_frame=0,command_frame=0;
        std::optional<Budget::Frame> command_pending;
        Budget::Lease page_completion,command_completion;
        unsigned cpu_services=0;
        for(Budget::Frame id=1;id<=16;++id)
        {
            auto input=frame(id);
            if(pressure)input.os_available_bytes=0;else input.required_main_cpu_ns=45'000'000;
            budget.beginFrame(input);
            std::vector<unsigned> order(count);for(unsigned i=0;i<count;++i)order[i]=i;
            std::sort(order.begin(),order.end(),[&](unsigned a,unsigned b){return cpu[a].priority(a)<cpu[b].priority(b);});
            for(unsigned i:order)
            {
                auto compilation=cpu[i].tryAcquire(budget,8);
                if(!compilation)continue;
                ++cpu_services;CHECK(compilation.reason==Budget::Reason::progress);
                // Both permanent failed compiles and newly dirty successful
                // owners must share service with the later renderer phase.
                if(dirty_again){cpu[i].publicationCompleted();cpu[i].notePending(id);}
            }
            // This is the actual native callback's default category and age
            // contract: a warm page needs no ticket; its later command bank
            // keeps the first denied frame until successful admission.
            if(!pages)
            {
                auto publication=budget.tryAcquire(Budget::Work::scene_publication,8,0);
                if(publication){pages=true;page_frame=id;page_completion=publication.credit;command_pending=id;}
            }
            if(pages&&!commands)
            {
                auto publication=budget.tryAcquire(Budget::Work::scene_publication,8,*command_pending);
                if(publication){commands=true;command_frame=id;command_completion=publication.credit;command_pending.reset();}
            }
            if(commands){page_completion.reset();command_completion.reset();}
            const auto state=budget.snapshot();CHECK(state.scene_publications_this_frame<=1);
            CHECK(state.scene_publications_in_flight<=2);CHECK(state.scene_bytes_in_flight<=32);
            CHECK(state.uploads_this_frame==0);CHECK(state.optional_views_this_frame==0);
        }
        REQUIRE(pages);REQUIRE(commands);CHECK(page_frame<=limits.maximum_deferral_frames+1);
        CHECK(command_frame<=page_frame+limits.maximum_deferral_frames+1);CHECK(cpu_services>0);
        CHECK(budget.snapshot().scene_publications_in_flight==0);CHECK(budget.snapshot().scene_bytes_in_flight==0);
    }
}

TEST_CASE("Equal-age phase service cannot be reset by arbitrarily many new CPU owners",
          "[native-frame-budget][cohort-compilation][scene-publication][PPD-214]")
{
    Budget budget(smallScene());std::array<ALNativeCohortCompilationAdmission,64> cpu;
    for(auto& owner:cpu)owner.notePending(0);
    unsigned cpu_services=0,native_services=0;
    for(Budget::Frame id=10;id<42;++id)
    {
        auto input=frame(id);input.required_main_cpu_ns=45'000'000;budget.beginFrame(input);
        unsigned served=0;
        for(auto& owner:cpu)if(auto lease=owner.tryAcquire(budget,8)){++cpu_services;++served;}
        ALNativeCohortCompilationAdmission newcomer;newcomer.notePending(0);
        CHECK_FALSE(newcomer.tryAcquire(budget,8)); // No per-owner reset of phase history.
        if(auto lease=budget.tryAcquire(Budget::Work::scene_publication,8,0)){++native_services;++served;}
        CHECK(served==1);CHECK(budget.snapshot().scene_publications_in_flight==0);
        CHECK(budget.snapshot().scene_publications_this_frame==1);
    }
    CHECK(cpu_services==16);CHECK(native_services==16);CHECK(budget.snapshot().retired==32);
}

TEST_CASE("Older native command requests survive younger pages in the same late phase",
          "[native-frame-budget][cohort-compilation][scene-publication][PPD-214]")
{
    Budget budget(smallScene());ALNativeCohortCompilationAdmission cpu;cpu.notePending(0);
    const std::array<Budget::Frame,3> pending{2,1,0};
    std::array<bool,3> complete{};std::vector<unsigned> native_order;
    for(Budget::Frame id=10;id<18;++id)
    {
        auto input=frame(id);input.required_main_cpu_ns=45'000'000;budget.beginFrame(input);
        {auto failed_compilation=cpu.tryAcquire(budget,8);}
        for(unsigned context=0;context<complete.size();++context)
        {
            if(complete[context])continue;
            auto publication=budget.tryAcquire(Budget::Work::scene_publication,8,pending[context]);
            if(publication){complete[context]=true;native_order.push_back(context);}
        }
        CHECK(budget.snapshot().scene_publications_this_frame<=1);
        CHECK(budget.snapshot().scene_publications_in_flight==0);
    }
    CHECK((native_order==std::vector<unsigned>{2,1,0}));
}

TEST_CASE("Vanished publication phases and skipped frames cannot reserve progress forever",
          "[native-frame-budget][cohort-compilation][scene-publication][PPD-214]")
{
    for(bool skip_frames:{false,true})
    {
        Budget budget(smallScene());ALNativeCohortCompilationAdmission cpu;cpu.notePending(0);
        auto input=frame(10);input.required_main_cpu_ns=45'000'000;budget.beginFrame(input);
        {auto first=cpu.tryAcquire(budget,8);REQUIRE(first);}
        CHECK_FALSE(budget.tryAcquire(Budget::Work::scene_publication,8,0));
        input.frame=skip_frames?100:11;budget.beginFrame(input);
        if(skip_frames){auto recovered=cpu.tryAcquire(budget,8);REQUIRE(recovered);}
        else
        {
            CHECK_FALSE(cpu.tryAcquire(budget,8)); // One recent late-phase opportunity.
            budget.beginFrame(input);auto stale=input;stale.frame=10;budget.beginFrame(stale);
            CHECK(budget.snapshot().scene_publications_this_frame==0);
            // No metadata callback renews the reservation in frame11.
            input.frame=12;budget.beginFrame(input);auto recovered=cpu.tryAcquire(budget,8);REQUIRE(recovered);
        }
    }
    // Conversely, a single remaining default metadata caller retains its
    // established one-aged-item-per-pressure-frame behavior.
    Budget metadata(smallScene());
    for(Budget::Frame id=10;id<16;++id)
    {auto input=frame(id);input.os_available_bytes=0;metadata.beginFrame(input);
     auto only=metadata.tryAcquire(Budget::Work::scene_publication,8,0);REQUIRE(only);}
    Budget same_phase(smallScene());ALNativeCohortCompilationAdmission earlier;earlier.notePending(0);
    auto input=frame(10);input.required_main_cpu_ns=45'000'000;same_phase.beginFrame(input);
    {auto first=earlier.tryAcquire(same_phase,8);REQUIRE(first);}
    CHECK_FALSE(same_phase.tryAcquire(Budget::Work::scene_publication,8,0));
    input.frame=11;same_phase.beginFrame(input);
    CHECK_FALSE(same_phase.tryAcquire(Budget::Work::scene_publication,8,2)); // The older context has disappeared.
    input.frame=12;same_phase.beginFrame(input);
    {auto next=same_phase.tryAcquire(Budget::Work::scene_publication,8,2);REQUIRE(next);}
}

TEST_CASE("Publication hints recheck active byte capacity and never waive idle limits or draining",
          "[native-frame-budget][cohort-compilation][scene-publication][PPD-214]")
{
    Budget budget(smallScene());ALNativeCohortCompilationAdmission cpu;cpu.notePending(0);
    auto input=frame(10);input.required_main_cpu_ns=45'000'000;budget.beginFrame(input);
    {auto compilation=cpu.tryAcquire(budget,8);REQUIRE(compilation);}
    CHECK_FALSE(budget.tryAcquire(Budget::Work::scene_publication,24,0)); // Legal sole oversized hint.
    budget.recordRequiredMainWork(0); // Actual main work can clear the old busy estimate before probes.
    auto held=budget.tryAcquire(Budget::Work::scene_publication,8,10);REQUIRE(held);
    input.frame=11;budget.beginFrame(input);
    {auto fits=cpu.tryAcquire(budget,8);REQUIRE(fits);} // 24 cannot run alone while held is active.
    CHECK_FALSE(budget.tryAcquire(Budget::Work::scene_publication,24,0));
    held.credit.reset();input.frame=12;budget.beginFrame(input);
    {auto first=cpu.tryAcquire(budget,8);REQUIRE(first);}
    CHECK_FALSE(budget.tryAcquire(Budget::Work::scene_publication,24,0));
    input.frame=13;budget.beginFrame(input);CHECK_FALSE(cpu.tryAcquire(budget,8));
    {auto sole=budget.tryAcquire(Budget::Work::scene_publication,24,0);REQUIRE(sole);CHECK(sole.reason==Budget::Reason::progress);}
    CHECK(budget.snapshot().scene_bytes_in_flight==0);

    Budget idle(smallScene());ALNativeCohortCompilationAdmission idle_cpu;idle_cpu.notePending(0);
    idle.beginFrame(frame(1));auto c=idle_cpu.tryAcquire(idle,8);REQUIRE(c);
    auto n=idle.tryAcquire(Budget::Work::scene_publication,8,0);REQUIRE(n);
    CHECK_FALSE(idle.tryAcquire(Budget::Work::scene_publication,1,0));
    CHECK(idle.snapshot().scene_publications_this_frame==2);CHECK(idle.snapshot().scene_bytes_this_frame==16);
    c.credit.reset();n.credit.reset();CHECK(idle.snapshot().scene_publications_in_flight==0);
    idle.beginDrain();idle.beginFrame(frame(2));
    CHECK(idle_cpu.tryAcquire(idle,8).reason==Budget::Reason::draining);
    CHECK(idle.tryAcquire(Budget::Work::scene_publication,8,0).reason==Budget::Reason::draining);

    Budget invalid(smallScene());ALNativeCohortCompilationAdmission valid_cpu;valid_cpu.notePending(0);
    input.frame=20;invalid.beginFrame(input);{auto first=valid_cpu.tryAcquire(invalid,8);REQUIRE(first);}
    CHECK_FALSE(invalid.tryAcquire(Budget::Work::scene_publication,Budget::unknown_bytes,0));
    CHECK_FALSE(invalid.tryAcquire(Budget::Work::scene_publication,33,0));
    input.frame=21;invalid.beginFrame(input);{auto unaffected=valid_cpu.tryAcquire(invalid,8);REQUIRE(unaffected);}
}

TEST_CASE("Native maintenance has independent bounded frame and completion debt",
          "[native-frame-budget][native-maintenance][PPD-277]")
{
    auto limits=small();limits.maintenance_per_frame=2;limits.maintenance_in_flight=2;
    limits.maintenance_bytes_per_frame=8;limits.maintenance_bytes_in_flight=12;
    Budget budget(limits); // Startup is bounded too, without changing legacy uploads.
    auto first=budget.tryAcquire(Budget::Work::native_maintenance,4);REQUIRE(first);
    auto second=budget.tryAcquire(Budget::Work::native_maintenance,4);REQUIRE(second);
    CHECK_FALSE(budget.tryAcquire(Budget::Work::native_maintenance,1));
    auto state=budget.snapshot();CHECK(state.maintenance_in_flight==2);CHECK(state.maintenance_bytes_in_flight==8);
    CHECK(state.uploads_in_flight==0);CHECK(state.scene_publications_in_flight==0);CHECK(state.optional_views_in_flight==0);
    budget.beginFrame(frame(1));CHECK(budget.snapshot().maintenance_this_frame==0);
    CHECK_FALSE(budget.tryAcquire(Budget::Work::native_maintenance,4)); // Live count remains occupied.
    first.credit.reset();auto third=budget.tryAcquire(Budget::Work::native_maintenance,8);REQUIRE(third);
    CHECK(budget.snapshot().maintenance_bytes_in_flight==12);
    second.credit.reset();third.credit.reset();CHECK(budget.snapshot().maintenance_in_flight==0);
    CHECK_FALSE(budget.tryAcquire(Budget::Work::native_maintenance,1)); //8 frame bytes already spent.
    budget.beginFrame(frame(1));budget.beginFrame(frame(0));CHECK_FALSE(budget.tryAcquire(Budget::Work::native_maintenance,1));
    budget.beginFrame(frame(2));auto next=budget.tryAcquire(Budget::Work::native_maintenance,4);REQUIRE(next);
    CHECK(budget.snapshot().maintenance_this_frame==1);CHECK(budget.snapshot().maintenance_bytes_this_frame==4);
}

TEST_CASE("Native maintenance progresses immediately under pressure without borrowing upload credit",
          "[native-frame-budget][native-maintenance][PPD-277]")
{
    Budget budget(small());
    for(unsigned at=1;at<=5;++at)
    {
        auto input=frame(at);input.required_main_cpu_ns=input.frame_interval_ns;input.os_available_bytes=0;
        budget.beginFrame(input);REQUIRE(budget.snapshot().main_busy);REQUIRE(budget.snapshot().memory_pressure);
        auto reduction=budget.tryAcquire(Budget::Work::native_maintenance,4);REQUIRE(reduction);CHECK(reduction.reason==Budget::Reason::progress);
        auto upload=budget.tryAcquire(Budget::Work::upload,4);REQUIRE(upload);CHECK(upload.reason==Budget::Reason::progress);
        CHECK_FALSE(budget.tryAcquire(Budget::Work::native_maintenance,1));
        CHECK(budget.snapshot().maintenance_this_frame==1);CHECK(budget.snapshot().uploads_this_frame==1);
        CHECK(budget.snapshot().scene_publications_this_frame==0);
    }
    CHECK(budget.snapshot().maintenance_in_flight==0);CHECK(budget.snapshot().uploads_in_flight==0);
    auto input=frame(6);input.os_available_bytes=0;budget.beginFrame(input);
    auto a=budget.tryAcquire(Budget::Work::native_maintenance,4);REQUIRE(a);
    input.frame=7;budget.beginFrame(input);auto b=budget.tryAcquire(Budget::Work::native_maintenance,4);REQUIRE(b);
    input.frame=8;budget.beginFrame(input);CHECK_FALSE(budget.tryAcquire(Budget::Work::native_maintenance,4));
    a.credit.reset();CHECK(budget.tryAcquire(Budget::Work::native_maintenance,4)); // Actual retirement restores capacity.
}

TEST_CASE("Unsorted failed CPU publications cannot monopolize busy progress ahead of an older waiter",
          "[native-frame-budget][cohort-compilation][PPD-290]")
{
    for(bool pressure:{false,true})
    {
        CAPTURE(pressure);auto limits=smallScene();limits.maximum_deferral_frames=2;
        Budget budget(limits);ALNativeCohortCompilationAdmission first,later;
        first.notePending(0);later.notePending(1);
        unsigned failed_services=0,later_services=0;
        std::optional<Budget::Frame> later_completed;
        for(Budget::Frame id=2;id<=12;++id)
        {
            auto input=frame(id);if(pressure)input.os_available_bytes=0;else input.required_main_cpu_ns=45'000'000;
            budget.beginFrame(input);
            // The animated source factory follows actual draw order. Do not
            // sort these callers: the earlier one deliberately fails forever.
            {
                auto credit=first.tryAcquire(budget,8);
                if(credit){++failed_services;CHECK(credit.reason==Budget::Reason::progress);}
            }
            if(!later_completed)
            {
                auto credit=later.tryAcquire(budget,8);
                if(credit)
                {++later_services;later_completed=id;later.publicationCompleted();}
            }
            const auto used=budget.snapshot();
            CHECK(used.scene_publications_this_frame<=1);
            CHECK(used.scene_publications_in_flight==0);CHECK(used.scene_bytes_in_flight==0);
            CHECK(used.uploads_this_frame==0);CHECK(used.optional_views_this_frame==0);
            CHECK(first.pendingSince()==0);
            // Same outer frame/probe cannot refill the progress slot, even
            // after failed or successful local-credit retirement.
            budget.beginFrame(input);CHECK_FALSE(first.tryAcquire(budget,8));
            CHECK(budget.snapshot().scene_publications_this_frame==used.scene_publications_this_frame);
            CHECK(budget.snapshot().admitted==used.admitted);
        }
        REQUIRE(later_completed);CHECK(*later_completed<=2+limits.maximum_deferral_frames+1);
        CHECK(later_services==1);CHECK(failed_services>=2);CHECK_FALSE(later.pending());
    }
}

TEST_CASE("Recent publication service orders aged work without restarting its deferral wait",
          "[native-frame-budget][cohort-compilation][PPD-290]")
{
    for(bool pressure:{false,true})
    {
        CAPTURE(pressure);Budget budget(smallScene());ALNativeCohortCompilationAdmission owner;
        owner.notePending(0);
        // No other eligible phase or owner waits. A failed publication keeps
        // its genuine dirty age and can make one bounded attempt each frame.
        for(Budget::Frame id=10;id<=12;++id)
        {
            auto input=frame(id);if(pressure)input.os_available_bytes=0;else input.required_main_cpu_ns=45'000'000;
            budget.beginFrame(input);
            {auto attempt=owner.tryAcquire(budget,8);REQUIRE(attempt);CHECK(attempt.reason==Budget::Reason::progress);}
            CHECK(owner.pendingSince()==0);CHECK(owner.lastAdmittedFrame()==id);
            CHECK(budget.snapshot().scene_publications_this_frame==1);
            CHECK(budget.snapshot().scene_publications_in_flight==0);
            CHECK_FALSE(owner.tryAcquire(budget,8));
        }

        Budget split(smallScene());auto input=frame(20);
        if(pressure)input.os_available_bytes=0;else input.required_main_cpu_ns=45'000'000;
        split.beginFrame(input);
        // An old ordering rank cannot age fresh work. Conversely, a recent
        // rank cannot make genuinely old work young (the failed66 repair).
        CHECK_FALSE(split.tryAcquire(Budget::Work::scene_publication,8,20,
            Budget::ScenePublicationKind::cohort_compilation,0));
        {auto aged=split.tryAcquire(Budget::Work::scene_publication,8,0,
            Budget::ScenePublicationKind::cohort_compilation,20);REQUIRE(aged);}
        CHECK(split.snapshot().scene_publications_this_frame==1);
        CHECK(split.snapshot().scene_bytes_this_frame==8);
        CHECK(split.snapshot().scene_publications_in_flight==0);
        CHECK(split.snapshot().scene_bytes_in_flight==0);
    }
}

TEST_CASE("Oversize maintenance is exclusive and checked debt retires without a frame tick",
          "[native-frame-budget][native-maintenance][PPD-277]")
{
    auto limits=small();limits.maintenance_bytes_per_frame=8;limits.maintenance_bytes_in_flight=16;
    Budget budget(limits);budget.beginFrame(frame(1));
    CHECK_FALSE(budget.tryAcquire(Budget::Work::native_maintenance,Budget::unknown_bytes));
    auto large=budget.tryAcquire(Budget::Work::native_maintenance,64);REQUIRE(large);CHECK(large.reason==Budget::Reason::progress);
    CHECK(budget.snapshot().maintenance_bytes_in_flight==64);CHECK_FALSE(budget.tryAcquire(Budget::Work::native_maintenance,1));
    budget.beginFrame(frame(2));CHECK_FALSE(budget.tryAcquire(Budget::Work::native_maintenance,1));
    large.credit.reset();CHECK(budget.snapshot().maintenance_bytes_in_flight==0);
    auto maximum=budget.tryAcquire(Budget::Work::native_maintenance,Budget::unknown_bytes-1);REQUIRE(maximum);
    CHECK_FALSE(budget.tryAcquire(Budget::Work::native_maintenance,2));maximum.credit.reset();
    budget.beginFrame(frame(3));CHECK(budget.tryAcquire(Budget::Work::native_maintenance,4));
    Budget::Lease detached;
    {Budget owner;detached=owner.tryAcquire(Budget::Work::native_maintenance,4).credit;REQUIRE(detached);owner.beginDrain();}
    detached.reset(); // The policy owner need not outlive actual native work.
    auto active=budget.tryAcquire(Budget::Work::native_maintenance,4);REQUIRE(active);budget.beginDrain();
    CHECK_FALSE(budget.tryAcquire(Budget::Work::native_maintenance,1));active.credit.reset();
    CHECK(budget.snapshot().maintenance_in_flight==0);CHECK(budget.snapshot().maintenance_bytes_in_flight==0);
}

TEST_CASE("Interpolation grants one bounded generation for the current real frame even at 25 FPS",
          "[native-frame-budget][frame-interpolation]")
{
    constexpr auto MiB = std::uint64_t{1024} * 1024;
    const Budget::Limits defaults;
    CHECK(defaults.frame_interpolations_per_frame == 1);
    CHECK(defaults.frame_interpolations_in_flight == 2);
    CHECK(defaults.frame_interpolation_bytes_per_frame == 128 * MiB);
    CHECK(defaults.frame_interpolation_bytes_in_flight == 256 * MiB);
    for (bool gpu_wait : {false, true})
    {
        CAPTURE(gpu_wait);
        Budget budget;
        auto unplanned = budget.tryAcquire(Budget::Work::frame_interpolation, 16, 10);
        CHECK_FALSE(unplanned); CHECK(unplanned.reason == Budget::Reason::invalid_budget);
        auto input = frame(10);
        input.frame_interval_ns = 40'000'000;
        input.required_main_cpu_ns = gpu_wait ? 5'000'000 : 38'000'000;
        budget.beginFrame(input);
        if (gpu_wait) REQUIRE(budget.recordRequiredMainGpuWait(10, 34'000'000, 1'000'000));
        REQUIRE(budget.snapshot().main_busy);
        REQUIRE_FALSE(budget.snapshot().memory_pressure);
        for (auto bytes : {std::uint64_t{0}, Budget::unknown_bytes, 128 * MiB + 1})
        {
            auto invalid = budget.tryAcquire(Budget::Work::frame_interpolation, bytes, 10);
            CHECK_FALSE(invalid); CHECK(invalid.reason == Budget::Reason::frame_work);
        }
        auto admitted = budget.tryAcquire(Budget::Work::frame_interpolation, 128 * MiB, 10);
        REQUIRE(admitted); CHECK(admitted.reason == Budget::Reason::admitted);
        CHECK(admitted.credit->work() == Budget::Work::frame_interpolation);
        CHECK(admitted.credit->logicalBytes() == 128 * MiB);
        CHECK(budget.snapshot().frame_interpolations_admitted == 1);
        CHECK(budget.snapshot().frame_interpolation_bytes_this_frame == 128 * MiB);
        CHECK(budget.snapshot().progress_admissions == 0);
        admitted.credit.reset();
        CHECK(budget.snapshot().frame_interpolations_retired == 1);
        CHECK(budget.snapshot().frame_interpolations_in_flight == 0);
        // Completion and duplicate/stale frame starts cannot mint another
        // generated image for the real frame already published.
        budget.beginFrame(input); budget.beginFrame(frame(9));
        auto duplicate = budget.tryAcquire(Budget::Work::frame_interpolation, 1, 10);
        CHECK_FALSE(duplicate); CHECK(duplicate.reason == Budget::Reason::frame_work);
        CHECK(budget.snapshot().frame_interpolations_this_frame == 1);
        CHECK(budget.snapshot().uploads_this_frame == 0);
        CHECK(budget.snapshot().optional_views_this_frame == 0);
    }
}

TEST_CASE("Interpolation retains exact byte debt through the last completion owner",
          "[native-frame-budget][frame-interpolation]")
{
    Budget::Limits limits;
    limits.frame_interpolation_bytes_per_frame = 16;
    limits.frame_interpolation_bytes_in_flight = 24;
    Budget budget(limits); budget.beginFrame(frame(10));
    for (auto source : {Budget::Frame{9}, Budget::Frame{11}})
    {
        auto wrong_source = budget.tryAcquire(Budget::Work::frame_interpolation, 16, source);
        CHECK_FALSE(wrong_source); CHECK(wrong_source.reason == Budget::Reason::frame_work);
    }
    auto first = budget.tryAcquire(Budget::Work::frame_interpolation, 16, 10); REQUIRE(first);
    auto completion = first.credit; first.credit.reset();
    CHECK(budget.snapshot().frame_interpolation_bytes_in_flight == 16);
    CHECK(budget.snapshot().frame_interpolations_retired == 0);
    budget.beginFrame(frame(11));
    CHECK_FALSE(budget.tryAcquire(Budget::Work::frame_interpolation, 1, 10));
    auto too_many_bytes = budget.tryAcquire(Budget::Work::frame_interpolation, 9, 11);
    CHECK_FALSE(too_many_bytes); CHECK(too_many_bytes.reason == Budget::Reason::in_flight);
    auto second = budget.tryAcquire(Budget::Work::frame_interpolation, 8, 11); REQUIRE(second);
    CHECK(budget.snapshot().frame_interpolation_bytes_in_flight == 24);
    CHECK(budget.snapshot().frame_interpolations_in_flight == 2);
    budget.beginFrame(frame(12));
    auto too_many_frames = budget.tryAcquire(Budget::Work::frame_interpolation, 1, 12);
    CHECK_FALSE(too_many_frames); CHECK(too_many_frames.reason == Budget::Reason::in_flight);
    CHECK(budget.snapshot().frame_interpolations_this_frame == 0);
    // The last real callback may release on another thread, without a tick.
    std::thread retire([owner = std::move(completion)]() mutable { owner.reset(); });
    retire.join();
    CHECK(budget.snapshot().frame_interpolations_retired == 1);
    CHECK(budget.snapshot().frame_interpolation_bytes_in_flight == 8);
    auto replacement = budget.tryAcquire(Budget::Work::frame_interpolation, 16, 12); REQUIRE(replacement);
    second.credit.reset(); replacement.credit.reset();
    const auto retired = budget.snapshot();
    CHECK(retired.frame_interpolations_admitted == 3);
    CHECK(retired.frame_interpolations_retired == 3);
    CHECK(retired.frame_interpolations_in_flight == 0);
    CHECK(retired.frame_interpolation_bytes_in_flight == 0);
    CHECK(retired.admitted == 3); CHECK(retired.retired == 3);
    CHECK(retired.progress_admissions == 0);
    CHECK_FALSE(budget.tryAcquire(Budget::Work::frame_interpolation, 1, 12));
}

TEST_CASE("Interpolation rejects invalid limits and unmeasured plans without granting progress",
          "[native-frame-budget][frame-interpolation]")
{
    std::vector<Budget::Limits> invalid_limits;
    const auto add = [&](auto edit)
    {
        Budget::Limits limits; edit(limits); invalid_limits.push_back(limits);
    };
    add([](auto& limits) { limits.frame_interpolations_per_frame = 0; });
    add([](auto& limits) { limits.frame_interpolations_per_frame = 2; });
    add([](auto& limits) { limits.frame_interpolations_in_flight = 0; });
    add([](auto& limits) { limits.frame_interpolations_in_flight = 3; });
    add([](auto& limits) { limits.frame_interpolation_bytes_per_frame = 0; });
    add([](auto& limits) { ++limits.frame_interpolation_bytes_per_frame; });
    add([](auto& limits) { limits.frame_interpolation_bytes_in_flight = 0; });
    add([](auto& limits) { ++limits.frame_interpolation_bytes_in_flight; });
    // Bad signed-to-unsigned configuration must not become an enormous cap.
    add([](auto& limits) { limits.frame_interpolations_per_frame = static_cast<unsigned>(-1); });
    add([](auto& limits) { limits.frame_interpolations_in_flight = static_cast<unsigned>(-1); });
    add([](auto& limits) { limits.frame_interpolation_bytes_per_frame = static_cast<std::uint64_t>(-1); });
    add([](auto& limits) { limits.frame_interpolation_bytes_in_flight = static_cast<std::uint64_t>(-1); });
    for (const auto& limits : invalid_limits)
    {
        CAPTURE(limits.frame_interpolations_per_frame, limits.frame_interpolations_in_flight,
                limits.frame_interpolation_bytes_per_frame, limits.frame_interpolation_bytes_in_flight);
        Budget budget(limits); budget.beginFrame(frame(10));
        REQUIRE_FALSE(budget.snapshot().frame_interpolation_budget_valid);
        auto invalid = budget.tryAcquire(Budget::Work::frame_interpolation, 1, 10);
        CHECK_FALSE(invalid); CHECK(invalid.reason == Budget::Reason::invalid_budget);
        CHECK(budget.snapshot().frame_interpolations_deferred == 1);
        CHECK(budget.snapshot().frame_interpolations_admitted == 0);
        CHECK(budget.snapshot().frame_interpolations_in_flight == 0);
        CHECK(budget.snapshot().frame_interpolation_bytes_in_flight == 0);
    }
    Budget unmeasured;
    auto input = frame(10); input.frame_interval_ns = 0;
    unmeasured.beginFrame(input);
    auto invalid = unmeasured.tryAcquire(Budget::Work::frame_interpolation, 1, 10);
    CHECK_FALSE(invalid); CHECK(invalid.reason == Budget::Reason::invalid_budget);
    input.frame = 11; input.frame_interval_ns = 40'000'000;
    unmeasured.beginFrame(input);
    CHECK(unmeasured.tryAcquire(Budget::Work::frame_interpolation, 1, 11));
}

TEST_CASE("Interpolation pressure and drain fail closed while existing completion leases retire",
          "[native-frame-budget][frame-interpolation]")
{
    for (unsigned pressure = 0; pressure != 3; ++pressure)
    {
        CAPTURE(pressure);
        Budget budget; budget.beginFrame(frame(10));
        auto active = budget.tryAcquire(Budget::Work::frame_interpolation, 4, 10); REQUIRE(active);
        auto input = frame(11);
        if (pressure == 0) input.native_allocated_bytes = input.native_budget_bytes = 16;
        else if (pressure == 1) input.os_available_bytes = 0;
        else input.process_headroom_bytes = 0;
        budget.beginFrame(input); REQUIRE(budget.snapshot().memory_pressure);
        auto denied = budget.tryAcquire(Budget::Work::frame_interpolation, 1, 11);
        CHECK_FALSE(denied); CHECK(denied.reason == Budget::Reason::memory_pressure);
        CHECK(budget.snapshot().frame_interpolations_in_flight == 1);
        CHECK(budget.snapshot().frame_interpolation_bytes_in_flight == 4);
        active.credit.reset();
        CHECK(budget.snapshot().frame_interpolations_retired == 1);
        CHECK_FALSE(budget.tryAcquire(Budget::Work::frame_interpolation, 1, 11));
        budget.beginFrame(frame(12));
        auto recovered = budget.tryAcquire(Budget::Work::frame_interpolation, 4, 12); REQUIRE(recovered);
        budget.beginDrain(); budget.beginFrame(frame(13));
        auto draining = budget.tryAcquire(Budget::Work::frame_interpolation, 1, 13);
        CHECK_FALSE(draining); CHECK(draining.reason == Budget::Reason::draining);
        recovered.credit.reset();
        CHECK(budget.snapshot().frame_interpolations_retired == 2);
        CHECK(budget.snapshot().frame_interpolations_in_flight == 0);
        CHECK(budget.snapshot().frame_interpolation_bytes_in_flight == 0);
        CHECK(budget.snapshot().progress_admissions == 0);
    }
    Budget::Lease detached;
    {
        Budget owner; owner.beginFrame(frame(1));
        detached = owner.tryAcquire(Budget::Work::frame_interpolation, 4, 1).credit;
        REQUIRE(detached); owner.beginDrain();
    }
    detached.reset(); // Late callback ownership can outlive the policy owner.
}

TEST_CASE("Interpolation never borrows upload probe preparation scene or maintenance quotas",
          "[native-frame-budget][frame-interpolation]")
{
    auto limits = smallScene();
    limits.uploads_per_frame = limits.uploads_in_flight = 1;
    limits.optional_views_per_frame = 1;
    limits.preparation_jobs = 1;
    limits.scene_publications_per_frame = limits.scene_publications_in_flight = 1;
    limits.maintenance_per_frame = limits.maintenance_in_flight = 1;
    Budget budget(limits); budget.beginFrame(frame(10));
    auto upload = budget.tryAcquire(Budget::Work::upload, 4, 10); REQUIRE(upload);
    auto probe = budget.tryAcquire(Budget::Work::ordinary_probe, 0, 10); REQUIRE(probe);
    auto preparation = budget.tryAcquire(Budget::Work::preparation, 4, 10); REQUIRE(preparation);
    auto scene = budget.tryAcquire(Budget::Work::scene_publication, 4, 10); REQUIRE(scene);
    auto maintenance = budget.tryAcquire(Budget::Work::native_maintenance, 4, 10); REQUIRE(maintenance);
    auto interpolation = budget.tryAcquire(Budget::Work::frame_interpolation, 8, 10); REQUIRE(interpolation);
    CHECK_FALSE(budget.tryAcquire(Budget::Work::upload, 1, 10));
    CHECK_FALSE(budget.tryAcquire(Budget::Work::hero_probe, 0, 10));
    CHECK_FALSE(budget.tryAcquire(Budget::Work::preparation, 1, 10));
    CHECK_FALSE(budget.tryAcquire(Budget::Work::scene_publication, 1, 10));
    CHECK_FALSE(budget.tryAcquire(Budget::Work::native_maintenance, 1, 10));
    interpolation.credit.reset();
    const auto separate = budget.snapshot();
    CHECK(separate.frame_interpolations_admitted == 1); CHECK(separate.frame_interpolations_retired == 1);
    CHECK(separate.frame_interpolation_bytes_in_flight == 0);
    CHECK(separate.uploads_in_flight == 1); CHECK(separate.upload_bytes_in_flight == 4);
    CHECK(separate.optional_views_in_flight == 1);
    CHECK(separate.preparation_in_flight == 1); CHECK(separate.preparation_bytes_in_flight == 4);
    CHECK(separate.scene_publications_in_flight == 1); CHECK(separate.scene_bytes_in_flight == 4);
    CHECK(separate.maintenance_in_flight == 1); CHECK(separate.maintenance_bytes_in_flight == 4);
    CHECK(separate.admitted == 6); CHECK(separate.retired == 1);
    CHECK(separate.frame_interpolations_deferred == 0);
    upload.credit.reset(); probe.credit.reset(); preparation.credit.reset();
    scene.credit.reset(); maintenance.credit.reset();
    CHECK(budget.snapshot().retired == 6);
    CHECK(budget.snapshot().frame_interpolations_retired == 1);
}

TEST_CASE("Retained preparation packets share hard startup job and byte bounds",
          "[native-frame-budget][preparation-bytes]")
{
    Budget::Limits limits;
    limits.preparation_jobs = 2;
    limits.preparation_bytes_in_flight = 10;
    Budget budget(limits); // No beginFrame: startup is bounded too.
    auto first = budget.tryAcquire(Budget::Work::preparation, 6);
    REQUIRE(first);
    CHECK(first.credit->logicalBytes() == 6);
    auto too_large = budget.tryAcquire(Budget::Work::preparation, 5);
    CHECK_FALSE(too_large); CHECK(too_large.reason == Budget::Reason::in_flight);
    auto second = budget.tryAcquire(Budget::Work::preparation, 4);
    REQUIRE(second);
    CHECK(budget.snapshot().preparation_bytes_in_flight == 10);
    CHECK_FALSE(budget.tryAcquire(Budget::Work::preparation)); // Legacy zero still needs a job slot.
    first.credit.reset();
    CHECK(budget.snapshot().preparation_bytes_in_flight == 4);
    auto zero = budget.tryAcquire(Budget::Work::preparation);
    REQUIRE(zero);
    CHECK(budget.snapshot().preparation_in_flight == 2);
    CHECK(budget.snapshot().preparation_bytes_in_flight == 4);
    second.credit.reset(); zero.credit.reset();
    CHECK(budget.snapshot().preparation_bytes_in_flight == 0);
    CHECK(budget.snapshot().preparation_in_flight == 0);
}

TEST_CASE("Preparation byte debt retires once on the actual last CPU owner across threads and frames",
          "[native-frame-budget][preparation-bytes]")
{
    Budget::Limits limits;
    limits.preparation_jobs = 3; limits.preparation_bytes_in_flight = 16;
    Budget budget(limits); budget.beginFrame(frame(1));
    auto first = budget.tryAcquire(Budget::Work::preparation, 10);
    auto second = budget.tryAcquire(Budget::Work::preparation, 6);
    REQUIRE(first); REQUIRE(second);
    auto retained = first.credit;
    std::thread worker([lease = std::move(first.credit)]() mutable { lease.reset(); });
    std::thread other([lease = retained]() mutable { lease.reset(); });
    worker.join(); other.join();
    CHECK(budget.snapshot().preparation_in_flight == 2);
    CHECK(budget.snapshot().preparation_bytes_in_flight == 16);
    budget.beginFrame(frame(2));
    CHECK_FALSE(budget.tryAcquire(Budget::Work::preparation, 1)); // A new frame cannot refill active capacity.
    retained.reset();
    CHECK(budget.snapshot().preparation_in_flight == 1);
    CHECK(budget.snapshot().preparation_bytes_in_flight == 6);
    auto next = budget.tryAcquire(Budget::Work::preparation, 10); REQUIRE(next);
    std::thread complete([lease = std::move(second.credit)]() mutable { lease.reset(); });
    complete.join();
    CHECK(budget.snapshot().preparation_bytes_in_flight == 10);
    budget.beginDrain();
    CHECK_FALSE(budget.tryAcquire(Budget::Work::preparation));
    next.credit.reset();
    CHECK(budget.snapshot().preparation_bytes_in_flight == 0);
    CHECK(budget.snapshot().preparation_in_flight == 0);
    Budget::Lease late;
    { Budget owner; late = owner.tryAcquire(Budget::Work::preparation, 7).credit; REQUIRE(late); }
    std::thread retire_after_owner([lease = std::move(late)]() mutable { lease.reset(); });
    retire_after_owner.join();
}

TEST_CASE("Required main GPU wait observations belong to one open current-frame owner",
          "[native-frame-budget][main-gpu-feedback]")
{
    Budget budget;
    CHECK_FALSE(budget.recordRequiredMainGpuWait(1, 10, 0));
    CHECK_FALSE(budget.closeMainObservations(1));
    budget.beginFrame(frame(1));
    REQUIRE(budget.snapshot().main_observations_open);
    REQUIRE(budget.recordRequiredMainGpuWait(1, 0, 0));
    REQUIRE(budget.recordRequiredMainGpuWait(1, 7'000'000, std::nullopt));
    auto observed = budget.snapshot();
    CHECK(observed.required_main_gpu_wait_observations == 2);
    CHECK(observed.required_main_gpu_wait_unknown_observations == 1);
    CHECK(observed.required_main_gpu_wait_wall_ns == 7'000'000);
    CHECK(observed.required_main_gpu_wait_thread_cpu_ns == 0);
    CHECK(observed.required_main_gpu_wait_non_cpu_ns == 0);
    CHECK(observed.required_main_pressure_ns == 20'000'000);
    CHECK_FALSE(observed.main_busy);

    bool worker_record = true, worker_close = true;
    std::thread other([&] {
        worker_record = budget.recordRequiredMainGpuWait(1, 50'000'000, 0);
        worker_close = budget.closeMainObservations(1);
    });
    other.join();
    CHECK_FALSE(worker_record); CHECK_FALSE(worker_close);
    CHECK_FALSE(budget.recordRequiredMainGpuWait(0, 50'000'000, 0));
    CHECK_FALSE(budget.recordRequiredMainGpuWait(2, 50'000'000, 0));
    CHECK_FALSE(budget.closeMainObservations(2));
    budget.beginFrame(frame(1)); // Duplicate start cannot refill or erase observations.
    auto unchanged = budget.snapshot();
    CHECK(unchanged.main_observations_open);
    CHECK(unchanged.required_main_gpu_wait_observations == observed.required_main_gpu_wait_observations);
    CHECK(unchanged.required_main_gpu_wait_wall_ns == observed.required_main_gpu_wait_wall_ns);
    CHECK(unchanged.required_main_pressure_ns == observed.required_main_pressure_ns);
    REQUIRE(budget.closeMainObservations(1));
    CHECK_FALSE(budget.closeMainObservations(1));
    CHECK_FALSE(budget.recordRequiredMainGpuWait(1, 50'000'000, 0));
    CHECK_FALSE(budget.snapshot().main_observations_open);
    CHECK(budget.snapshot().required_main_gpu_wait_observations == 2);
    CHECK(budget.snapshot().required_main_gpu_wait_wall_ns == 7'000'000);

    budget.beginFrame(frame(4)); // A frame gap cannot carry prior GPU pressure.
    CHECK(budget.snapshot().main_observations_open);
    CHECK(budget.snapshot().required_main_gpu_wait_observations == 0);
    CHECK(budget.snapshot().required_main_gpu_wait_unknown_observations == 0);
    CHECK(budget.snapshot().required_main_gpu_wait_wall_ns == 0);
    CHECK(budget.snapshot().required_main_gpu_wait_non_cpu_ns == 0);
    CHECK_FALSE(budget.recordRequiredMainGpuWait(1, 50'000'000, 0));
    CHECK(budget.recordRequiredMainGpuWait(4, 1, 0));
}

TEST_CASE("Current main CPU plus non-CPU wait defers fresh views without starving aged groups",
          "[native-frame-budget][main-gpu-feedback]")
{
    Budget budget(small()), cpu_only(small());
    auto input = frame(20);
    input.frame_interval_ns = 64'000'000;
    input.required_main_cpu_ns = 14'000'000;
    budget.beginFrame(input); cpu_only.beginFrame(input);
    REQUIRE(cpu_only.tryAcquire(Budget::Work::ordinary_probe, 0, 20));
    REQUIRE(budget.recordRequiredMainGpuWait(20, 39'000'000, 1'000'000));
    auto pressure = budget.snapshot();
    CHECK(pressure.required_main_cpu_ns == 14'000'000);
    CHECK(pressure.required_main_gpu_wait_wall_ns == 39'000'000);
    CHECK(pressure.required_main_gpu_wait_thread_cpu_ns == 1'000'000);
    CHECK(pressure.required_main_gpu_wait_non_cpu_ns == 38'000'000);
    CHECK(pressure.required_main_pressure_ns == 52'000'000);
    REQUIRE(pressure.main_busy);
    CHECK_FALSE(budget.tryAcquire(Budget::Work::ordinary_probe, 0, 20));
    auto ordinary = budget.tryAcquire(Budget::Work::ordinary_probe, 0, 17);
    auto hero = budget.tryAcquire(Budget::Work::hero_probe, 0, 17);
    REQUIRE(ordinary); REQUIRE(hero);
    CHECK(ordinary.reason == Budget::Reason::progress);
    CHECK(hero.reason == Budget::Reason::progress);
    CHECK_FALSE(budget.tryAcquire(Budget::Work::ordinary_probe, 0, 17));
    auto continuation_owner = ordinary.credit;
    ordinary.credit.reset();
    REQUIRE(budget.closeMainObservations(20));
    CHECK(budget.snapshot().main_busy); // Close preserves the final plan.
    budget.beginFrame(frame(21));
    CHECK(budget.snapshot().optional_views_in_flight == 2);
    REQUIRE(budget.recordRequiredMainGpuWait(21, 39'000'000, 1'000'000));
    CHECK_FALSE(budget.tryAcquire(Budget::Work::ordinary_probe, 0, 21));
    auto next_ordinary = budget.tryAcquire(Budget::Work::ordinary_probe, 0, 17);
    auto next_hero = budget.tryAcquire(Budget::Work::hero_probe, 0, 17);
    REQUIRE(next_ordinary); REQUIRE(next_hero);
    // Existing hard capacity is two frames of optional_views_per_frame:
    // two held old groups plus today's two aged groups, not two total.
    CHECK(budget.snapshot().optional_views_in_flight == 4);
    auto over_capacity = budget.tryAcquire(Budget::Work::ordinary_probe, 0, 17);
    CHECK_FALSE(over_capacity);
    CHECK(over_capacity.reason == Budget::Reason::in_flight);
    CHECK(continuation_owner->work() == Budget::Work::ordinary_probe);
    continuation_owner.reset(); hero.credit.reset();
    CHECK(budget.snapshot().optional_views_in_flight == 2);
    next_ordinary.credit.reset(); next_hero.credit.reset();
    CHECK(budget.snapshot().optional_views_in_flight == 0);
    CHECK(budget.snapshot().retired == 4);
}

TEST_CASE("Required main wait CPU is not counted twice and current CPU refresh preserves its remainder",
          "[native-frame-budget][main-gpu-feedback]")
{
    Budget budget;
    auto input = frame(1); input.frame_interval_ns = 40'000'000;
    input.required_main_cpu_ns = 24'000'000;
    budget.beginFrame(input);
    REQUIRE(budget.recordRequiredMainGpuWait(1, 20'000'000, 16'000'000));
    CHECK(budget.snapshot().required_main_gpu_wait_non_cpu_ns == 4'000'000);
    CHECK(budget.snapshot().required_main_pressure_ns == 28'000'000);
    CHECK_FALSE(budget.snapshot().main_busy); // Adding full wall would falsely produce44ms.
    budget.recordRequiredMainWork(26'000'000);
    CHECK(budget.snapshot().required_main_pressure_ns == 30'000'000);
    CHECK_FALSE(budget.snapshot().main_busy); // Exact existing3/4 threshold.
    budget.recordRequiredMainWork(26'000'001);
    CHECK(budget.snapshot().main_busy);
    budget.recordRequiredMainWork(0);
    CHECK(budget.snapshot().required_main_pressure_ns == 4'000'000);
    CHECK_FALSE(budget.snapshot().main_busy);
    // Multiple observations clamp individually. Later CPU-clock noise cannot
    // subtract the first wait's remainder or wrap unsigned arithmetic.
    REQUIRE(budget.recordRequiredMainGpuWait(1, 3'000'000, 9'000'000));
    CHECK(budget.snapshot().required_main_gpu_wait_non_cpu_ns == 4'000'000);
    CHECK(budget.snapshot().required_main_gpu_wait_thread_cpu_ns == 25'000'000);
    CHECK(budget.snapshot().required_main_gpu_wait_wall_ns == 23'000'000);
}

TEST_CASE("Unknown wait CPU clocks remain explicit and no-wait frames preserve CPU-only admission",
          "[native-frame-budget][main-gpu-feedback]")
{
    Budget budget;
    auto input = frame(1); input.required_main_cpu_ns = 10'000'000;
    budget.beginFrame(input);
    REQUIRE(budget.recordRequiredMainGpuWait(1, 90'000'000, std::nullopt));
    CHECK(budget.snapshot().required_main_gpu_wait_unknown_observations == 1);
    CHECK(budget.snapshot().required_main_gpu_wait_non_cpu_ns == 0);
    CHECK(budget.snapshot().required_main_pressure_ns == 10'000'000);
    CHECK_FALSE(budget.snapshot().main_busy);
    CHECK(budget.tryAcquire(Budget::Work::ordinary_probe, 0, 1));
    auto next = frame(2); next.required_main_cpu_ns = 45'000'000;
    budget.beginFrame(next);
    CHECK(budget.snapshot().required_main_gpu_wait_observations == 0);
    CHECK(budget.snapshot().main_busy); // Original CPU-only behavior remains.
    budget.recordRequiredMainWork(0);
    CHECK_FALSE(budget.snapshot().main_busy);
    CHECK(budget.snapshot().required_main_pressure_ns == 0);
}

TEST_CASE("Required main pressure and diagnostic operands saturate rather than wrap",
          "[native-frame-budget][main-gpu-feedback]")
{
    constexpr auto maximum = std::numeric_limits<std::uint64_t>::max();
    Budget budget;
    auto input = frame(1); input.frame_interval_ns = maximum;
    input.required_main_cpu_ns = maximum - 10;
    budget.beginFrame(input);
    REQUIRE(budget.recordRequiredMainGpuWait(1, 20, 0));
    CHECK(budget.snapshot().required_main_pressure_ns == maximum);
    CHECK(budget.snapshot().required_main_pressure_saturated);
    CHECK_FALSE(budget.snapshot().required_main_gpu_wait_saturated);
    REQUIRE(budget.recordRequiredMainGpuWait(1, maximum, 0));
    CHECK(budget.snapshot().required_main_gpu_wait_wall_ns == maximum);
    CHECK(budget.snapshot().required_main_gpu_wait_non_cpu_ns == maximum);
    CHECK(budget.snapshot().required_main_gpu_wait_saturated);
    CHECK(budget.snapshot().required_main_pressure_ns == maximum);
    CHECK(budget.snapshot().main_busy);
    budget.beginFrame(frame(3));
    CHECK_FALSE(budget.snapshot().required_main_gpu_wait_saturated);
    CHECK_FALSE(budget.snapshot().required_main_pressure_saturated);
    CHECK(budget.snapshot().required_main_gpu_wait_wall_ns == 0);
    CHECK(budget.snapshot().required_main_pressure_ns == 20'000'000);
}

TEST_CASE("Required main feedback closes on draining without revoking completion owners",
          "[native-frame-budget][main-gpu-feedback]")
{
    Budget budget;
    budget.beginFrame(frame(1));
    auto owner = budget.tryAcquire(Budget::Work::ordinary_probe, 0, 1).credit;
    REQUIRE(owner);
    REQUIRE(budget.recordRequiredMainGpuWait(1, 40'000'000, 0));
    budget.beginDrain();
    CHECK_FALSE(budget.snapshot().main_observations_open);
    CHECK_FALSE(budget.recordRequiredMainGpuWait(1, 10'000'000, 0));
    CHECK(budget.snapshot().required_main_gpu_wait_observations == 1);
    CHECK(budget.snapshot().optional_views_in_flight == 1);
    CHECK_FALSE(budget.tryAcquire(Budget::Work::ordinary_probe, 0, 0));
    CHECK(budget.tryAcquire(Budget::Work::upload, 1)); // Existing drain progress.
    owner.reset();
    CHECK(budget.snapshot().optional_views_in_flight == 0);
}

TEST_CASE("Retained packet bytes respect memory pressure while useful CPU preparation survives a busy frame",
          "[native-frame-budget][preparation-bytes]")
{
    Budget::Limits limits; limits.preparation_jobs = 4; limits.preparation_bytes_in_flight = 16;
    Budget budget(limits);
    auto busy = frame(1); busy.required_main_cpu_ns = busy.frame_interval_ns;
    budget.beginFrame(busy); REQUIRE(budget.snapshot().main_busy);
    auto useful = budget.tryAcquire(Budget::Work::preparation, 8); REQUIRE(useful);
    auto pressure = frame(2); pressure.os_available_bytes = 1;
    budget.beginFrame(pressure); REQUIRE(budget.snapshot().memory_pressure);
    auto denied = budget.tryAcquire(Budget::Work::preparation, 1);
    CHECK_FALSE(denied); CHECK(denied.reason == Budget::Reason::memory_pressure);
    auto legacy = budget.tryAcquire(Budget::Work::preparation); REQUIRE(legacy);
    CHECK(budget.snapshot().preparation_bytes_in_flight == 8); // Active jobs are not revoked.
    useful.credit.reset(); legacy.credit.reset();
    budget.beginFrame(frame(3));
    CHECK_FALSE(budget.snapshot().memory_pressure);
    auto recovered = budget.tryAcquire(Budget::Work::preparation, 16); REQUIRE(recovered);
    CHECK(budget.snapshot().preparation_bytes_in_flight == 16);
    recovered.credit.reset();
}

TEST_CASE("Preparation byte admission rejects unknown oversize and overflowing capacities without phantom debt",
          "[native-frame-budget][preparation-bytes]")
{
    Budget::Limits limits; limits.preparation_jobs = 3; limits.preparation_bytes_in_flight = 8;
    Budget bounded(limits);
    CHECK_FALSE(bounded.tryAcquire(Budget::Work::preparation, Budget::unknown_bytes));
    CHECK_FALSE(bounded.tryAcquire(Budget::Work::preparation, 9));
    CHECK(bounded.snapshot().preparation_in_flight == 0);
    CHECK(bounded.snapshot().preparation_bytes_in_flight == 0);
    limits.preparation_bytes_in_flight = std::numeric_limits<std::uint64_t>::max();
    Budget large(limits);
    auto first = large.tryAcquire(Budget::Work::preparation, Budget::unknown_bytes - 1); REQUIRE(first);
    CHECK_FALSE(large.tryAcquire(Budget::Work::preparation, 2));
    CHECK(large.snapshot().preparation_bytes_in_flight == Budget::unknown_bytes - 1);
    auto legacy = large.tryAcquire(Budget::Work::preparation); REQUIRE(legacy);
    first.credit.reset();
    CHECK(large.snapshot().preparation_bytes_in_flight == 0);
    CHECK(large.snapshot().preparation_in_flight == 1);
    legacy.credit.reset();
    CHECK(large.snapshot().preparation_in_flight == 0);
    Budget defaults;
    auto full = defaults.tryAcquire(Budget::Work::preparation, 32ULL * 1024 * 1024); REQUIRE(full);
    CHECK_FALSE(defaults.tryAcquire(Budget::Work::preparation, 1));
}

TEST_CASE("Closed main GPU pressure coordinates the next early admission without replaying measurements",
          "[native-frame-budget][main-gpu-history][PPD-409][PPD-490]")
{
    Budget budget(smallScene());
    auto input = frame(10);
    input.main_pressure_continuity = true;
    input.frame_interval_ns = 64'000'000;
    input.required_main_cpu_ns = 14'000'000;
    budget.beginFrame(input);
    REQUIRE(budget.recordRequiredMainGpuWait(10, 39'000'000, 1'000'000));
    REQUIRE(budget.closeMainObservations(10));
    input.frame = 11;
    budget.beginFrame(input); // Before this display has reached main admission.
    auto early = budget.snapshot();
    CHECK(early.previous_main_gpu_wait_valid);
    CHECK(early.previous_main_gpu_wait_frame == 10);
    CHECK(early.previous_main_gpu_wait_non_cpu_ns == 38'000'000);
    CHECK(early.required_main_gpu_wait_observations == 0);
    CHECK(early.required_main_gpu_wait_wall_ns == 0);
    CHECK(early.required_main_gpu_wait_non_cpu_ns == 0);
    CHECK(early.required_main_gpu_pressure_ns == 38'000'000);
    CHECK(early.required_main_pressure_ns == 52'000'000);
    REQUIRE(early.main_busy);
    CHECK(budget.decodeCeiling(2, 4, 6) == 6); // The preserved wait hint still governs optional owners below.
    CHECK_FALSE(budget.tryAcquire(Budget::Work::ordinary_probe, 0, 11));
    CHECK_FALSE(budget.tryAcquire(Budget::Work::hero_probe, 0, 11));
    CHECK_FALSE(budget.tryAcquire(Budget::Work::scene_publication, 1, 11));
    auto upload = budget.tryAcquire(Budget::Work::upload, 4, 11);
    REQUIRE(upload);
    CHECK(upload.reason == Budget::Reason::admitted);
    CHECK(budget.tryAcquire(Budget::Work::upload, 4, 11));
    auto aged_scene = budget.tryAcquire(Budget::Work::scene_publication, 1, 8);
    auto aged_probe = budget.tryAcquire(Budget::Work::ordinary_probe, 0, 8);
    auto aged_hero = budget.tryAcquire(Budget::Work::hero_probe, 0, 8);
    REQUIRE(aged_scene); REQUIRE(aged_probe); REQUIRE(aged_hero);
    CHECK(aged_scene.reason == Budget::Reason::progress);
    CHECK(aged_probe.reason == Budget::Reason::progress);
    CHECK(aged_hero.reason == Budget::Reason::progress);
    CHECK_FALSE(budget.tryAcquire(Budget::Work::ordinary_probe, 0, 8));
    auto completion = aged_probe.credit;
    aged_probe.credit.reset();
    upload.credit.reset(); aged_scene.credit.reset(); aged_hero.credit.reset();
    REQUIRE(budget.closeMainObservations(11)); // No measured wait this frame.
    input.frame = 12;
    budget.beginFrame(input);
    CHECK(budget.snapshot().previous_main_gpu_wait_valid);
    CHECK(budget.snapshot().previous_main_gpu_wait_frame == 11);
    CHECK(budget.snapshot().previous_main_gpu_wait_non_cpu_ns == 0);
    CHECK_FALSE(budget.snapshot().main_busy); // Never re-export the inherited hint.
    CHECK(budget.snapshot().optional_views_in_flight == 1);
    completion.reset();
    CHECK(budget.snapshot().optional_views_in_flight == 0);
    CHECK(budget.decodeCeiling(2, 4, 6) == 6);
    CHECK(budget.tryAcquire(Budget::Work::ordinary_probe, 0, 12));
}

TEST_CASE("Prior and current main waits share one pressure operand while unknown clocks stay unknown",
          "[native-frame-budget][main-gpu-history][PPD-409]")
{
    Budget budget;
    auto input = frame(0);
    input.main_pressure_continuity = true;
    input.required_main_cpu_ns = 10;
    budget.beginFrame(input);
    REQUIRE(budget.recordRequiredMainGpuWait(0, 50, 10));
    REQUIRE(budget.closeMainObservations(0));
    input.frame = 1;
    budget.beginFrame(input);
    REQUIRE(budget.snapshot().previous_main_gpu_wait_valid);
    CHECK(budget.snapshot().previous_main_gpu_wait_frame == 0); // Frame zero is valid.
    REQUIRE(budget.recordRequiredMainGpuWait(1, 15, 5));
    CHECK(budget.snapshot().required_main_gpu_wait_non_cpu_ns == 10);
    CHECK(budget.snapshot().required_main_gpu_pressure_ns == 40);
    CHECK(budget.snapshot().required_main_pressure_ns == 50); // Not 10+40+10.
    REQUIRE(budget.recordRequiredMainGpuWait(1, 60, 5));
    CHECK(budget.snapshot().required_main_gpu_wait_non_cpu_ns == 65);
    CHECK(budget.snapshot().required_main_gpu_pressure_ns == 65);
    CHECK(budget.snapshot().required_main_pressure_ns == 75);
    REQUIRE(budget.recordRequiredMainGpuWait(1, 900, std::nullopt));
    CHECK(budget.snapshot().required_main_gpu_wait_unknown_observations == 1);
    CHECK(budget.snapshot().required_main_gpu_wait_wall_ns == 975);
    CHECK(budget.snapshot().required_main_gpu_wait_thread_cpu_ns == 10);
    CHECK(budget.snapshot().required_main_pressure_ns == 75);
    REQUIRE(budget.closeMainObservations(1));
    input.frame = 2;
    budget.beginFrame(input);
    CHECK(budget.snapshot().previous_main_gpu_wait_non_cpu_ns == 65);
    REQUIRE(budget.recordRequiredMainGpuWait(2, 1'000, std::nullopt));
    REQUIRE(budget.closeMainObservations(2));
    input.frame = 3;
    budget.beginFrame(input);
    CHECK(budget.snapshot().previous_main_gpu_wait_non_cpu_ns == 0);
    CHECK(budget.snapshot().required_main_pressure_ns == 10);
}

TEST_CASE("Main pressure history requires both lifecycle boundaries and an exact closed owner",
          "[native-frame-budget][main-gpu-history][PPD-409]")
{
    for (int condition = 0; condition < 5; ++condition)
    {
        CAPTURE(condition);
        Budget budget;
        auto input = frame(1);
        input.main_pressure_continuity = condition != 0;
        budget.beginFrame(input);
        REQUIRE(budget.recordRequiredMainGpuWait(1, 40'000'000, 0));
        if (condition != 2) REQUIRE(budget.closeMainObservations(1));
        input.frame = condition == 3 ? 3 : 2;
        input.main_pressure_continuity = condition != 1;
        if (condition == 4)
        {
            std::thread new_owner([&] { budget.beginFrame(input); });
            new_owner.join();
        }
        else budget.beginFrame(input);
        CHECK_FALSE(budget.snapshot().previous_main_gpu_wait_valid);
        CHECK(budget.snapshot().previous_main_gpu_wait_non_cpu_ns == 0);
        CHECK(budget.snapshot().required_main_gpu_pressure_ns == 0);
        CHECK_FALSE(budget.snapshot().main_busy);
    }
    // One explicit reset frame also bars exporting that frame's wait into a
    // newly normal scene; only the next continuous normal pair can share it.
    Budget budget;
    auto input = frame(1);
    input.main_pressure_continuity = false;
    budget.beginFrame(input);
    REQUIRE(budget.recordRequiredMainGpuWait(1, 40'000'000, 0));
    REQUIRE(budget.closeMainObservations(1));
    input.frame = 2; input.main_pressure_continuity = true;
    budget.beginFrame(input);
    CHECK_FALSE(budget.snapshot().previous_main_gpu_wait_valid);
    REQUIRE(budget.closeMainObservations(2));
    input.frame = 3; budget.beginFrame(input);
    CHECK(budget.snapshot().previous_main_gpu_wait_valid);
    CHECK(budget.snapshot().previous_main_gpu_wait_non_cpu_ns == 0);
}

TEST_CASE("Main pressure hints preserve saturation and drain retirement without extending history",
          "[native-frame-budget][main-gpu-history][PPD-409]")
{
    Budget budget;
    auto input = frame(1); input.main_pressure_continuity = true;
    budget.beginFrame(input);
    REQUIRE(budget.recordRequiredMainGpuWait(1, Budget::unknown_bytes, 0));
    REQUIRE(budget.closeMainObservations(1));
    input.frame = 2; budget.beginFrame(input);
    CHECK(budget.snapshot().required_main_gpu_pressure_ns == Budget::unknown_bytes);
    CHECK(budget.snapshot().required_main_pressure_saturated);
    CHECK_FALSE(budget.snapshot().required_main_gpu_wait_saturated);
    CHECK(budget.snapshot().required_main_gpu_wait_observations == 0);
    const auto before_duplicate = budget.snapshot();
    auto stale = input; stale.main_pressure_continuity = false;
    budget.beginFrame(stale); stale.frame = 1; budget.beginFrame(stale);
    CHECK(budget.snapshot().previous_main_gpu_wait_valid);
    CHECK(budget.snapshot().required_main_pressure_ns == before_duplicate.required_main_pressure_ns);
    auto owner = budget.tryAcquire(Budget::Work::upload, 1).credit;
    REQUIRE(owner);
    budget.beginDrain();
    CHECK_FALSE(budget.snapshot().previous_main_gpu_wait_valid);
    CHECK(budget.snapshot().required_main_gpu_pressure_ns == 0);
    CHECK_FALSE(budget.recordRequiredMainGpuWait(2, 1, 0));
    CHECK(budget.snapshot().uploads_in_flight == 1);
    owner.reset();
    CHECK(budget.snapshot().uploads_in_flight == 0);
}

TEST_CASE("Native admission keeps overlapping driver backing and logical debt scopes separate",
          "[native-frame-budget][unique-allocation]")
{
    Budget budget;
    auto input = frame(1);
    input.native_allocated_bytes = 60;
    input.native_owned_reported_bytes = 50;
    input.native_owned_unknown_declared_bytes = 30;
    input.native_budget_bytes = 90;
    // A disabled/incomplete accounting source is not invented as a live total.
    budget.beginFrame(input);
    CHECK(budget.snapshot().native_driver_allocated_bytes == 60);
    CHECK(budget.snapshot().native_admission_allocated_bytes == 60);
    CHECK_FALSE(budget.snapshot().native_owned_accounting);
    CHECK_FALSE(budget.snapshot().memory_pressure);
    input.native_owned_accounting = true;
    input.native_registered_use_tracking = true;
    ++input.frame; budget.beginFrame(input);
    CHECK(budget.snapshot().native_admission_allocated_bytes == 80); // max(60,50+30), not 140.
    CHECK(budget.snapshot().native_owned_reported_bytes == 50);
    CHECK(budget.snapshot().native_owned_unknown_declared_bytes == 30);
    CHECK(budget.snapshot().native_registered_use_tracking);
    CHECK_FALSE(budget.snapshot().memory_pressure);
    auto upload = budget.tryAcquire(Budget::Work::upload, 8);
    REQUIRE(upload);
    CHECK(budget.snapshot().upload_bytes_in_flight == 8);
    CHECK(budget.snapshot().native_admission_allocated_bytes == 80); // Debt is not another backing allocation.
    input.native_allocated_bytes = 100;
    ++input.frame; budget.beginFrame(input);
    CHECK(budget.snapshot().native_admission_allocated_bytes == 100);
    CHECK(budget.snapshot().memory_pressure);
    CHECK(budget.decodeCeiling(2,4,6) == 2);
    CHECK_FALSE(budget.tryAcquire(Budget::Work::preparation, 1));
    CHECK(budget.snapshot().uploads_in_flight == 1);
    upload.credit.reset();
    CHECK(budget.snapshot().uploads_in_flight == 0);
}

TEST_CASE("Unique allocation fallback saturates and never claims unsupported completion coverage",
          "[native-frame-budget][unique-allocation]")
{
    Budget budget;
    auto input = frame(1);
    input.native_owned_accounting = true;
    input.native_owned_reported_bytes = Budget::unknown_bytes - 5;
    input.native_owned_unknown_declared_bytes = 6;
    input.native_budget_bytes = 100;
    budget.beginFrame(input);
    CHECK(budget.snapshot().native_allocation_estimate_saturated);
    CHECK(budget.snapshot().native_admission_allocated_bytes == Budget::unknown_bytes);
    CHECK(budget.snapshot().memory_pressure);
    CHECK_FALSE(budget.snapshot().native_registered_use_tracking);
    input.native_registered_use_tracking = true;
    input.native_owned_accounting = false;
    ++input.frame; budget.beginFrame(input);
    CHECK_FALSE(budget.snapshot().native_allocation_estimate_saturated);
    CHECK_FALSE(budget.snapshot().native_registered_use_tracking);
    CHECK(budget.snapshot().native_admission_allocated_bytes == 0);
    CHECK_FALSE(budget.snapshot().memory_pressure);
    input.native_owned_accounting = true; input.native_budget_bytes = 0;
    ++input.frame; budget.beginFrame(input);
    CHECK(budget.snapshot().native_allocation_estimate_saturated);
    CHECK_FALSE(budget.snapshot().memory_pressure); // No supplied native bound.
    input.os_available_bytes = 0;
    ++input.frame; budget.beginFrame(input);
    CHECK(budget.snapshot().memory_pressure); // Existing OS/process guards still apply.
}

TEST_CASE("Busy main CPU and GPU waits preserve bounded upload count capacity",
          "[native-frame-budget][PPD-490]")
{
    for (bool gpu_wait : {false, true}) for (bool completion_count : {false, true})
    {
        INFO("main GPU wait=" << gpu_wait << ", completion count limit=" << completion_count);
        auto limits = small();
        limits.uploads_per_frame = completion_count ? 5 : 3;
        limits.uploads_in_flight = completion_count ? 3 : 5;
        limits.upload_bytes_per_frame = limits.upload_bytes_in_flight = 100;
        Budget budget(limits);
        auto input = frame(10);
        input.os_available_bytes = input.process_headroom_bytes = 8ULL * 1024 * 1024 * 1024;
        input.required_main_cpu_ns = gpu_wait ? 5'000'000 : 45'000'000;
        budget.beginFrame(input);
        if (gpu_wait) REQUIRE(budget.recordRequiredMainGpuWait(10, 41'000'000, 1'000'000));
        REQUIRE(budget.snapshot().main_busy); REQUIRE_FALSE(budget.snapshot().memory_pressure);
        std::vector<Budget::Lease> uploads;
        for (unsigned i = 0; i < 3; ++i)
        {
            auto upload = budget.tryAcquire(Budget::Work::upload, 4, 10);
            CHECK(upload); CHECK(upload.reason == Budget::Reason::admitted);
            if (upload) uploads.push_back(std::move(upload.credit));
        }
        CHECK(budget.snapshot().uploads_this_frame == 3);
        CHECK(budget.snapshot().uploads_in_flight == 3);
        CHECK(budget.snapshot().upload_bytes_this_frame == 12);
        auto fourth = budget.tryAcquire(Budget::Work::upload, 4, 10);
        CHECK_FALSE(fourth);
        CHECK(fourth.reason == (completion_count ? Budget::Reason::in_flight : Budget::Reason::frame_work));
        uploads.clear();
        CHECK(budget.snapshot().uploads_in_flight == 0);
        CHECK(budget.snapshot().upload_bytes_in_flight == 0);
        auto after_retirement = budget.tryAcquire(Budget::Work::upload, 4, 10);
        if (completion_count) CHECK(after_retirement); // Retirement releases the independent live count.
        else CHECK_FALSE(after_retirement); // Retirement cannot refill today's frame count.
        CHECK_FALSE(budget.tryAcquire(Budget::Work::ordinary_probe, 0, 10));
        CHECK_FALSE(budget.tryAcquire(Budget::Work::hero_probe, 0, 10));
        CHECK_FALSE(budget.tryAcquire(Budget::Work::scene_publication, 1, 10));
        ++input.frame; budget.beginFrame(input);
        CHECK(budget.tryAcquire(Budget::Work::upload, 4, 11));
    }
}

TEST_CASE("Busy upload submission keeps frame bytes and completion bytes independently bounded",
          "[native-frame-budget][PPD-490]")
{
    for (bool gpu_wait : {false, true}) for (bool completion_limit : {false, true})
    {
        INFO("main GPU wait=" << gpu_wait << ", completion byte limit=" << completion_limit);
        auto limits = small();
        limits.uploads_per_frame = limits.uploads_in_flight = 4;
        limits.upload_bytes_per_frame = completion_limit ? 100 : 10;
        limits.upload_bytes_in_flight = completion_limit ? 10 : 100;
        Budget budget(limits);
        auto input = frame(10);
        input.os_available_bytes = input.process_headroom_bytes = 8ULL * 1024 * 1024 * 1024;
        input.required_main_cpu_ns = gpu_wait ? 5'000'000 : 45'000'000;
        budget.beginFrame(input);
        if (gpu_wait) REQUIRE(budget.recordRequiredMainGpuWait(10, 41'000'000, 1'000'000));
        REQUIRE(budget.snapshot().main_busy); REQUIRE_FALSE(budget.snapshot().memory_pressure);
        auto first = budget.tryAcquire(Budget::Work::upload, 6, 10); REQUIRE(first);
        auto second = budget.tryAcquire(Budget::Work::upload, 4, 10); CHECK(second);
        CHECK(budget.snapshot().upload_bytes_this_frame == 10);
        CHECK(budget.snapshot().upload_bytes_in_flight == 10);
        auto denied = budget.tryAcquire(Budget::Work::upload, 1, 10);
        CHECK_FALSE(denied);
        CHECK(denied.reason == (completion_limit ? Budget::Reason::in_flight : Budget::Reason::frame_work));
        auto completion_owner = first.credit;
        first.credit.reset();
        CHECK(budget.snapshot().upload_bytes_in_flight == 10); // A copied completion lease still owns bytes.
        if (completion_limit)
        {
            ++input.frame; budget.beginFrame(input);
            auto still_full = budget.tryAcquire(Budget::Work::upload, 1, 11);
            CHECK_FALSE(still_full); CHECK(still_full.reason == Budget::Reason::in_flight);
            completion_owner.reset();
            CHECK(budget.snapshot().upload_bytes_in_flight == 4);
            auto replacement = budget.tryAcquire(Budget::Work::upload, 6, 11); CHECK(replacement);
            CHECK(budget.snapshot().upload_bytes_in_flight == 10);
            CHECK_FALSE(budget.tryAcquire(Budget::Work::upload, 1, 11));
        }
        else
        {
            completion_owner.reset();
            CHECK(budget.snapshot().upload_bytes_in_flight == 4);
            auto frame_full = budget.tryAcquire(Budget::Work::upload, 1, 10);
            CHECK_FALSE(frame_full); CHECK(frame_full.reason == Budget::Reason::frame_work);
        }
        second.credit.reset();
        CHECK(budget.snapshot().uploads_in_flight == 0);
        CHECK(budget.snapshot().upload_bytes_in_flight == 0);
    }
}

TEST_CASE("Low OS or process memory preserves the one-upload progress lane",
          "[native-frame-budget][PPD-490]")
{
    for (bool process_pressure : {false, true})
    {
        auto limits = small();
        limits.uploads_per_frame = limits.uploads_in_flight = 4;
        limits.upload_bytes_per_frame = limits.upload_bytes_in_flight = 100;
        Budget budget(limits);
        auto input = frame(10);
        input.os_available_bytes = process_pressure ? 8ULL * 1024 * 1024 * 1024 : 0;
        input.process_headroom_bytes = process_pressure ? 0 : 8ULL * 1024 * 1024 * 1024;
        budget.beginFrame(input);
        REQUIRE(budget.snapshot().memory_pressure); REQUIRE_FALSE(budget.snapshot().main_busy);
        auto first = budget.tryAcquire(Budget::Work::upload, 4, 10); REQUIRE(first);
        CHECK(first.reason == Budget::Reason::progress);
        auto second = budget.tryAcquire(Budget::Work::upload, 4, 10);
        CHECK_FALSE(second); CHECK(second.reason == Budget::Reason::memory_pressure);
        first.credit.reset();
        auto still_one = budget.tryAcquire(Budget::Work::upload, 4, 10);
        CHECK_FALSE(still_one); CHECK(still_one.reason == Budget::Reason::memory_pressure);
        ++input.frame; budget.beginFrame(input);
        auto next = budget.tryAcquire(Budget::Work::upload, 4, 11); REQUIRE(next);
        CHECK(next.reason == Budget::Reason::progress);
    }
}

TEST_CASE("Busy upload admission preserves oversized exclusivity and shutdown progress",
          "[native-frame-budget][PPD-490]")
{
    Budget budget(small());
    auto input = frame(10); input.required_main_cpu_ns = 45'000'000;
    budget.beginFrame(input); REQUIRE(budget.snapshot().main_busy);
    auto oversized = budget.tryAcquire(Budget::Work::upload, 64, 10); REQUIRE(oversized);
    CHECK(budget.snapshot().upload_bytes_in_flight == 64);
    CHECK_FALSE(budget.tryAcquire(Budget::Work::upload, 1, 10));
    ++input.frame; budget.beginFrame(input);
    CHECK_FALSE(budget.tryAcquire(Budget::Work::upload, 1, 11));
    auto completion = oversized.credit; oversized.credit.reset();
    CHECK(budget.snapshot().upload_bytes_in_flight == 64);
    completion.reset();
    CHECK(budget.snapshot().uploads_in_flight == 0);
    auto normal = budget.tryAcquire(Budget::Work::upload, 4, 11); REQUIRE(normal);
    CHECK(normal.reason == Budget::Reason::admitted);
    CHECK_FALSE(budget.tryAcquire(Budget::Work::ordinary_probe, 0, 11));
    CHECK_FALSE(budget.tryAcquire(Budget::Work::scene_publication, 1, 11));
    budget.beginDrain();
    auto draining = budget.tryAcquire(Budget::Work::upload, 4, 11); REQUIRE(draining);
    CHECK(draining.reason == Budget::Reason::admitted);
    normal.credit.reset(); draining.credit.reset();
    CHECK(budget.snapshot().uploads_in_flight == 0);
    CHECK(budget.snapshot().upload_bytes_in_flight == 0);
}
