/**
 * @file alpreparedtexturecache.h
 * @brief Bounded derived pixels; encoded inputs and ordinary decoding stay authoritative.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

namespace ALPreparedTextureCache
{
inline constexpr std::uint64_t MaxEntryPayloadBytes = 64ULL * 1024 * 1024;
inline constexpr std::uint64_t MaxQueuedBytes = 64ULL * 1024 * 1024;
inline constexpr std::uint64_t MaxTransientBytes = 256ULL * 1024 * 1024;
inline constexpr std::uint64_t DefaultBudgetBytes = 4ULL * 1024 * 1024 * 1024;
inline constexpr std::uint64_t MaxBudgetBytes = 8ULL * 1024 * 1024 * 1024;
inline constexpr std::uint64_t MaxEntries = 16384;
inline constexpr std::uint64_t MaxPendingWrites = 256;

struct Geometry
{
    std::uint32_t width = 0;
    std::uint32_t height = 0;
    std::uint8_t components = 0;
    std::uint8_t discard = 0;
};

struct Key
{
    std::array<std::uint8_t, 32> bytes{};
    friend bool operator==(const Key& a, const Key& b) noexcept { return a.bytes == b.bytes; }
    friend bool operator!=(const Key& a, const Key& b) noexcept { return !(a == b); }
};

struct Stats
{
    bool enabled = false;
    bool ready = false;
    bool purgePending = false;
    std::uint64_t hits = 0, misses = 0, writes = 0, errors = 0, rejected = 0;
    std::uint64_t duplicates = 0, evictions = 0, entries = 0, purges = 0;
    // Resident includes unlinked files until their pinned read leases retire.
    std::uint64_t residentBytes = 0, reservedBytes = 0;
    // Queued includes a store's reservation before its raw copy and the active writer.
    std::uint64_t queuedBytes = 0, transientBytes = 0;
    // Indexed full read spans and published complete write spans; not syscall or physical I/O totals.
    std::uint64_t readBytes = 0, writeBytes = 0;
    std::uint64_t activeReads = 0, activeWrites = 0, copyingWrites = 0;
    std::uint64_t pendingWrites = 0, activeJobs = 0;
    std::uint64_t budgetBytes = 0;
    std::uint64_t maxEntryPayloadBytes = MaxEntryPayloadBytes;
    std::uint64_t maxQueuedBytes = MaxQueuedBytes;
    std::uint64_t maxPendingWrites = MaxPendingWrites;
    std::uint64_t maxTransientBytes = MaxTransientBytes;
};

// Memory/thread setup only; directory creation, scan and locking run on the owner.
void configure(const std::string& directory,
               std::uint64_t budgetBytes = DefaultBudgetBytes,
               bool purgeOnStart = false) noexcept;
// Worker-only migration utility: purge a different derived directory without replacing this owner.
bool purgeDirectory(const std::string& directory) noexcept;
// User-requested clear only: pause access/cancel queued stores immediately; unlink on owner.
void requestPurge() noexcept;
// Reject new work, cancel queued writes, settle active stores/reads and join the owner.
Stats shutdown() noexcept;
// Blocking snapshot for workers/tests. Main-frame telemetry must use trySnapshot.
Stats snapshot() noexcept;
// Returns false without modifying output if the owner metadata lock is busy.
bool trySnapshot(Stats& output) noexcept;

class AccessScope final
{
public:
    explicit AccessScope(bool allowed) noexcept;
    ~AccessScope() noexcept;
    AccessScope(const AccessScope&) = delete;
    AccessScope& operator=(const AccessScope&) = delete;
private:
    bool mPrevious;
};

// False unless this thread's scope allows access and the configured owner is ready.
bool permitted() noexcept;
// SHA256 of exact complete encoded bytes, codec identity, geometry/discard and transform version.
// Invalid/ineligible/disabled inputs return nullopt without filesystem access.
std::optional<Key> makeKey(const std::uint8_t* encoded, std::size_t encodedSize,
                          std::string_view codecIdentity, Geometry geometry) noexcept;
// Worker calls only. Failure leaves the caller's raw buffer entirely unchanged.
bool load(Key key, Geometry geometry, std::uint8_t* compactBottomUpRaw,
          std::size_t rawSize) noexcept;
// Reserves bounded queue/memory before copying. Skips rather than waits if full.
void store(Key key, Geometry geometry, const std::uint8_t* compactBottomUpRaw,
           std::size_t rawSize) noexcept;
}
