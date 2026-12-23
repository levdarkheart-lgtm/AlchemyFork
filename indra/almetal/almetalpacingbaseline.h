// SPDX-License-Identifier: LGPL-2.1-or-later
#pragma once
#include <array>
#include <atomic>
#include <cstdint>

// Minimal control windows flank a recording. The two epochs never reuse a
// callback slot. A late value cannot enter the other window or a freed object.
namespace ALMetalPacingBaseline
{
inline std::atomic<std::uint64_t> active{};
struct Window
{
    std::atomic<unsigned> next{};
    std::array<std::atomic<double>, 16384> times{};
};
inline Window windows[2];
inline void observe(std::uint64_t epoch, double time) noexcept
{
    if (!epoch || epoch > 2) return;
    auto& w = windows[epoch-1];
    const unsigned i = w.next.fetch_add(1, std::memory_order_relaxed);
    if (i < w.times.size()) w.times[i].store(time, std::memory_order_release);
}
}
