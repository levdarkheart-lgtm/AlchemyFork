/**
 * @file alpointerset.h
 * @brief Non-owning pointer identities for short-lived capture leases.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#pragma once

#include <cassert>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <utility>
#include <vector>

// Membership only: callers retain the actual immutable owners separately.
// Storage is contiguous and grows geometrically; no node allocates per entry.
class ALPointerSet final
{
public:
    static constexpr std::size_t npos = std::numeric_limits<std::size_t>::max();
    ALPointerSet() = default;
    ALPointerSet(const ALPointerSet&) = default;
    ALPointerSet& operator=(const ALPointerSet&) = default;
    ALPointerSet(ALPointerSet&& other) noexcept
        : mTable(std::move(other.mTable)), mCount(std::exchange(other.mCount, 0))
    { other.mTable.clear(); }
    ALPointerSet& operator=(ALPointerSet&& other) noexcept
    {
        if (this != &other)
        {
            mTable = std::move(other.mTable);
            mCount = std::exchange(other.mCount, 0);
            other.mTable.clear();
        }
        return *this;
    }

    // Null is not a resource identity. Duplicates never grow storage. The
    // successful position is valid for immediate rollback, until any insert.
    std::pair<std::size_t, bool> insert(const void* value)
    {
        if (!value) return {npos, false};
        if (!mTable.empty())
        {
            const auto at = find(mTable, value);
            if (mTable[at]) return {at, false};
            if (mCount < mTable.size() / 2)
            {
                mTable[at] = value;
                ++mCount;
                return {at, true};
            }
        }
        grow();
        const auto at = find(mTable, value);
        mTable[at] = value;
        ++mCount;
        return {at, true};
    }

    // Only the latest successful insertion, with NO intervening insertion,
    // may roll back. No pre-existing probe chain can cross its formerly empty
    // slot. This is intentionally not an arbitrary erase operation.
    void eraseLatest(std::size_t at) noexcept
    {
        assert(at < mTable.size() && mTable[at] && mCount);
        mTable[at] = nullptr;
        --mCount;
    }
    std::size_t size() const noexcept { return mCount; }

private:
    static std::size_t find(const std::vector<const void*>& table, const void* value) noexcept
    {
        const auto mask = table.size() - 1;
        auto at = static_cast<std::size_t>((static_cast<std::uint64_t>(
            reinterpret_cast<std::uintptr_t>(value) >> 4) * 0x9e3779b97f4a7c15ull) >> 32) & mask;
        while (table[at] && table[at] != value) at = (at + 1) & mask;
        return at;
    }
    void grow()
    {
        if (mTable.size() > mTable.max_size() / 2)
            throw std::length_error("Capture pointer identity set is too large");
        std::vector<const void*> next(mTable.empty() ? 64 : mTable.size() * 2);
        for (const auto* value : mTable) if (value) next[find(next, value)] = value;
        mTable.swap(next);
    }
    std::vector<const void*> mTable;
    std::size_t mCount = 0;
};
