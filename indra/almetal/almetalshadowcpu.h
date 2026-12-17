/**
 * @file almetalshadowcpu.h
 * @brief Fixed owner-thread accounting for one six-view shadow invocation.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#pragma once

#include "almetaldiagnostictelemetry.h"
#include <array>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>

namespace ALMetalShadowCPU
{
inline constexpr std::size_t view_count = 6;
inline constexpr std::size_t invocation_capacity = 4;
using Token = std::uint64_t; // Zero means no accounting; never a rendering decision.

constexpr std::optional<std::size_t> viewIndex(bool directional, std::uint32_t map) noexcept
{
    if (directional) return map < 4 ? std::optional<std::size_t>(map) : std::nullopt;
    return map < 2 ? std::optional<std::size_t>(4 + map) : std::nullopt;
}

struct Timing
{
    std::uint64_t wall_ns = 0, cpu_ns = 0;
    // False means unknown/not observed, including a failed thread-clock read.
    // The owner supplies checked differences; zero alone does not prove a read.
    bool cpu_valid = false;
};

enum Flag : std::uint32_t
{
    observed = 1u << 0, retained = 1u << 1, clear_only = 1u << 2,
    serial = 1u << 3, worker = 1u << 4, encoded = 1u << 5,
    submitted = 1u << 6, failed = 1u << 7, canceled = 1u << 8
};

struct View
{
    Timing cull, capture, serial_encode, owner_finalize, worker_encode, join_wait;
    std::uint64_t logical_batches = 0, native_batches = 0;
    std::uint32_t flags = 0;
    // Owner-defined overlap classification, distinct from success/cancellation.
    std::uint32_t overlap_denial = 0;
    // Snapshot once at this view's admission boundary, only when diagnostics
    // owns this record. These are CPU policy operands, never scheduling input.
    std::uint32_t pending_at_admission = 0, free_slots_at_admission = 0;
    // Raw ALMetalShadowViewTask::Decline after an actual start attempt.
    // UINT32_MAX means no task attempt, distinct from successful Decline::none.
    std::uint32_t task_decline = std::numeric_limits<std::uint32_t>::max();
    // Captured packet capacity including its CPU-only owner, excluding the
    // task's private job metadata and independently owned GPU resources.
    std::uint64_t packet_bytes = 0;
};

struct Record
{
    ALMetalDiagnosticTelemetry::FrameTag frame;
    Timing union_cull, owner;
    std::array<View, view_count> views{};
    bool overlap_requested = false; // Owner snapshots the setting when this record begins.
    bool canceled = false;
};

struct Statistics
{
    std::uint64_t begun = 0, finished = 0, flushed = 0;
    std::uint64_t capacity_declines = 0, duplicate_declines = 0;
    std::uint64_t invalid_key_declines = 0, exhausted_declines = 0;
};

// One submission owner only. Workers return their measurements to that owner;
// neither a worker nor a native completion callback accesses these slots.
// No clocks, allocations, output, resource leases or application policy here.
class Accounting final
{
public:
    Accounting() = default;
    Accounting(const Accounting&) = delete;
    Accounting& operator=(const Accounting&) = delete;
    Token begin(bool enabled, const void* key, ALMetalDiagnosticTelemetry::FrameTag frame) noexcept
    {
        if (!enabled) return 0; // Do not reset a record or touch counters when off.
        if (!key) { ++mStats.invalid_key_declines; return 0; }
        for (const auto& slot : mSlots)
            if (slot.key == key) { ++mStats.duplicate_declines; return 0; }
        if (!mNextToken) { ++mStats.exhausted_declines; return 0; }
        for (auto& slot : mSlots)
            if (!slot.serial)
            {
                slot.record = {};
                slot.record.frame = frame;
                slot.key = key;
                slot.serial = mNextToken;
                mNextToken = mNextToken == std::numeric_limits<Token>::max() ? 0 : mNextToken + 1;
                slot.finished = false;
                ++mStats.begun;
                return slot.serial;
            }
        ++mStats.capacity_declines;
        return 0;
    }

    Token token(const void* key) const noexcept
    {
        if (key)
            for (const auto& slot : mSlots)
                if (slot.key == key && !slot.finished) return slot.serial;
        return 0;
    }

    // Borrow only until finish/flush. Carry the token, not this pointer, across
    // another view or a deferred join; even the same key address may be reused.
    Record* find(Token token) noexcept
    {
        auto* slot = lookup(token);
        return slot && !slot->finished ? &slot->record : nullptr;
    }
    Record* find(const void* key, Token token) noexcept
    {
        auto* slot = lookup(token);
        return slot && slot->key == key && !slot->finished ? &slot->record : nullptr;
    }

    bool finish(Token token, bool was_canceled = false) noexcept
    {
        auto* slot = lookup(token);
        if (!slot || slot->finished) return false;
        slot->record.canceled = slot->record.canceled || was_canceled;
        slot->finished = true;
        ++mStats.finished;
        return true;
    }

    // Copy once for the owner's emission, then release only this slot. A late
    // callback with an old token cannot modify or flush its replacement.
    bool flush(Token token, Record& output) noexcept
    {
        auto* slot = lookup(token);
        if (!slot || !slot->finished) return false;
        output = slot->record;
        slot->key = nullptr;
        slot->serial = 0;
        slot->finished = false;
        ++mStats.flushed;
        return true;
    }

    Statistics stats() const noexcept { return mStats; }

private:
    struct Slot
    {
        Record record;
        const void* key = nullptr; // Internal scope identity; never in Record/output.
        Token serial = 0;
        bool finished = false;
    };
    Slot* lookup(Token token) noexcept
    {
        if (token)
            for (auto& slot : mSlots)
                if (slot.serial == token) return &slot;
        return nullptr;
    }
    std::array<Slot, invocation_capacity> mSlots{};
    Token mNextToken = 1;
    Statistics mStats;
};
}
