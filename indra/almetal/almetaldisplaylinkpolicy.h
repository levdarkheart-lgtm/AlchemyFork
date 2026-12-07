/**
 * @file almetaldisplaylinkpolicy.h
 * @brief Bounded, generation-qualified display demand with explicit clock input.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#pragma once

#include <cmath>
#include <cstdint>
#include <limits>
#include <optional>

// One serialized surface owner. This policy owns no drawable, Metal command,
// simulation state or timer. The caller releases its previous pending drawable
// when offer() replaces that demand, and clears it on a successful invalidate().
// A taken demand belongs to its frame; a later callback cannot replace it.
class ALMetalDisplayLinkPolicy final
{
public:
    struct Update
    {
        std::uint64_t generation = 0;
        std::uint64_t request = 0;
        // Seconds in the same monotonic timebase as the explicit now argument.
        // target_timestamp is the deadline to call ordinary drawable.present(),
        // not GPU completion. The presentation target is observation only.
        double target_timestamp = 0.;
        double target_presentation_timestamp = 0.;
    };

    struct Stats
    {
        std::uint64_t accepted = 0;
        std::uint64_t superseded = 0;
        std::uint64_t taken = 0;
        std::uint64_t expired = 0;
        std::uint64_t stale = 0;
        std::uint64_t malformed = 0;
        std::uint64_t canceled = 0;
    };

    explicit ALMetalDisplayLinkPolicy(std::uint64_t generation = 1) noexcept
    : mGeneration(generation)
    {}

    bool offer(const Update& update, double now) noexcept
    {
        if (!validTiming(update, now) || update.generation == 0 || update.request == 0)
        {
            increment(mStats.malformed);
            return false;
        }
        if (update.generation != mGeneration || update.request <= mLastRequest)
        {
            increment(mStats.stale);
            return false;
        }

        // Consume callback identity even if its deadline was missed. Replaying
        // that callback with revised timing cannot make it a new request.
        mLastRequest = update.request;
        if (now >= update.target_timestamp)
        {
            increment(mStats.expired);
            return false;
        }
        expirePending(now);
        if (mPending)
        {
            increment(mStats.superseded);
        }
        mPending = update;
        increment(mStats.accepted);
        return true;
    }

    std::optional<Update> take(double now) noexcept
    {
        if (!validClock(now))
        {
            increment(mStats.malformed);
            return std::nullopt;
        }
        expirePending(now);
        auto update = mPending;
        mPending.reset();
        if (update)
        {
            increment(mStats.taken);
        }
        return update;
    }

    // Recheck immediately before the post-commit present call. Taking a demand
    // or committing GPU work does not extend its deadline. This is a timing
    // qualification, not an authority to present an arbitrary drawable: native
    // ownership and once-only registration stay with ALMetalSurface.
    bool eligible(const Update& update, double now) const noexcept
    {
        return update.generation != 0 && update.generation == mGeneration &&
            update.request != 0 && update.request <= mLastRequest &&
            validTiming(update, now) && now < update.target_timestamp;
    }

    // Surface lifecycle changes must advance generation. A delayed invalidation
    // may not clear newer demand or admit requests from an older callback owner.
    bool invalidate(std::uint64_t generation) noexcept
    {
        if (generation == 0 || generation <= mGeneration)
        {
            return false;
        }
        if (mPending)
        {
            increment(mStats.canceled);
        }
        mPending.reset();
        mGeneration = generation;
        mLastRequest = 0;
        return true;
    }

    std::uint64_t generation() const noexcept { return mGeneration; }
    const std::optional<Update>& pending() const noexcept { return mPending; }
    const Stats& stats() const noexcept { return mStats; }

private:
    static bool validClock(double now) noexcept
    {
        return std::isfinite(now) && now >= 0.;
    }

    static bool validTiming(const Update& update, double now) noexcept
    {
        return validClock(now) && std::isfinite(update.target_timestamp) &&
            update.target_timestamp > 0. &&
            std::isfinite(update.target_presentation_timestamp) &&
            update.target_presentation_timestamp >= update.target_timestamp;
    }

    static void increment(std::uint64_t& value) noexcept
    {
        if (value != std::numeric_limits<std::uint64_t>::max())
        {
            ++value;
        }
    }

    void expirePending(double now) noexcept
    {
        if (mPending && now >= mPending->target_timestamp)
        {
            mPending.reset();
            increment(mStats.expired);
        }
    }

    std::uint64_t mGeneration;
    std::uint64_t mLastRequest = 0;
    std::optional<Update> mPending;
    Stats mStats;
};
