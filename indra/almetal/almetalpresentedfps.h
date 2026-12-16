/**
 * @file almetalpresentedfps.h
 * @brief Bounded native-presentation FPS sampling; no rendering or pacing policy.
 * SPDX-License-Identifier: LGPL-2.1-only
 */
#pragma once

#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <limits>

/**
 * One owner calls setEnabled()/snapshot(); native callbacks may call observe()
 * concurrently. All times use the same native host clock, in seconds.
 *
 * The native owner supplies exactly one observation per presented drawable.
 * Equal timestamps are distinct presentations, including separate R/G drawables;
 * this helper neither infers unique pixels nor deduplicates source-world IDs.
 *
 * observe() uses no allocation, lock, retry loop, dispatch or clock query. Its
 * single-atomic timestamp payload cannot tear between concurrent callbacks.
 * A snapshot racing a callback may include that observation on the next sample.
 */
class ALMetalPresentedFPS final
{
public:
    static constexpr std::size_t capacity = 1024;
    static constexpr double window_seconds = 1.;

    struct Snapshot
    {
        double fps = 0.;
        std::size_t samples = 0;
        bool clipped = false;
        std::size_t interval_samples = 0;
        bool intervals_valid = false;
        bool jitter_valid = false;
        double mean_interval_seconds = 0.;
        double median_interval_seconds = 0.;
        double mean_jitter_seconds = 0.;
    };

    // Optional caller-owned plot history. Only the counted prefixes are valid;
    // calls reset counts/clipped, without clearing or allocating either array.
    // Entries are chronological retained adjacencies after enable, in seconds.
    // Unlike the summary, history includes endpoints older than the 1s window.
    struct IntervalHistory
    {
        std::array<double, capacity - 1> interval_seconds{};
        std::array<double, capacity - 2> jitter_seconds{};
        std::size_t interval_samples = 0;
        std::size_t jitter_samples = 0;
        bool clipped = false;
    };

    ALMetalPresentedFPS() noexcept
    {
        for (auto& timestamp : mTimestamps) timestamp.store(0, std::memory_order_relaxed);
    }

    ALMetalPresentedFPS(const ALMetalPresentedFPS&) = delete;
    ALMetalPresentedFPS& operator=(const ALMetalPresentedFPS&) = delete;

    // UI owner only. Repeated enable calls preserve the original sampling epoch.
    // Invalid enable clocks leave sampling disabled. The producer index is never
    // reset: an older callback cannot race a reset and reuse its reserved slot.
    void setEnabled(bool enabled, double now) noexcept
    {
        if (!enabled || !std::isfinite(now) || now <= 0.)
        {
            mEnabled.store(false, std::memory_order_relaxed);
            return;
        }
        if (mEnabled.load(std::memory_order_relaxed)) return;
        mEnabledAt = now;
        mEnabled.store(true, std::memory_order_relaxed);
    }

    bool enabled() const noexcept { return mEnabled.load(std::memory_order_relaxed); }

    void observe(double presented_time) noexcept
    {
        if (!mEnabled.load(std::memory_order_relaxed) ||
            !std::isfinite(presented_time) || presented_time <= 0.) return;
        std::uint64_t bits;
        std::memcpy(&bits, &presented_time, sizeof(bits));
        const auto position = mWriteIndex.fetch_add(1, std::memory_order_relaxed);
        mTimestamps[position & (capacity - 1)].store(bits, std::memory_order_relaxed);
    }

    // UI owner only. Count native timestamps in (max(enable, now-1s), now].
    // During the first second, use actual time since enable as the denominator.
    // No observations (including a stall) produce zero; there is no loop-FPS
    // fallback. Future, stale, invalid and pre-enable timestamps are excluded.
    // Only requested interval summaries/history sort fixed storage. A null
    // history pointer performs no history copying. The default FPS-only path
    // remains a single linear scan with no timestamp/interval array or sort.
    Snapshot snapshot(double now, bool include_intervals = false,
        IntervalHistory* history = nullptr) const noexcept
    {
        if (history)
        {
            history->interval_samples = 0;
            history->jitter_samples = 0;
            history->clipped = false;
        }
        if (include_intervals || history) return snapshotWithIntervals(now, include_intervals, history);
        Snapshot result;
        if (!mEnabled.load(std::memory_order_relaxed) ||
            !std::isfinite(now) || now <= mEnabledAt) return result;

        const double start = std::max(mEnabledAt, now - window_seconds);
        double oldest = now;
        for (const auto& timestamp : mTimestamps)
        {
            const auto bits = timestamp.load(std::memory_order_relaxed);
            double time;
            std::memcpy(&time, &bits, sizeof(time));
            if (std::isfinite(time) && time > start && time <= now)
            {
                ++result.samples;
                oldest = std::min(oldest, time);
            }
        }
        finishFPS(result, now, oldest);
        return result;
    }

private:
    void finishFPS(Snapshot& result, double now, double oldest) const noexcept
    {
        result.fps = std::min(static_cast<double>(result.samples) /
            std::min(window_seconds, now - mEnabledAt), std::numeric_limits<double>::max());

        // Full fresh storage indicates retained-window capacity pressure. Use
        // its observed timestamp span rather than impose a 1024 FPS ceiling.
        // This is a bounded UI estimate, not a lossless recorder: rare delayed
        // stores/out-of-order overwrites can conceal pressure when fewer than
        // 1024 retained timestamps are fresh. Never extrapolate expired samples.
        result.clipped = result.samples == capacity;
        if (result.clipped)
        {
            const double span = now - oldest;
            if (span > 0.)
            {
                const double estimate = static_cast<double>(result.samples - 1) / span;
                if (std::isfinite(estimate)) result.fps = estimate;
            }
        }
    }

    // Completed intervals are adjacent retained native timestamps AFTER enable,
    // selected by their endpoint in (max(enable, now-1s), now]. A retained
    // predecessor at/before the window start is allowed; it is never fabricated
    // from enable/now. Thus a fresh endpoint can report a completed long gap.
    // Jitter is mean absolute delta between successive selected intervals.
    // Equal timestamps remain separate events and produce zero intervals.
    //
    // These are statistics of retained adjacencies, not lossless history. Ring
    // overwrite can remove the first predecessor or intermediate late events;
    // clipped flags full fresh storage, not proof of complete callback coverage.
    // A racing callback may be included on the next sample, as with FPS alone.
    Snapshot snapshotWithIntervals(double now, bool include_intervals,
        IntervalHistory* history) const noexcept
    {
        Snapshot result;
        if (!mEnabled.load(std::memory_order_relaxed) ||
            !std::isfinite(now) || now <= mEnabledAt) return result;

        std::array<double, capacity> timestamps;
        std::size_t count = 0;
        for (const auto& timestamp : mTimestamps)
        {
            const auto bits = timestamp.load(std::memory_order_relaxed);
            double time;
            std::memcpy(&time, &bits, sizeof(time));
            if (std::isfinite(time) && time > mEnabledAt && time <= now)
                timestamps[count++] = time;
        }
        std::sort(timestamps.begin(), timestamps.begin() + count);
        const double start = std::max(mEnabledAt, now - window_seconds);
        const auto first = std::upper_bound(timestamps.begin(), timestamps.begin() + count, start);
        result.samples = static_cast<std::size_t>(timestamps.begin() + count - first);
        finishFPS(result, now, result.samples ? *first : now);
        // Full retained storage indicates a possibly clipped history prefix,
        // including old plot entries. It is not a complete-history certificate.
        if (history) history->clipped = count == capacity;

        std::array<double, capacity - 1> intervals;
        double previous_interval = 0.;
        for (std::size_t index = 1; index < count; ++index)
        {
            const double interval = timestamps[index] - timestamps[index - 1];
            if (history)
            {
                if (history->interval_samples)
                    history->jitter_seconds[history->jitter_samples++] =
                        std::abs(interval - history->interval_seconds[history->interval_samples - 1]);
                history->interval_seconds[history->interval_samples++] = interval;
            }
            if (!include_intervals || timestamps[index] <= start) continue;
            intervals[result.interval_samples++] = interval;
            result.mean_interval_seconds += (interval - result.mean_interval_seconds) /
                static_cast<double>(result.interval_samples);
            if (result.interval_samples > 1)
                result.mean_jitter_seconds += (std::abs(interval - previous_interval) - result.mean_jitter_seconds) /
                    static_cast<double>(result.interval_samples - 1);
            previous_interval = interval;
        }
        if (result.interval_samples == 0) return result;

        result.intervals_valid = true;
        result.jitter_valid = result.interval_samples > 1;
        std::sort(intervals.begin(), intervals.begin() + result.interval_samples);
        const auto middle = result.interval_samples / 2;
        result.median_interval_seconds = result.interval_samples & 1
            ? intervals[middle]
            : intervals[middle - 1] * .5 + intervals[middle] * .5;
        return result;
    }

    static_assert(sizeof(double) == sizeof(std::uint64_t), "Native timestamps require 64-bit doubles");
    static_assert(std::atomic<std::uint64_t>::is_always_lock_free,
        "Presentation callbacks require lock-free 64-bit atomics");
    static_assert((capacity & (capacity - 1)) == 0, "Timestamp capacity must be a power of two");
    std::array<std::atomic<std::uint64_t>, capacity> mTimestamps;
    std::atomic<std::uint64_t> mWriteIndex{0};
    std::atomic<bool> mEnabled{false};
    double mEnabledAt = 0.;
};
