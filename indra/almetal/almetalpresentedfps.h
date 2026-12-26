/**
 * @file almetalpresentedfps.h
 * @brief Bounded Metal callback inbox with owner-thread timing reduction.
 * SPDX-License-Identifier: LGPL-2.1-only
 */
#pragma once

#include "almetalframetiming.h"
#include <atomic>
#include <bit>

// One UI owner drains the inbox. Concurrent callbacks publish one indivisible
// payload each. The sign of a positive host timestamp tags a generated image.
// No allocation, clock query, wait, lock or statistical work in observe().
class ALMetalPresentedFPS final
{
public:
    using Snapshot = ALMetalFrameTiming::Snapshot;
    using IntervalHistory = ALMetalFrameTiming::IntervalHistory;
    static constexpr auto capacity = ALMetalFrameTiming::capacity;
    static constexpr auto window_seconds = ALMetalFrameTiming::window_seconds;

    void setEnabled(bool enable, double now) noexcept
    {
        if (!enable || !std::isfinite(now) || now <= 0.)
        {
            mEnabled.store(false, std::memory_order_relaxed);
            return;
        }
        if (enabled()) return;
        mEnabledAt = now;
        mTiming.reset();
        mEnabled.store(true, std::memory_order_relaxed);
    }

    bool enabled() const noexcept { return mEnabled.load(std::memory_order_relaxed); }
    std::uint64_t epoch() const noexcept { return mEpoch.load(std::memory_order_relaxed); }

    void discontinuity(double now) noexcept
    {
        mEpoch.fetch_add(1, std::memory_order_relaxed);
        mTiming.discontinuity();
        mEnabledAt = now;
    }

    void observe(double time, bool generated = false) noexcept
    {
        if (!enabled() || !std::isfinite(time) || time <= 0.) return;
        auto& slot = mInbox[mWriteIndex.fetch_add(1, std::memory_order_relaxed) % capacity];
        slot.store(std::bit_cast<std::uint64_t>(generated ? -time : time), std::memory_order_relaxed);
    }

    void observeInEpoch(std::uint64_t ticket, double time, bool generated) noexcept
    {
        if (ticket == epoch()) observe(time, generated);
    }

    Snapshot snapshot(double now, bool details = false, IntervalHistory* history = nullptr,
                      double period = 5., double threshold = .1) noexcept
    {
        if (history) history->clear();
        if (!enabled() || !std::isfinite(now) || now <= mEnabledAt) return {};
        // Racing stores are consumed now or next refresh. Late callbacks can
        // repair retained adjacencies, including across a refresh boundary.
        for (auto& slot : mInbox)
        {
            if (!slot.load(std::memory_order_relaxed)) continue;
            const double value = std::bit_cast<double>(slot.exchange(0, std::memory_order_relaxed));
            if (std::abs(value) > mEnabledAt)
                mTiming.observe(std::abs(value), threshold, value < 0.);
        }
        auto out = mTiming.snapshot(now, details, history, period);
        out.clipped |= out.samples == capacity;
        if (!details) out.interval_samples = 0;
        return out;
    }

private:
    static_assert(std::atomic<std::uint64_t>::is_always_lock_free);
    ALMetalFrameTiming mTiming;
    std::array<std::atomic<std::uint64_t>, capacity> mInbox{};
    std::atomic<std::uint64_t> mWriteIndex{0}, mEpoch{1};
    std::atomic<bool> mEnabled{false};
    double mEnabledAt = 0.;
};
