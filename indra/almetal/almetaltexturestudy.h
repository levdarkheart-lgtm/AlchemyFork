// SPDX-License-Identifier: LGPL-2.1-or-later
#pragma once
#include "almetalresourceplan.h"
#include <algorithm>
#include <array>
#include <cstdio>
#include <limits>

// The policy has no native dependencies. All history belongs to one Plan and
// one learning epoch. The only strong leases are the final prefix's owners.
namespace ALMetalResourcePlanning
{
namespace TexturePolicy
{
using N = std::uint64_t;
inline constexpr N second = 1'000'000'000, budget = 2ull << 30;
inline constexpr unsigned members = 2048, candidates = 32768, histories = 65536;
struct Rank
{
    N identity, bytes;
    unsigned returns, slot;
    bool operator<(const Rank& rhs) const noexcept
    {
        if (returns != rhs.returns) return returns > rhs.returns;
        if (bytes != rhs.bytes) return bytes > rhs.bytes;
        return identity < rhs.identity;
    }
};
struct Prefix
{
    N bytes = 0;
    unsigned count = 0;
    bool take(N size, N cap = budget, unsigned limit = members) noexcept
    {
        if (!size || count >= limit || bytes > cap || size > cap - bytes) return false;
        ++count;
        bytes += size;
        return true;
    }
};
struct History
{
    N generation = 0, last = 0, main = 0;
    unsigned returns = 0;
    bool rejected = false, selected = false;
    bool observe(N gen, N stamp, bool shader_read, bool irradiance, bool training) noexcept
    {
        const bool returning = last && stamp > last && stamp-last > second;
        if (!generation) generation = gen;
        if (!gen || gen != generation || !shader_read || stamp < last) rejected = true;
        last = stamp;
        if (training && !rejected && returning && irradiance && returns < std::numeric_limits<unsigned>::max())
            ++returns;
        return returning;
    }
};
enum Failure : unsigned { ok, overflow, write, rollover, withdrawn, device, memory,
    cancelled, scene, setup, gpu, empty, unsupported, attachment, timeout, lost, shutdown };
}
struct TextureSet
{
    std::atomic<unsigned> readers{};
    virtual ~TextureSet() = default;
    virtual bool attach(void* command) noexcept = 0;
};
struct TextureUse
{
    std::uint64_t stamp = 0, frame = 0, epoch = 0;
    bool main = false;
    std::uint64_t images = 0, bytes = 0, old = 0, selected = 0, selectedBytes = 0, selectedOld = 0, recentMain = 0;
    TextureSet* set = nullptr; // command owns this reader through retirement
};
struct TextureStudy
{
    using N = TexturePolicy::N;
    struct Record
    {
        TexturePolicy::History history;
        std::weak_ptr<Allocation> allocation;
    };
    struct Lease
    {
        std::shared_ptr<const void> owner;
        const void* native = nullptr;
    };
    explicit TextureStudy(const void* device) : device(device) {}
    const void* const device;
    unsigned epoch = 0;
    std::atomic<unsigned> failure{};
    void invalidate(unsigned reason) noexcept
    {
        unsigned expected = 0;
        failure.compare_exchange_strong(expected, reason);
    }
    // Entries never move. Observation and revalidation use the registry lock.
    // The setup owner sorts only a frozen copy of scalar keys.
    bool learning = true;
    unsigned observed = 0, ranked = 0, rejected = 0, eligible = 0;
    std::array<Record,TexturePolicy::histories> records{};
    std::array<TexturePolicy::Rank,TexturePolicy::candidates> ranking{};
    std::array<Lease,TexturePolicy::members> leases{};
    TexturePolicy::Prefix selection;
    std::shared_ptr<TextureSet> published;
    bool start(Plan&, const std::shared_ptr<TextureStudy>&) noexcept;
    void freeze(Plan&) noexcept;
    void select(Plan&, bool retain, std::FILE* report) noexcept;
    bool publish(Plan&, const std::shared_ptr<TextureSet>&) noexcept;
    void stop(Plan&, bool release) noexcept;
    void changed(Allocation&, unsigned reason) noexcept;
    void observe(Command&) noexcept;
};
static_assert(sizeof(TextureStudy) < (8u << 20));
}
