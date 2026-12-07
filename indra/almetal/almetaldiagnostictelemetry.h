/**
 * @file almetaldiagnostictelemetry.h
 * @brief Opt-in, bounded asynchronous command/frame diagnostics; no GPU waits.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#pragma once

#include <array>
#include <cstdint>
#include <string>

namespace ALMetalDiagnosticTelemetry
{
// Frame IDs are actual display gFrameCount values only when an owner explicitly
// scopes them. A worker must copy this value explicitly; zero means unknown.
enum class ViewKind : std::uint32_t
{
    unknown = 0, main = 1, hero = 2, ordinary_probe = 3, shadow = 4, upload = 5,
};

struct FrameTag
{
    std::uint64_t frame_id = 0;
    ViewKind view_kind = ViewKind::unknown;
    std::int32_t view_index = -1;
};

enum class FrameOutcome : std::uint32_t
{
    completed = 0, incomplete = 1, exception = 2,
};

struct FrameRecord
{
    std::uint64_t iteration_id = 0;
    std::uint64_t begin_display_frame = 0, end_display_frame = 0;
    std::uint64_t start_mach_ns = 0, end_mach_ns = 0;
    std::uint32_t begin_startup_state = 0, end_startup_state = 0;
    std::uint64_t begin_flags = 0, end_flags = 0;
    std::uint32_t drawable_width = 0, drawable_height = 0;
    std::int32_t quality = 0;
    std::uint32_t begin_teleport_state = 0, end_teleport_state = 0;
    FrameOutcome outcome = FrameOutcome::completed;
    bool native_exact = false;
};

enum class Profile : std::uint32_t
{
    full = 0,
    // Retain every command/wait/marker boundary while excluding outer-loop
    // frame rows and general metrics before queue admission. Metrics retained:
    // display_link_callback/missed/presented, quiet_policy_config/stability,
    // scene_resources, quiet_scene_started, quiet_capture_trigger/windows.
    // This profile does not provide whole-app iteration or CPU-span coverage.
    command_timeline = 1,
};

struct Config
{
    std::string path; // Local new file only; existing files fail closed.
    std::string source_sha;
    std::string build_id;
    double max_duration_seconds = 600.0;
    std::uint64_t max_bytes = 64u * 1024u * 1024u;
    std::uint32_t ring_records = 8192;
    std::uint32_t writer_interval_ms = 20;
    Profile profile = Profile::full;
};

struct Statistics
{
    std::uint64_t session_id = 0, attempted = 0, queued = 0, written = 0;
    std::uint64_t dropped_full = 0, dropped_contention = 0, dropped_budget = 0;
    // Intentional pre-queue profile exclusions, separate from lost records.
    std::uint64_t filtered_frames = 0, filtered_metrics = 0;
    std::uint64_t names_truncated = 0, command_labels_other = 0;
    std::uint64_t commands_created = 0, commands_committed = 0;
    std::uint64_t commands_completed = 0, commands_abandoned = 0;
    std::uint64_t bytes_written = 0, io_errors = 0;
    bool enabled = false;
};

// Configure only at owner startup/shutdown. No environment lookup occurs here
// or on any frame/command path. stop joins the CPU writer, never the GPU; late
// native callbacks are ignored by session identity. Pending counts at cutoff
// remain pending and are not manufactured as completed.
bool start(const Config& config, std::string* error = nullptr) noexcept;
void stop() noexcept;
bool enabled() noexcept;
Statistics statistics() noexcept;

// Nanoseconds from system mach_absolute_time, also the documented GPUStartTime
// / GPUEndTime clock domain. Header brackets a Unix UTC calibration read.
std::uint64_t machTimeNs() noexcept;
// Explicit low-frequency owner sampling only: NSProcessInfo thermalState,
// 0 nominal / 1 fair / 2 serious / 3 critical, -1 if unavailable.
std::int32_t systemThermalState() noexcept;
FrameTag currentFrameTag() noexcept;
void recordFrame(const FrameRecord& frame) noexcept;
// Names must be program-authored static labels, never asset/location/account
// names, UUIDs, native pointers or user strings. Values have owner-documented
// units; no implicit conversion to physical allocation or GPU-busy time.
// display_link_presented/missed values[7] is the producing command_id in this
// record's session, or zero when command creation was not observed in it. The
// metric's frame tag denotes composition, not the retained source-world age.
void recordMetrics(FrameTag frame, const char* static_name,
                   const std::array<std::uint64_t, 8>& values) noexcept;
// Delayed native callbacks carry the session captured when their work was
// registered. Zero, stopped or superseded sessions are ignored; an old callback
// cannot write into a restarted session. Values are copied before returning.
void recordMetricsForSession(std::uint64_t expected_session, FrameTag frame,
                             const char* static_name,
                             const std::array<std::uint64_t, 8>& values) noexcept;
void recordMarker(const char* static_name, FrameTag frame,
                  std::uint64_t reason = 0) noexcept;

// Device integration only. Tokens contain no native/asset pointers and do not
// own a Metal object. Event timestamps are CPU observation boundaries; GPU
// execution timestamps are supplied only by an actual native completion.
struct CommandToken
{
    std::uint64_t session_id = 0, command_id = 0;
    FrameTag frame;
};
CommandToken commandCreateBegin(const char* label) noexcept;
bool commandTokenActive(CommandToken token) noexcept;
void commandCreateEnd(CommandToken token, bool created) noexcept;
void commandCommitBegin(CommandToken token) noexcept;
void commandCommitEnd(CommandToken token) noexcept;
void commandCompleted(CommandToken token, std::uint32_t native_status,
                      double gpu_start_seconds, double gpu_end_seconds,
                      std::int64_t native_error_code = 0) noexcept;
void commandAbandoned(CommandToken token) noexcept;
// Observe only an already-requested wrapper wait. A zero token denotes a
// command created outside this session; caller scope is still recorded.
void commandWaitBegin(CommandToken token) noexcept;
void commandWaitEnd(CommandToken token, std::uint32_t native_status) noexcept;
}

class ALMetalDiagnosticFrameScope final
{
public:
    explicit ALMetalDiagnosticFrameScope(ALMetalDiagnosticTelemetry::FrameTag frame) noexcept;
    ~ALMetalDiagnosticFrameScope();
    ALMetalDiagnosticFrameScope(const ALMetalDiagnosticFrameScope&) = delete;
    ALMetalDiagnosticFrameScope& operator=(const ALMetalDiagnosticFrameScope&) = delete;
private:
    ALMetalDiagnosticTelemetry::FrameTag mPrevious;
    bool mEnabled = false;
};
