// SPDX-License-Identifier: LGPL-2.1-or-later
#pragma once

#include "almetaldiagnostictelemetry.h"
#include <array>
#include <atomic>
#include <cstdint>
#include <ctime>
#include <pthread.h>

// Tier 2 CPU observations. Storage is the existing bounded asynchronous
// recorder. Dynamic strings, object addresses and asset identifiers stay out.
namespace ALMetalProbeProfile
{
namespace Detail
{
inline std::atomic<std::uint64_t> next_id{1};
inline thread_local std::uint64_t top = 0;
inline std::uint64_t cpu() noexcept
{
    timespec stamp{};
    if (clock_gettime(CLOCK_THREAD_CPUTIME_ID, &stamp) || stamp.tv_sec < 0 || stamp.tv_nsec < 0)
        return 0;
    return std::uint64_t(stamp.tv_sec) * 1000000000 + std::uint64_t(stamp.tv_nsec);
}
inline std::uint64_t thread() noexcept
{
    thread_local const std::uint64_t tid = [] {
        std::uint64_t value = 0;
        pthread_threadid_np(nullptr, &value);
        return value;
    }();
    return tid;
}
}
inline std::uint64_t currentId() noexcept { return Detail::top; }

// Cheap ordered summary of selected generation and shape inputs. Equal
// fingerprints cannot establish byte equality or safe resource reuse.
inline constexpr std::uint64_t mix(std::uint64_t hash, std::uint64_t value) noexcept
{
    return (hash ^ value) * 1099511628211ULL + 0x9e3779b97f4a7c15ULL;
}

class Scope final
{
public:
    using Counters = std::array<std::uint64_t,7>;
    explicit Scope(const char* label, std::uint64_t line = __builtin_LINE()) noexcept
        : mLabel(label), mLine(line)
    {
        if (ALMetalDiagnosticTelemetry::forensicsTier() != 2) return;
        begin();
    }
private:
    void begin() noexcept
    {
        mFrame = ALMetalDiagnosticTelemetry::currentFrameTag();
        mParent = Detail::top;
        mId = Detail::top = Detail::next_id.fetch_add(1, std::memory_order_relaxed);
        mWall = ALMetalDiagnosticTelemetry::machTimeNs();
        mCpu = Detail::cpu();
    }
public:
    Scope(const Scope&) = delete;
    Scope& operator=(const Scope&) = delete;
    ~Scope() { finish(); }
    bool active() const noexcept { return mId != 0; }
    std::uint64_t id() const noexcept { return mId; }
    void command(std::uint64_t command_id) const noexcept
    {
        if (active() && command_id) metrics("cpu2_command", {command_id});
    }
    void metrics(const char* name, const Counters& v) const noexcept
    {
        if (!active()) return;
        ALMetalDiagnosticTelemetry::recordMetrics(mFrame, name,
            {mId, v[0], v[1], v[2], v[3], v[4], v[5], v[6]});
    }
    void finish() noexcept
    {
        if (!active()) return;
        const auto cpu = Detail::cpu();
        const auto wall = ALMetalDiagnosticTelemetry::machTimeNs();
        Detail::top = mParent;
        ALMetalDiagnosticTelemetry::recordMetrics(mFrame, mLabel,
            {mId, mParent, Detail::thread(), mLine, mWall, wall, mCpu, cpu});
        mId = 0;
    }
    // A chain of non-overlapping siblings in the same lexical lifetime.
    void next(const char* label, std::uint64_t line = __builtin_LINE()) noexcept
    {
        if (!active()) return;
        finish();
        mLabel = label;
        mLine = line;
        count = {};
        begin();
    }
    Counters count{};
private:
    const char* mLabel;
    std::uint64_t mLine, mId = 0, mParent = 0, mWall = 0, mCpu = 0;
    ALMetalDiagnosticTelemetry::FrameTag mFrame;
};
}
