/**
 * @file almetalframetiming.h
 * @brief Owner-thread timing for a single stream of graphical events.
 * SPDX-License-Identifier: LGPL-2.1-only
 */
#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>

// Input and storage are monotonic host seconds. Late events can be inserted
// into the retained suffix. Only its retired prefix is irreversible. No UI
// subscriber, callback or trace recording owns the session counters.
class ALMetalFrameTiming
{
public:
    static constexpr std::size_t capacity = 2048;
    static constexpr double window_seconds = 1.;
    static constexpr double unavailable = std::numeric_limits<double>::quiet_NaN();

    struct Snapshot
    {
        double fps = 0., generated_fps = 0.;
        std::size_t samples = 0, interval_samples = 0;
        bool clipped = false, intervals_valid = false, jitter_valid = false;
        bool generated_valid = false;
        double mean_interval_seconds = 0., median_interval_seconds = 0., mean_jitter_seconds = 0.;
        double frame_p95 = unavailable, frame_p99 = unavailable, frame_stddev = unavailable;
        double jitter_p95 = unavailable, jitter_p99 = unavailable, jitter_stddev = unavailable;
        double normalized_variation = unavailable, normalized_period = unavailable;
        double normalized_session = unavailable, cumulative_jitter = unavailable;
        double events_per_minute = unavailable, events_last_minute = unavailable;
        std::uint64_t events = 0;
        double latest = 0.;
        double rate() const noexcept { return intervals_valid ? fps : unavailable; }
        double meanMS() const noexcept { return intervals_valid ? 1000.*mean_interval_seconds : unavailable; }
        double medianMS() const noexcept { return intervals_valid ? 1000.*median_interval_seconds : unavailable; }
        double jitterMS() const noexcept { return jitter_valid ? 1000.*mean_jitter_seconds : unavailable; }
    };

    struct IntervalHistory
    {
        std::array<double, capacity - 1> interval_seconds{};
        std::array<double, capacity - 2> jitter_seconds{};
        std::size_t interval_samples = 0, jitter_samples = 0;
        bool clipped = false;
        void clear() noexcept { interval_samples = jitter_samples = 0; clipped = false; }
    };

    void reset() noexcept
    {
        mBegin = mSize = mEventBegin = mEventSize = 0;
        mPrefix = {};
        mLostEvent = 0.;
    }

    // A resize or stream transition breaks adjacencies, not session totals.
    void discontinuity() noexcept
    {
        while (mSize) retire();
        mPrefix.last = mPrefix.interval = 0.;
    }

    bool observe(double time, double threshold = .1, bool generated = false) noexcept
    {
        if (!std::isfinite(time) || time <= mPrefix.last) return false;
        std::size_t pos = mSize;
        while (pos && at(pos - 1).time > time) --pos;
        if (pos && at(pos - 1).time == time) return false;
        if (mSize == capacity)
        {
            if (!pos) return false;
            retire();
            --pos;
        }
        for (auto i = mSize; i > pos; --i) at(i) = at(i - 1);
        at(pos) = {time, static_cast<float>(std::isfinite(threshold) && threshold >= 0. ? threshold : .1), generated};
        ++mSize;
        return true;
    }

    double latest() const noexcept { return mSize ? at(mSize - 1).time : 0.; }

    // Cheap original-only asset sample, one per completed production interval.
    double currentRate() const noexcept
    {
        if (mSize < 2) return unavailable;
        const double end = latest();
        std::size_t first = mSize - 1;
        while (first && at(first).time > end - window_seconds) --first;
        return rate(mSize - 1 - first, end - at(first).time);
    }

    // Use real endpoints in (now - window, now], retaining a predecessor
    // for the first interval. Each window compares only its own intervals.
    Snapshot snapshot(double now, bool details = true, IntervalHistory* history = nullptr,
                      double period = 5.) noexcept
    {
        Snapshot out;
        if (history) history->clear();
        if (!std::isfinite(now) || now <= 0.) return out;
        if (!(period >= 1.) || !std::isfinite(period)) period = 5.;
        const double start = now - window_seconds;
        const double cutoff = now - period;
        // Keep two predecessors and at least five seconds for late arrivals.
        while (mSize > 2 && at(2).time <= now - std::max(period, 5.)) retire();
        while (mEventSize && mEvents[mEventBegin] <= now - 60.)
        {
            mEventBegin = (mEventBegin + 1) % mEvents.size();
            --mEventSize;
        }
        State state = mPrefix;
        std::size_t recent = mEventSize, nf = 0, nj = 0, ng = 0;
        double first = 0., first_g = 0., last_g = 0., prev = 0., prev_period = 0.;
        double jitter_sum = 0., period_sum = 0., period_jitter = 0.;
        std::array<double, capacity> frames, jitters;
        // A clipped long period does not invalidate a complete fresh rate.
        out.clipped = mPrefix.last > 0. && mPrefix.last > start;
        const bool period_clipped = mPrefix.last > 0. && mPrefix.last > cutoff;
        if (history) history->clipped = mSize == capacity;
        for (std::size_t i = 0; i < mSize; ++i)
        {
            const auto& item = at(i);
            const double time = item.time;
            if (time > now) break;
            const auto before = state.last;
            if (advance(state, item) && time > now - 60.) ++recent;
            out.latest = time;
            if (item.generated)
            {
                if (time > start && last_g > 0.)
                {
                    if (!ng) first_g = last_g;
                    ++ng;
                }
                last_g = time;
            }
            if (time > start) ++out.samples;
            if (!i) continue;
            const double dt = time - before;
            if (history)
            {
                if (i > 1) history->jitter_seconds[history->jitter_samples++] =
                    std::abs(dt - history->interval_seconds[i - 2]);
                history->interval_seconds[history->interval_samples++] = dt;
            }
            if (time > cutoff)
            {
                frames[nf++] = dt;
                period_sum += dt;
                if (nf > 1)
                {
                    jitters[nj++] = std::abs(dt - prev_period);
                    period_jitter += jitters[nj - 1];
                }
                prev_period = dt;
            }
            if (time <= start) continue;
            if (!out.interval_samples) first = before;
            else jitter_sum += std::abs(dt - prev);
            prev = dt;
            ++out.interval_samples;
        }
        if (ng && std::isfinite(rate(ng, last_g - first_g)))
        {
            out.generated_valid = true;
            out.generated_fps = rate(ng, last_g - first_g);
        }
        if (state.has_jitter && state.duration > 0.)
        {
            out.cumulative_jitter = state.jitter;
            out.normalized_session = state.jitter / state.duration;
            out.events = state.events;
            out.events_per_minute = state.events * 60. / state.duration;
            if (mLostEvent <= now - 60. || !mLostEvent) out.events_last_minute = recent;
        }
        const auto n = out.interval_samples;
        if (n && std::isfinite(rate(n, out.latest - first)))
        {
            out.fps = rate(n, out.latest - first);
            if (!details) return out;
            out.intervals_valid = true;
            out.mean_interval_seconds = (out.latest - first) / n;
            out.jitter_valid = n > 1;
            if (n > 1) out.mean_jitter_seconds = jitter_sum / (n - 1);
            // The last n period entries are the primary window. Evaluate
            // its median before sorting the period for percentiles.
            std::sort(frames.begin() + (nf - n), frames.begin() + nf);
            out.median_interval_seconds = percentile(frames.data() + nf - n, n, .5);
        }
        // Extended statistics expire independently of the one-second rate.
        if (!details || !nf || period_clipped) return out;
        if (nf != n) std::sort(frames.begin(), frames.begin() + nf);
        out.frame_p95 = percentile(frames.data(), nf, .95);
        out.frame_p99 = percentile(frames.data(), nf, .99);
        if (nj)
        {
            const double mean = period_sum / nf;
            out.frame_stddev = deviation(frames.data(), nf, mean);
            out.normalized_variation = out.frame_stddev / mean;
            out.normalized_period = period_jitter / period_sum;
            std::sort(jitters.begin(), jitters.begin() + nj);
            out.jitter_p95 = percentile(jitters.data(), nj, .95);
            out.jitter_p99 = percentile(jitters.data(), nj, .99);
            if (nj > 1) out.jitter_stddev = deviation(jitters.data(), nj, period_jitter / nj);
        }
        return out;
    }

private:
    struct Item { double time; float threshold; bool generated; };
    struct State
    {
        double last = 0., interval = 0., duration = 0., jitter = 0.;
        std::uint64_t events = 0;
        bool has_jitter = false;
    };
    static double rate(std::size_t count, double span) noexcept
    {
        if (!(span > 0.) || !count) return unavailable;
        const double value = static_cast<double>(count) / span;
        return std::isfinite(value) ? value : unavailable;
    }
    static double percentile(const double* values, std::size_t count, double fraction) noexcept
    {
        const double index = fraction * (count - 1);
        const auto i = static_cast<std::size_t>(index);
        return values[i] + (values[std::min(i + 1, count - 1)] - values[i]) * (index - i);
    }
    static double deviation(const double* values, std::size_t count, double mean) noexcept
    {
        double sum = 0.;
        for (std::size_t i = 0; i < count; ++i)
        {
            const double diff = values[i] - mean;
            sum += diff * diff;
        }
        return std::sqrt(sum / count); // Population standard deviation.
    }
    static bool advance(State& s, const Item& item) noexcept
    {
        bool event = false;
        if (s.last)
        {
            const double dt = item.time - s.last;
            s.duration += dt;
            if (s.interval)
            {
                s.has_jitter = true;
                s.jitter += std::abs(dt - s.interval);
                // The inherited event is a strict worsening, not a recovery.
                if (dt - s.interval > s.interval * item.threshold)
                {
                    ++s.events;
                    event = true;
                }
            }
            s.interval = dt;
        }
        s.last = item.time;
        return event;
    }
    void retire() noexcept
    {
        if (advance(mPrefix, at(0)))
        {
            if (mEventSize == mEvents.size())
            {
                mLostEvent = mEvents[mEventBegin];
                mEventBegin = (mEventBegin + 1) % mEvents.size();
                --mEventSize;
            }
            mEvents[(mEventBegin + mEventSize++) % mEvents.size()] = mPrefix.last;
        }
        mBegin = (mBegin + 1) % capacity;
        --mSize;
    }
    Item& at(std::size_t i) noexcept { return mItems[(mBegin + i) % capacity]; }
    const Item& at(std::size_t i) const noexcept { return mItems[(mBegin + i) % capacity]; }
    std::array<Item, capacity> mItems;
    std::array<double, 16384> mEvents;
    std::size_t mBegin = 0, mSize = 0, mEventBegin = 0, mEventSize = 0;
    State mPrefix;
    double mLostEvent = 0.;
};

// Main-loop-only clock. Keep it separate from graphical accumulators. The
// arithmetic mean of tick reciprocals would overweight short service ticks.
class ALApplicationTickRate
{
public:
    void observe(double time) noexcept
    {
        if (!std::isfinite(time) || time <= last) return;
        last = time;
        while (count > 1 && times[(first + 1) % times.size()] <= time - 1.) pop();
        if (count == times.size()) pop();
        times[(first + count++) % times.size()] = time;
    }
    double rate() const noexcept
    {
        return count > 1 ? (count - 1) / (last - times[first]) : ALMetalFrameTiming::unavailable;
    }
private:
    void pop() noexcept { first = (first + 1) % times.size(); --count; }
    std::array<double, 2048> times;
    std::size_t first = 0, count = 0;
    double last = 0.;
};
