/**
 * @file almetalsurfacehandoff.h
 * @brief Bounded completion-to-main presentation handoff and unlocked issue.
 * SPDX-License-Identifier: LGPL-2.1-only
 */
#pragma once

#include <array>
#include <chrono>
#include <condition_variable>
#include <cstdint>
#include <memory>
#include <mutex>
#include <utility>

namespace ALMetalSurfaceCallbacks
{
// GPU completion may publish at most the Surface's two already-reserved pairs.
// Taking/stopping transfers ownership out of the lock before any native release,
// observer, consumer destructor or main-owner presentation can run.
template<class Owner, std::size_t Capacity>
class MainOwnerHandoff
{
public:
    using Batch = std::array<std::shared_ptr<Owner>, Capacity>;

    bool publish(const std::shared_ptr<Owner>& owner) noexcept
    {
        std::unique_lock lock(mMutex);
        if (mStopped || !owner) return false;
        for (const auto& slot : mSlots) if (slot == owner) return false;
        for (auto& slot : mSlots)
            if (!slot)
            {
                slot = owner; ++mProgress;
                lock.unlock(); mChanged.notify_all(); return true;
            }
        return false;
    }

    Batch take() noexcept
    {
        Batch ready;
        { std::lock_guard lock(mMutex); ready.swap(mSlots); }
        return ready;
    }

    Batch stop() noexcept
    {
        Batch cancelled;
        { std::lock_guard lock(mMutex); mStopped = true; ++mProgress; cancelled.swap(mSlots); }
        mChanged.notify_all();
        return cancelled;
    }

    std::uint64_t progressToken() noexcept
    { std::lock_guard lock(mMutex); return mProgress; }

    void notifyProgress() noexcept
    {
        { std::lock_guard lock(mMutex); ++mProgress; }
        mChanged.notify_all();
    }

    // Only the main owner may wait, and only for an already-submitted older
    // pair. GPU completion never waits for a drain; publication wakes this
    // bounded wait even if main dispatch servicing has not resumed yet.
    bool waitForProgress(std::uint64_t token, std::chrono::milliseconds timeout)
    {
        std::unique_lock lock(mMutex);
        return mChanged.wait_for(lock, timeout, [&] { return mStopped || mProgress != token; });
    }

private:
    std::mutex mMutex;
    std::condition_variable mChanged;
    Batch mSlots{};
    std::uint64_t mProgress = 0;
    bool mStopped = false;
};

// Preparation updates only application-owned scalar/event state. The actual
// native issue and any synchronous/reentrant callback run after BOTH locks have
// gone out of scope. In particular a callback from another pair shares state.
template<class Prepare, class Issue>
decltype(auto) prepareThenIssue(std::mutex& state_mutex, std::mutex& event_mutex,
                              Prepare&& prepare, Issue&& issue)
{
    auto prepared = [&] {
        std::scoped_lock lock(state_mutex, event_mutex);
        return std::forward<Prepare>(prepare)();
    }();
    return std::forward<Issue>(issue)(std::move(prepared));
}
}
