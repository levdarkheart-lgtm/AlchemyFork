/**
 * @file almetal_diagnostic_telemetry_test.mm
 * @brief Real bounded writer, scope, loss and native completion diagnostics.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#include "../almetaldiagnostictelemetry.h"
#include "../almetaldevice.h"

#import <Foundation/Foundation.h>
#import <Metal/Metal.h>
#include <catch2/catch_test_macros.hpp>
#include <dispatch/dispatch.h>

#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <numeric>
#include <string>
#include <thread>
#include <vector>
#include <sys/stat.h>

namespace DT = ALMetalDiagnosticTelemetry;
namespace
{
struct Session
{
    DT::Config config;
    std::string directory;
    Session()
    {
        char pattern[] = "/tmp/almetal-diagnostic-test-XXXXXX";
        auto* path = mkdtemp(pattern);
        REQUIRE(path);
        directory = path;
        config.path = directory + "/events.jsonl";
        config.source_sha = "92ddb0966c21677956eab3ecfe8dbee44a9ab813";
        config.build_id = "contained-test";
    }
    ~Session()
    {
        DT::stop();
        // Requested cost evidence is deliberately retained by its external
        // directory. Ordinary contained fixtures do not retain temporary data.
        if (!directory.empty()) std::filesystem::remove_all(directory);
    }
    void start()
    {
        std::string error;
        REQUIRE(DT::start(config, &error));
        REQUIRE(error.empty());
    }
    std::vector<NSDictionary*> rows()
    {
        DT::stop();
        std::ifstream stream(config.path);
        REQUIRE(stream.good());
        std::vector<NSDictionary*> result;
        std::string line;
        while (std::getline(stream, line))
        {
            auto data = [NSData dataWithBytes:line.data() length:line.size()];
            NSError* error = nil;
            id object = [NSJSONSerialization JSONObjectWithData:data options:0 error:&error];
            REQUIRE(error == nil);
            REQUIRE([object isKindOfClass:NSDictionary.class]);
            result.push_back(object);
        }
        REQUIRE(result.size() >= 2);
        CHECK([result.front()[@"event"] isEqual:@"header"]);
        CHECK([result.back()[@"event"] isEqual:@"footer"]);
        return result;
    }
};

std::vector<NSDictionary*> events(const std::vector<NSDictionary*>& rows, NSString* name)
{
    std::vector<NSDictionary*> result;
    for (auto row : rows) if ([row[@"event"] isEqual:name]) result.push_back(row);
    return result;
}

std::uint64_t number(NSDictionary* row, NSString* name)
{
    return [row[name] unsignedLongLongValue];
}

void awaitCompletions(std::uint64_t count)
{
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(3);
    while (DT::statistics().commands_completed < count && std::chrono::steady_clock::now() < deadline)
        std::this_thread::yield();
    REQUIRE(DT::statistics().commands_completed == count);
}
}

TEST_CASE("almetal: diagnostic disabled path leaves scopes and sinks untouched",
          "[almetal][diagnostic-telemetry]")
{
    DT::stop();
    CHECK_FALSE(DT::enabled());
    const auto before = DT::statistics();
    {
        ALMetalDiagnosticFrameScope frame({123, DT::ViewKind::main, 4});
        CHECK(DT::currentFrameTag().frame_id == 0);
        DT::recordMarker("disabled", {}, 1);
        DT::recordMetrics({}, "disabled", {});
        DT::recordMetricsForSession(0, {}, "disabled_zero_session", {});
        DT::recordMetricsForSession(before.session_id, {}, "disabled_previous_session", {});
        DT::recordFrame({});
        CHECK(DT::commandCreateBegin("Alchemy idle barrier").command_id == 0);
    }
    CHECK(DT::statistics().attempted == before.attempted);
    CHECK(DT::statistics().commands_created == before.commands_created);
}

TEST_CASE("almetal: diagnostic provenance numeric records and explicit nested worker scopes",
          "[almetal][diagnostic-telemetry]")
{
    Session session; session.start();
    DT::FrameTag main{41, DT::ViewKind::main, -1};
    {
        ALMetalDiagnosticFrameScope outer(main);
        CHECK(DT::currentFrameTag().frame_id == 41);
        {
            ALMetalDiagnosticFrameScope probe({41, DT::ViewKind::ordinary_probe, 2});
            DT::recordMarker("probe\"quoted", DT::currentFrameTag(), 7);
            CHECK(DT::currentFrameTag().view_index == 2);
        }
        CHECK(DT::currentFrameTag().view_kind == DT::ViewKind::main);
        std::atomic<bool> unknown{false}, explicit_tag{false};
        std::thread worker([&]
        {
            unknown.store(DT::currentFrameTag().frame_id == 0);
            DT::recordMarker("worker_unknown", DT::currentFrameTag());
            ALMetalDiagnosticFrameScope copied(main);
            explicit_tag.store(DT::currentFrameTag().frame_id == 41);
            DT::recordMetrics(DT::currentFrameTag(), "main_lighting", {3,4,2,1,0,0,0,0});
        });
        worker.join();
        REQUIRE(unknown); REQUIRE(explicit_tag);
        DT::FrameRecord f;
        f.iteration_id = 9; f.begin_display_frame = 40; f.end_display_frame = 41;
        f.start_mach_ns = DT::machTimeNs(); f.end_mach_ns = DT::machTimeNs();
        f.begin_startup_state = 2; f.end_startup_state = 3; f.begin_flags = 5; f.end_flags = 6;
        f.drawable_width = 64; f.drawable_height = 48; f.quality = 6;
        f.begin_teleport_state = 1; f.end_teleport_state = 2;
        f.outcome = DT::FrameOutcome::incomplete; f.native_exact = true;
        DT::recordFrame(f);
    }
    CHECK(DT::currentFrameTag().frame_id == 0);
    auto rows = session.rows();
    auto header = rows.front(); auto footer = rows.back();
    CHECK([header[@"source_sha"] isEqual:@"92ddb0966c21677956eab3ecfe8dbee44a9ab813"]);
    CHECK([header[@"cpu_clock"] isEqual:@"mach_absolute_time_ns"]);
    CHECK([header[@"gpu_clock"] isEqual:@"system_mach_seconds"]);
    CHECK([header[@"profile"] isEqual:@"full"]);
    CHECK(number(header,@"calibration_before_mach_ns") <= number(header,@"calibration_after_mach_ns"));
    CHECK(number(header,@"calibration_unix_ns") > 1'700'000'000'000'000'000ull);
    auto markers = events(rows,@"marker"); REQUIRE(markers.size() == 2);
    CHECK([markers[0][@"name"] isEqual:@"probe\"quoted"]);
    CHECK(number(markers[0],@"view_kind") == 3);
    CHECK(number(markers[0],@"view_index") == 2);
    CHECK(number(markers[1],@"frame_id") == 0);
    auto metrics = events(rows,@"metrics"); REQUIRE(metrics.size() == 1);
    CHECK(number(metrics[0],@"frame_id") == 41);
    CHECK(([metrics[0][@"values"] isEqual:@[@3,@4,@2,@1,@0,@0,@0,@0]]));
    auto frames = events(rows,@"frame"); REQUIRE(frames.size() == 1);
    CHECK(number(frames[0],@"iteration_id") == 9);
    CHECK(number(frames[0],@"begin_display_frame") == 40);
    CHECK(number(frames[0],@"end_display_frame") == 41);
    CHECK(number(frames[0],@"outcome") == 1);
    CHECK([frames[0][@"native_exact"] boolValue]);
    CHECK(number(footer,@"attempted") == 4);
    CHECK(number(footer,@"written") == 4);
    CHECK(number(footer,@"dropped_full") == 0);
    CHECK(number(footer,@"filtered_frames") == 0);
    CHECK(number(footer,@"filtered_metrics") == 0);
    struct stat attributes{}; REQUIRE(::stat(session.config.path.c_str(), &attributes) == 0);
    CHECK((attributes.st_mode & 0777) == 0600);
}

TEST_CASE("almetal: diagnostic configuration refuses overwrite and invalid provenance",
          "[almetal][diagnostic-telemetry]")
{
    Session session; std::string error;
    auto invalid = session.config; invalid.source_sha = "not-a-source";
    CHECK_FALSE(DT::start(invalid, &error));
    CHECK_FALSE(std::filesystem::exists(session.config.path));
    invalid = session.config;
    invalid.profile = static_cast<DT::Profile>(2);
    CHECK_FALSE(DT::start(invalid, &error));
    CHECK_FALSE(std::filesystem::exists(session.config.path));
    session.start();
    CHECK_FALSE(DT::start(session.config, &error));
    DT::stop();
    auto bytes = std::filesystem::file_size(session.config.path);
    CHECK_FALSE(DT::start(session.config, &error));
    CHECK(std::filesystem::file_size(session.config.path) == bytes);
    CHECK_FALSE(DT::enabled());
}

TEST_CASE("almetal: fixed production UI command label preserves the dynamic-label privacy boundary",
          "[almetal][diagnostic-telemetry][presentation-command-identity][ppd817]")
{
    Session session; session.start();
    const auto fixed = DT::commandCreateBegin("Alchemy production UI frame");
    DT::commandCreateEnd(fixed, true);
    DT::commandAbandoned(fixed);
    const auto dynamic = DT::commandCreateBegin("Alchemy production UI frame:private-asset-identity");
    DT::commandCreateEnd(dynamic, true);
    DT::commandAbandoned(dynamic);
    auto rows = session.rows();
    auto created = events(rows, @"command_create_begin");
    REQUIRE(created.size() == 2);
    CHECK([created[0][@"label"] isEqual:@"Alchemy production UI frame"]);
    CHECK([created[1][@"label"] isEqual:@"other_command"]);
    CHECK(number(created[0], @"command_id") == fixed.command_id);
    CHECK(number(created[0], @"session_id") == fixed.session_id);
    CHECK(number(rows.back(), @"command_labels_other") == 1);
}

TEST_CASE("almetal: diagnostic pressure is bounded lossy and visible in footer",
          "[almetal][diagnostic-telemetry]")
{
    Session session; session.config.ring_records = 2; session.config.writer_interval_ms = 100;
    session.start();
    std::array<std::thread,4> workers;
    for (auto& worker : workers) worker = std::thread([]
    {
        for (unsigned n = 0; n < 10000; ++n) DT::recordMetrics({}, "pressure", {n});
    });
    for (auto& worker : workers) worker.join();
    auto rows = session.rows(); auto footer = rows.back();
    CHECK(number(footer,@"attempted") == 40000);
    CHECK(number(footer,@"dropped_full") + number(footer,@"dropped_contention") > 0);
    CHECK(number(footer,@"queued") + number(footer,@"dropped_full") + number(footer,@"dropped_contention") == 40000);
    CHECK(number(footer,@"written") == number(footer,@"queued"));
}

TEST_CASE("almetal: command timeline retains command and presentation records after an outer-loop flood",
          "[almetal][diagnostic-telemetry][diagnostic-command-timeline][ppd814]")
{
    Session first;
    first.config.profile = DT::Profile::command_timeline;
    first.config.max_bytes = 16 * 1024;
    first.config.ring_records = 64;
    first.config.writer_interval_ms = 100;
    first.start();
    const auto previous_session = DT::statistics().session_id;
    const DT::FrameTag source{7001, DT::ViewKind::shadow, 3};
    DT::CommandToken command;
    {
        ALMetalDiagnosticFrameScope scope(source);
        // Actual pipeline beginShadowViewBatch -> beginShadowFrameBatch label.
        command = DT::commandCreateBegin("Alchemy streamed shadow view");
        DT::commandCreateEnd(command, true);
        DT::commandCommitBegin(command);
        DT::commandCommitEnd(command);
    }
    REQUIRE(command.session_id == previous_session);
    REQUIRE(command.command_id != 0);

    // Exceed the retained incident's 61k outer iterations, including three
    // high-rate metrics per iteration. A 16KiB output budget cannot contain
    // this population if any of these rows reaches the writer queue.
    constexpr std::uint64_t iterations = 65536;
    DT::FrameRecord frame;
    for (std::uint64_t iteration = 0; iteration < iterations; ++iteration)
    {
        frame.iteration_id = iteration + 1;
        DT::recordFrame(frame);
        DT::recordMetrics({}, "cpu_idle", {iteration});
        DT::recordMetrics({}, "cpu_display_and_end_frame", {iteration});
        DT::recordMetrics({}, "required_main_pressure", {iteration});
    }
    CHECK(DT::enabled());
    const auto after_flood = DT::statistics();
    CHECK(after_flood.filtered_frames == iterations);
    CHECK(after_flood.filtered_metrics == iterations * 3);
    CHECK(after_flood.attempted == 4); // Filtering happens before enqueue.
    CHECK(after_flood.dropped_budget == 0);

    // Synthetic callbacks exercise the retention API, not GPU timing. Their
    // exact command/session/frame identities must remain available after the
    // unrelated outer-loop traffic has been intentionally excluded.
    DT::commandWaitBegin(command);
    DT::commandWaitEnd(command, 4);
    DT::commandCompleted(command, 4, 1., 2.);
    const auto abandoned = DT::commandCreateBegin("must-not-expose-asset-identifier");
    DT::commandCreateEnd(abandoned, true);
    DT::commandAbandoned(abandoned);
    DT::recordMarker("timeline_after_flood", source, 9);
    constexpr const char* retained[] = {
        "display_link_callback", "display_link_missed", "display_link_presented",
        "quiet_policy_config", "quiet_policy_stability", "scene_resources",
        "quiet_scene_started", "quiet_capture_trigger", "quiet_capture_windows",
    };
    for (unsigned index = 0; index < std::size(retained); ++index)
    {
        if (index == 2)
            DT::recordMetricsForSession(previous_session, source, retained[index], {42,43,44,45,46,47,48,49});
        else DT::recordMetrics(source, retained[index], {index});
    }
    // Neither a shared prefix nor a null name is an allowlist entry. Exercise
    // both ordinary and session-qualified metric entry points.
    DT::recordMetrics({}, "display_link_presented_extra", {});
    DT::recordMetricsForSession(previous_session, {}, nullptr, {});

    auto rows = first.rows();
    auto footer = rows.back();
    CHECK([rows.front()[@"profile"] isEqual:@"command_timeline"]);
    CHECK([footer[@"stop_reason"] isEqual:@"requested"]);
    CHECK(number(footer, @"filtered_frames") == iterations);
    CHECK(number(footer, @"filtered_metrics") == iterations * 3 + 2);
    CHECK(number(footer, @"attempted") == 20);
    CHECK(number(footer, @"queued") == 20);
    CHECK(number(footer, @"written") == 20);
    CHECK(number(footer, @"dropped_full") == 0);
    CHECK(number(footer, @"dropped_contention") == 0);
    CHECK(number(footer, @"dropped_budget") == 0);
    CHECK(number(footer, @"io_errors") == 0);
    CHECK(std::filesystem::file_size(first.config.path) <= first.config.max_bytes);
    CHECK(events(rows, @"frame").empty());
    auto creates = events(rows, @"command_create_begin");
    REQUIRE(creates.size() == 2);
    CHECK([creates[0][@"label"] isEqual:@"Alchemy streamed shadow view"]);
    CHECK([creates[1][@"label"] isEqual:@"other_command"]);
    CHECK(number(footer, @"command_labels_other") == 1);
    CHECK(number(footer, @"commands_created") == 2);
    CHECK(number(footer, @"commands_committed") == 1);
    CHECK(number(footer, @"commands_completed") == 1);
    CHECK(number(footer, @"commands_abandoned") == 1);
    CHECK(number(footer, @"pending_created_at_cutoff") == 0);
    CHECK(number(footer, @"pending_committed_at_cutoff") == 0);
    for (NSString* event in @[@"command_create_end", @"command_commit_begin", @"command_commit_end",
                              @"command_wait_begin", @"command_wait_end", @"command_complete", @"command_abandon"])
        CHECK_FALSE(events(rows, event).empty());
    auto completed = events(rows, @"command_complete");
    REQUIRE(completed.size() == 1);
    CHECK(number(completed[0], @"command_id") == command.command_id);
    CHECK(number(completed[0], @"frame_id") == source.frame_id);
    CHECK(number(completed[0], @"view_kind") == 4);
    CHECK(number(completed[0], @"view_index") == 3);
    auto metrics = events(rows, @"metrics");
    REQUIRE(metrics.size() == std::size(retained));
    for (unsigned index = 0; index < std::size(retained); ++index)
        CHECK([metrics[index][@"name"] isEqual:[NSString stringWithUTF8String:retained[index]]]);
    CHECK([metrics[2][@"name"] isEqual:@"display_link_presented"]);
    CHECK(([metrics[2][@"values"] isEqual:@[@42,@43,@44,@45,@46,@47,@48,@49]]));
    CHECK(number(metrics[2], @"frame_id") == source.frame_id);
    CHECK(events(rows, @"marker").size() == 1);
    for (auto row : rows) CHECK(number(row, @"session_id") == previous_session);

    // Restart under the same retention policy. The old native callback must
    // be rejected before it can enqueue a row OR alter filtered counters.
    const auto stopped = DT::statistics();
    DT::recordMetricsForSession(previous_session, source, "display_link_presented", {99});
    CHECK(DT::statistics().attempted == stopped.attempted);
    Session second;
    second.config.profile = DT::Profile::command_timeline;
    second.start();
    const auto current_session = DT::statistics().session_id;
    REQUIRE(current_session != previous_session);
    std::thread stale_callback([&]
    {
        DT::recordMetricsForSession(previous_session, source, "display_link_presented", {99});
        DT::recordMetricsForSession(previous_session, source, "cpu_idle", {99});
    });
    stale_callback.join();
    DT::recordMetricsForSession(0, source, "display_link_presented", {99});
    CHECK(DT::statistics().attempted == 0);
    CHECK(DT::statistics().filtered_frames == 0);
    CHECK(DT::statistics().filtered_metrics == 0);
    DT::recordMetricsForSession(current_session, {8002, DT::ViewKind::main, -1},
        "display_link_presented", {51,52,53,54,55,56,57,58});
    auto restarted = second.rows();
    auto current_metrics = events(restarted, @"metrics");
    REQUIRE(current_metrics.size() == 1);
    CHECK(number(current_metrics[0], @"session_id") == current_session);
    CHECK(number(current_metrics[0], @"frame_id") == 8002);
    CHECK(number(restarted.back(), @"attempted") == 1);
    CHECK(number(restarted.back(), @"filtered_metrics") == 0);
}

TEST_CASE("almetal: diagnostic byte and duration limits stop independently of GPU progress",
          "[almetal][diagnostic-telemetry]")
{
    SECTION("byte limit")
    {
        Session session; session.config.max_bytes = 8192; session.config.writer_interval_ms = 1;
        session.start();
        const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(1);
        while (DT::enabled() && std::chrono::steady_clock::now() < deadline)
            DT::recordMetrics({}, "bounded_bytes", {1,2,3,4,5,6,7,8});
        REQUIRE_FALSE(DT::enabled());
        auto rows = session.rows();
        CHECK([rows.back()[@"stop_reason"] isEqual:@"byte_limit"]);
        CHECK(number(rows.back(),@"dropped_budget") > 0);
        CHECK(std::filesystem::file_size(session.config.path) <= 8192);
    }
    SECTION("duration limit with pending command")
    {
        Session session; session.config.max_duration_seconds = 0.01; session.config.writer_interval_ms = 1;
        session.start();
        const auto command = DT::commandCreateBegin("private-asset-should-never-appear");
        DT::commandCreateEnd(command, true); DT::commandCommitBegin(command); DT::commandCommitEnd(command);
        std::this_thread::sleep_for(std::chrono::milliseconds(25));
        REQUIRE_FALSE(DT::enabled());
        auto rows = session.rows();
        CHECK([rows.back()[@"stop_reason"] isEqual:@"duration_limit"]);
        CHECK(number(rows.back(),@"pending_committed_at_cutoff") == 1);
        CHECK(number(rows.back(),@"commands_completed") == 0);
        CHECK([events(rows,@"command_create_begin")[0][@"label"] isEqual:@"other_command"]);
        // A delayed completion must not reopen or append to the closed file.
        const auto bytes = std::filesystem::file_size(session.config.path);
        DT::commandCompleted(command, 4, 1.0, 2.0);
        CHECK(std::filesystem::file_size(session.config.path) == bytes);
    }
}

TEST_CASE("almetal: diagnostic names truncate and old sessions cannot contaminate a restart",
          "[almetal][diagnostic-telemetry]")
{
    Session first; first.start();
    auto previous = DT::commandCreateBegin("Alchemy idle barrier");
    DT::commandCreateEnd(previous, true);
    DT::stop();
    Session second; second.start();
    DT::commandCompleted(previous, 4, 1.0, 2.0);
    DT::commandWaitBegin(previous); DT::commandWaitEnd(previous, 4);
    std::string long_static_name(400, 'x');
    DT::recordMarker(long_static_name.c_str(), {});
    auto rows = second.rows();
    CHECK(number(rows.back(),@"commands_completed") == 0);
    CHECK(number(rows.back(),@"names_truncated") == 1);
    auto markers = events(rows,@"marker"); REQUIRE(markers.size() == 1);
    CHECK([markers[0][@"name"] length] == 95);
    CHECK(number(rows.front(),@"session_id") != previous.session_id);
    auto waits = events(rows,@"command_wait_begin"); REQUIRE(waits.size() == 1);
    CHECK(number(waits[0],@"command_id") == 0);
    CHECK(number(waits[0],@"frame_id") == 0);
}

TEST_CASE("almetal: delayed metrics retain their session across stop and restart",
          "[almetal][diagnostic-telemetry][display-link]")
{
    Session first; first.start();
    const auto previous = DT::statistics().session_id;
    REQUIRE(previous != 0);
    const DT::FrameTag previous_frame{201, DT::ViewKind::main, -1};
    const auto delayed = [previous, previous_frame]
    {
        DT::recordMetricsForSession(previous, previous_frame,
            "previous_presented", {17,18,19,20,21,22,23,24});
    };
    DT::recordMetricsForSession(previous, previous_frame,
        "first_current", {1,2,3,4,5,6,7,8});
    auto first_rows = first.rows(); // Stop and drain the original session.
    auto first_metrics = events(first_rows, @"metrics");
    REQUIRE(first_metrics.size() == 1);
    CHECK([first_metrics[0][@"name"] isEqual:@"first_current"]);
    CHECK(number(first_metrics[0], @"session_id") == previous);
    const auto stopped_attempts = DT::statistics().attempted;
    delayed();
    CHECK(DT::statistics().attempted == stopped_attempts);

    Session second; second.start();
    const auto current = DT::statistics().session_id;
    REQUIRE(current != previous);
    REQUIRE(current != 0);
    const auto before = DT::statistics().attempted;
    // Model a native callback registered in the first session but delivered
    // from another thread only after the new session is already running.
    std::thread delayed_worker(delayed);
    delayed_worker.join();
    DT::recordMetricsForSession(0, {202, DT::ViewKind::ordinary_probe, 3},
        "zero_session_presented", {99});
    CHECK(DT::statistics().attempted == before);

    std::array<std::uint64_t, 8> values{31,32,33,34,35,36,37,38};
    DT::recordMetricsForSession(current, {203, DT::ViewKind::ordinary_probe, 2},
        "current_presented", values);
    values.fill(0); // The queued record owns its immutable numeric copy.
    auto rows = second.rows();
    auto metrics = events(rows, @"metrics");
    REQUIRE(metrics.size() == 1);
    CHECK([metrics[0][@"name"] isEqual:@"current_presented"]);
    CHECK(number(metrics[0], @"session_id") == current);
    CHECK(number(metrics[0], @"frame_id") == 203);
    CHECK(number(metrics[0], @"view_index") == 2);
    CHECK(([metrics[0][@"values"] isEqual:@[@31,@32,@33,@34,@35,@36,@37,@38]]));
    CHECK(number(rows.back(), @"attempted") == before + 1);
    CHECK(number(rows.back(), @"written") == 1);
}

TEST_CASE("almetal: native diagnostic completion preserves output and actual waits without timing mode",
          "[almetal][diagnostic-telemetry][diagnostic-native]")
{
    @autoreleasepool
    {
        std::string error;
        auto device = ALMetalDevice::create(&error); REQUIRE(device);
        id<MTLDevice> native_device = (__bridge id<MTLDevice>)device->nativeHandle();
        id<MTLBuffer> output = [native_device newBufferWithLength:32 options:MTLResourceStorageModeShared]; REQUIRE(output);
        // Created before arming: its wait is visible with command_id0, not an
        // invented association with whatever display frame is current later.
        auto old = device->makeCommandBuffer("unobserved old command", &error); REQUIRE(old);
        CHECK(old->diagnosticToken().session_id == 0);
        CHECK(old->diagnosticToken().command_id == 0);
        const bool prior_timing = ALMetalDevice::commandTimingEnabled();
        ALMetalDevice::setCommandTimingEnabled(false);
        const auto timing_before = ALMetalDevice::commandTiming();
        Session session; session.start();
        std::unique_ptr<ALMetalCommandBuffer> command;
        {
            ALMetalDiagnosticFrameScope frame({101,DT::ViewKind::main,-1});
            command = device->makeCommandBuffer("Alchemy native world base lighting", &error); REQUIRE(command);
            CHECK(command->diagnosticToken().session_id == DT::statistics().session_id);
            CHECK(command->diagnosticToken().command_id != 0);
            CHECK(command->diagnosticToken().frame.frame_id == 101);
            auto native = (__bridge id<MTLCommandBuffer>)command->nativeHandle();
            id<MTLBlitCommandEncoder> encoder = [native blitCommandEncoder]; REQUIRE(encoder);
            [encoder fillBuffer:output range:NSMakeRange(0,32) value:0x63]; [encoder endEncoding];
            REQUIRE(command->commit(&error));
            auto abandoned = device->makeCommandBuffer("must-not-expose-asset-identifier", &error); REQUIRE(abandoned);
        }
        {
            ALMetalDiagnosticFrameScope caller({202,DT::ViewKind::ordinary_probe,4});
            REQUIRE(command->waitUntilCompleted(&error));
            REQUIRE(old->commit(&error)); REQUIRE(old->waitUntilCompleted(&error));
        }
        awaitCompletions(1);
        for (unsigned i=0;i<32;++i) CHECK(static_cast<const unsigned char*>(output.contents)[i] == 0x63);
        auto rows = session.rows();
        auto complete = events(rows,@"command_complete"); REQUIRE(complete.size() == 1);
        CHECK(number(complete[0], @"command_id") == command->diagnosticToken().command_id);
        CHECK(number(complete[0], @"session_id") == command->diagnosticToken().session_id);
        // Session stop does not relabel an already-created command, and a
        // command created before arming remains unknown after its submission.
        CHECK_FALSE(DT::commandTokenActive(command->diagnosticToken()));
        CHECK(old->diagnosticToken().session_id == 0);
        CHECK(old->diagnosticToken().command_id == 0);
        CHECK(number(complete[0],@"frame_id") == 101);
        CHECK(number(complete[0],@"native_status") == 4);
        CHECK([complete[0][@"gpu_time_valid"] boolValue]);
        const double start = [complete[0][@"gpu_start_seconds"] doubleValue];
        const double end = [complete[0][@"gpu_end_seconds"] doubleValue];
        CHECK(start > 0); CHECK(end > start);
        CHECK(end * 1e9 <= double(number(complete[0],@"mach_ns")) + 1e6);
        auto waits = events(rows,@"command_wait_begin"); REQUIRE(waits.size() == 2);
        CHECK(number(waits[0],@"command_id") == number(complete[0],@"command_id"));
        CHECK(number(waits[0],@"frame_id") == 101);
        CHECK(number(waits[0],@"caller_frame_id") == 202);
        CHECK(number(waits[0],@"caller_view_index") == 4);
        CHECK(number(waits[1],@"command_id") == 0);
        CHECK(number(waits[1],@"frame_id") == 0);
        CHECK(events(rows,@"command_wait_end").size() == 2);
        CHECK(events(rows,@"command_abandon").size() == 1);
        CHECK(number(rows.back(),@"commands_committed") == 1);
        CHECK(number(rows.back(),@"commands_completed") == 1);
        CHECK(number(rows.back(),@"commands_abandoned") == 1);
        CHECK_FALSE(ALMetalDevice::commandTimingEnabled());
        CHECK(ALMetalDevice::commandTiming().submitted == timing_before.submitted);
        ALMetalDevice::setCommandTimingEnabled(prior_timing);
    }
}

TEST_CASE("almetal: native diagnostic completion survives wrapper retirement and gate delay",
          "[almetal][diagnostic-telemetry][diagnostic-native]")
{
    @autoreleasepool
    {
        std::string error;
        auto device = ALMetalDevice::create(&error); REQUIRE(device);
        id<MTLDevice> native_device = (__bridge id<MTLDevice>)device->nativeHandle();
        id<MTLSharedEvent> gate = [native_device newSharedEvent]; REQUIRE(gate);
        Session session; session.start();
        __weak id<MTLCommandBuffer> weak_command;
        {
            ALMetalDiagnosticFrameScope frame({77,DT::ViewKind::shadow,3});
            auto command = device->makeCommandBuffer("Alchemy direct spot-shadow slice", &error); REQUIRE(command);
            id<MTLCommandBuffer> native = (__bridge id<MTLCommandBuffer>)command->nativeHandle();
            weak_command = native;
            [native encodeWaitForEvent:gate value:1];
            // Bound a failed fixture; this is test-only GPU work, never a new
            // production synchronization primitive.
            id<MTLSharedEvent> rescue = gate;
            dispatch_after(dispatch_time(DISPATCH_TIME_NOW, 3*NSEC_PER_SEC),
                dispatch_get_global_queue(QOS_CLASS_USER_INITIATED,0), ^{ rescue.signaledValue = 1; });
            REQUIRE(command->commit(&error));
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(15));
        CHECK(DT::statistics().commands_completed == 0);
        CHECK(weak_command != nil);
        gate.signaledValue = 1;
        awaitCompletions(1);
        auto rows = session.rows();
        CHECK(events(rows,@"command_wait_begin").empty());
        CHECK(events(rows,@"command_complete").size() == 1);
        CHECK(number(events(rows,@"command_complete")[0],@"frame_id") == 77);
        CHECK(number(events(rows,@"command_complete")[0],@"view_kind") == 4);
        CHECK(number(rows.back(),@"pending_committed_at_cutoff") == 0);
        CHECK(number(rows.back(),@"commands_abandoned") == 0);
    }
}

TEST_CASE("almetal: contained diagnostic owner and settled cost observations",
          "[almetal][diagnostic-cost]")
{
    const char* directory = std::getenv("AL_METAL_DIAGNOSTIC_COST_DIRECTORY");
    if (!directory) { SUCCEED("Explicit private evidence directory enables this bounded cost observation"); return; }
    std::filesystem::create_directories(directory);
    std::ofstream raw(std::string(directory)+"/cost-iterations.jsonl", std::ios::app);
    REQUIRE(raw.good());
    std::string error;
    auto device = ALMetalDevice::create(&error); REQUIRE(device);
    id<MTLDevice> native_device = (__bridge id<MTLDevice>)device->nativeHandle();
    id<MTLBuffer> output = [native_device newBufferWithLength:4096 options:MTLResourceStorageModeShared]; REQUIRE(output);
    for (unsigned block=0;block<8;++block)
    {
        for (unsigned arm_index=0;arm_index<2;++arm_index)
        {
            const bool on = (block+arm_index)%2;
            Session session;
            if (on)
            {
                session.config.path = std::string(directory)+"/cost-native-"+std::to_string(block)+".jsonl";
                session.start();
            }
            for (unsigned iteration=0;iteration<96;++iteration)
            {
                @autoreleasepool
                {
                    const auto start = DT::machTimeNs();
                    ALMetalDiagnosticFrameScope frame({iteration+1,DT::ViewKind::main,-1});
                    auto command = device->makeCommandBuffer("Alchemy native world base lighting", &error); REQUIRE(command);
                    auto native = (__bridge id<MTLCommandBuffer>)command->nativeHandle();
                    id<MTLBlitCommandEncoder> encoder = [native blitCommandEncoder]; REQUIRE(encoder);
                    [encoder fillBuffer:output range:NSMakeRange(0,4096) value:0x71]; [encoder endEncoding];
                    REQUIRE(command->commit(&error));
                    const auto submitted = DT::machTimeNs();
                    REQUIRE(command->waitUntilCompleted(&error)); // Contained settled oracle only.
                    const auto completed = DT::machTimeNs();
                    CHECK(static_cast<const unsigned char*>(output.contents)[0] == 0x71);
                    raw << "{\"block\":" << block << ",\"arm_index\":" << arm_index
                        << ",\"on\":" << (on?"true":"false") << ",\"iteration\":" << iteration
                        << ",\"warmup\":" << (iteration<16?"true":"false")
                        << ",\"owner_wall_ns\":" << submitted-start << ",\"settled_wall_ns\":" << completed-start << "}\n";
                }
            }
            if (on)
            {
                awaitCompletions(96); DT::stop();
                const auto s = DT::statistics();
                REQUIRE(s.io_errors == 0);
                raw << "{\"event\":\"arm_footer\",\"block\":" << block << ",\"on\":true,\"attempted\":" << s.attempted
                    << ",\"written\":" << s.written << ",\"dropped_full\":" << s.dropped_full
                    << ",\"dropped_contention\":" << s.dropped_contention << "}\n";
            }
        }
    }
    raw.flush(); REQUIRE(raw.good());
}
