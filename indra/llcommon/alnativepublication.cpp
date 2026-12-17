/**
 * @file alnativepublication.cpp
 * $LicenseInfo:firstyear=2026&license=viewerlgpl$
 * Copyright (C) 2026, Alchemy Viewer Project
 * Licensed under the GNU Lesser General Public License version 2.1 only.
 * $/LicenseInfo$
 */
#include "linden_common.h"
#include "alnativepublication.h"

#include <algorithm>
#include <atomic>

namespace ALNativePublication
{
namespace
{
std::atomic<Revision> sIdentity{0};
constexpr std::size_t index_minimum = 32;

Revision nextIdentity() noexcept
{
    return sIdentity.fetch_add(1, std::memory_order_relaxed) + 1;
}

void advance(Revision& revision) noexcept
{
    // Zero remains the never-published sentinel. Identity and live shared
    // control blocks, rather than a recycled raw address, identify producers.
    if (++revision == 0) ++revision;
}

bool sameOwner(const std::weak_ptr<Observer>& a,
               const std::shared_ptr<Observer>& b) noexcept
{
    return !a.owner_before(b) && !b.owner_before(a);
}
}

Signal::Signal() noexcept : mIdentity(nextIdentity()) {}

void Signal::willWrite() noexcept
{
    advance(mMutationRevision);
    notify(Phase::will_write);
}

void Signal::didPublish() noexcept
{
    advance(mMutationRevision);
    advance(mPublishedRevision);
    notify(Phase::published);
}

void Signal::withdraw() noexcept
{
    advance(mMutationRevision);
    advance(mPublishedRevision);
    notify(Phase::withdrawn);
}

void Signal::observe(const std::shared_ptr<Observer>& observer)
{
    if (!observer) return;
    // Shared fallback images can have every draw in the scene as an observer.
    // Bound expiry work by calls, including duplicates, rather than scanning
    // the entire list on every registration or waiting only for list growth.
    if (mNotificationDepth == 0)
    {
        if (mObserveCallsUntilPrune == 0) prune();
        --mObserveCallsUntilPrune;
    }
    if (mIndex.empty())
    {
        for (const auto& entry : mObservers)
            if (sameOwner(entry, observer)) return;
        if (mObservers.size() < index_minimum)
        {
            mObservers.emplace_back(observer);
            return;
        }
        // A duplicate must never allocate, including at the threshold. Build
        // the index only while adding a new owner, and commit both containers
        // together so a failed allocation leaves all subscriptions unchanged.
        decltype(mIndex) index;
        for (const auto& entry : mObservers) index.insert(entry);
        index.insert(observer);
        mObservers.emplace_back(observer);
        mIndex.swap(index);
        return;
    }
    auto at = mIndex.lower_bound(observer);
    if (at != mIndex.end() && !observer.owner_before(*at)) return;
    at = mIndex.emplace_hint(at, observer);
    try { mObservers.emplace_back(observer); }
    catch (...) { mIndex.erase(at); throw; }
}

void Signal::forget(const std::shared_ptr<Observer>& observer) noexcept
{
    if (!observer) return;
    for (auto& entry : mObservers)
        if (sameOwner(entry, observer)) entry.reset();
    const auto at = mIndex.find(observer);
    if (at != mIndex.end()) mIndex.erase(at);
    if (mNotificationDepth == 0) prune();
}

void Signal::notify(Phase phase) noexcept
{
    ++mNotificationDepth;
    const auto count = mObservers.size();
    for (std::size_t at = 0; at < count; ++at)
    {
        // Keep no iterator/reference into the vector across the callback:
        // observe() may grow it, and forget() only tombstones while notifying.
        auto observer = mObservers[at].lock();
        if (observer) observer->nativePublicationChanged(phase);
    }
    if (--mNotificationDepth == 0) prune();
}

void Signal::prune() noexcept
{
    mObservers.erase(std::remove_if(mObservers.begin(), mObservers.end(),
        [](const auto& entry) { return entry.expired(); }), mObservers.end());
    if (mObservers.size() < index_minimum) mIndex.clear();
    else std::erase_if(mIndex, [](const auto& entry) { return entry.expired(); });
    // Amortize the next observe-triggered scan over the retained list size.
    // Duplicate-only traffic also eventually releases expired control blocks.
    mObserveCallsUntilPrune = std::max(index_minimum, mObservers.size());
}

State::State() noexcept : mIdentity(nextIdentity()) {}

void State::observe(const std::shared_ptr<Observer>& observer)
{
    if (!observer) return;
    if (!mDependents)
    {
        // Do not install an empty Signal if its first subscription fails.
        auto dependents = std::make_unique<Signal>();
        dependents->observe(observer);
        mDependents = std::move(dependents);
    }
    else mDependents->observe(observer);
}

void State::invalidate() noexcept
{
    advance(mRevision);
    mDirty = true;
    auto previous = std::move(mPublication);
    if (mDependents) mDependents->willWrite();
    // Derived publisher leases drop first. Keep the original lease alive
    // throughout notification, and never overwrite any reentrant replacement
    // installed by an observer or the old payload's destructor.
    previous.reset();
}

bool State::publish(Revision expected_revision,
                    std::shared_ptr<const void> value) noexcept
{
    if (!value || expected_revision != mRevision) return false;
    const std::weak_ptr<const void> installed(value);
    auto previous = std::move(mPublication);
    mPublication = std::move(value);
    mDirty = false;
    // Dropping the old payload may synchronously retire a working-set entry
    // or invalidate/re-publish this producer. Never acknowledge stale work or
    // overwrite the state established by that callback after it returns.
    previous.reset();
    const std::weak_ptr<const void> current(mPublication);
    return expected_revision == mRevision && !mDirty && mPublication &&
        !installed.owner_before(current) && !current.owner_before(installed);
}

void State::evict() noexcept
{
    mDirty = true;
    auto previous = std::move(mPublication);
    if (mDependents) mDependents->withdraw();
    previous.reset();
}
}
