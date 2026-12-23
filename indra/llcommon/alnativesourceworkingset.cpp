/**
 * @file alnativesourceworkingset.cpp
 * Copyright (C) 2026, Alchemy Viewer Project
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#include "alnativesourceworkingset.h"

#include <algorithm>
#include <ctime>
#include <list>
#include <limits>
#include <map>
#include <boost/unordered/unordered_flat_map.hpp>

#include <functional>
#include <type_traits>
#include <utility>
#include <vector>

namespace
{
using Weak = std::weak_ptr<const void>;
template<class A, class B>
bool sameOwner(const A& a, const B& b) noexcept
{
    static_assert(noexcept(a.owner_before(b)) && noexcept(b.owner_before(a)));
    return !a.owner_before(b) && !b.owner_before(a);
}
}

struct ALNativeSourceWorkingSet::Impl
{
    using Charge = ALNativeSourceWorkingSet::Resource::Charge;
    struct Resource { Weak allocation; std::uint64_t bytes; Charge charge; };
    struct Accounting
    {
        std::size_t references = 0, full_references = 0;
        std::uint64_t bytes = 0;
    };
    struct Entry
    {
        std::shared_ptr<ALNativePublication::State> state;
        Weak publication;
        Serial serial;
        std::uint32_t frame;
        std::vector<Resource> resources;
    };
    using Entries = std::list<Entry>;
    Entries entries;
    struct IdentityHash
    {
        std::size_t operator()(Identity value) const noexcept
        {
            static_assert(noexcept(std::hash<Identity>{}(value)));
            return std::hash<Identity>{}(value);
        }
    };
    struct IdentityEqual
    {
        bool operator()(Identity a, Identity b) const noexcept { return a == b; }
    };
    // Ordering and owning iterators remain in entries, independently of this
    // private identity index. No lookup iterator/reference survives an owner
    // callback or insertion: those may reenter and rehash the flat table.
    // Keys, values and hash/equality are nonthrowing; allocation failure keeps
    // the existing retain() catch/clear/reentrant-publication contract.
    static_assert(std::is_nothrow_copy_constructible_v<Entries::iterator>);
    static_assert(std::is_nothrow_move_constructible_v<Entries::iterator>);
    boost::unordered_flat_map<Identity, Entries::iterator, IdentityHash, IdentityEqual> lookup;
    using Ledger = std::map<Weak, Accounting, std::owner_less<Weak>>;
    Ledger resources;
    // A validated hit or the insertion position for a miss. Only the current
    // retain stack owns these. No iterator becomes part of a resident entry.
    struct Resolution
    {
        Ledger::iterator position;
        Accounting* existing;
        bool needsCharge() const noexcept { return !existing || !existing->full_references; }
    };
    static constexpr std::size_t inline_limit = 32;
    std::size_t max_entries;
    std::uint64_t max_bytes;
    std::uint32_t max_age;
    std::uint64_t bytes = 0;
    std::uint64_t referenced_bytes = 0;
    Stats statistics;

    enum class Event : std::uint64_t
    {
        admitted = 1, age, capacity, budget, erased, stale, replaced, cleared, rejected, collision
    };
    std::size_t prepare_before = 0;
    bool trial = false;
    bool observing = false;
    DiagnosticObserver observer = nullptr;
    DiagnosticSnapshot diagnostic;
    // The logical sum can exceed uint64 even when the owner union is valid.
    unsigned __int128 logical = 0;

    // Deterministic sparse probes avoid a clock on every operation. Use
    // different offsets for nested operations to reduce correlated samples.
    struct Sample
    {
        std::uint64_t start;
        std::uint64_t& samples;
        std::uint64_t& elapsed;
        static std::uint64_t cpu() noexcept
        {
            timespec value{};
            if (clock_gettime(CLOCK_THREAD_CPUTIME_ID, &value) || value.tv_sec < 0 || value.tv_nsec < 0)
                return 0;
            return std::uint64_t(value.tv_sec) * 1000000000 + std::uint64_t(value.tv_nsec);
        }
        Sample(std::uint64_t sequence, unsigned bits, std::uint64_t& count, std::uint64_t& total) noexcept
            : start(sequence && ((sequence * 11400714819323198485ull) >> (64 - bits)) == 0 ? cpu() : 0),
              samples(count), elapsed(total) {}
        ~Sample()
        {
            if (!start) return;
            const auto end = cpu();
            if (end < start) return;
            ++samples;
            elapsed += end - start;
        }
    };

    // No additional native leases, pointer keys, per-entry state or allocations.
    void observe(const Entry& entry, Event kind) noexcept
    {
        std::uint64_t full = 0, sum = 0;
        for (const auto& r : entry.resources)
        {
            full += r.charge == Charge::full;
            sum += r.bytes; // candidate admission already bounds this sum
        }
        if (kind == Event::admitted)
        {
            logical += sum;
            diagnostic.high_water_bytes = std::max(diagnostic.high_water_bytes, bytes);
        }
        else
        {
            if (kind != Event::collision && kind != Event::cleared) logical -= sum;
            diagnostic.invalidated_entries += entry.state->dirty();
            diagnostic.explicit_evictions += kind == Event::erased;
            diagnostic.stale_removals += kind == Event::stale;
            diagnostic.replacements += kind == Event::replaced;
            diagnostic.clear_removals += kind == Event::cleared;
        }
        if (observer) observer(static_cast<std::uint64_t>(kind), entry.state->identity(), entry.serial,
                               entry.frame, full);
    }

    void rejectEvent(Identity identity, Serial serial, std::uint32_t frame) noexcept
    {
        ++diagnostic.withdrawals;
        if (observer) observer(static_cast<std::uint64_t>(Event::rejected), identity, serial, frame, 0);
    }


    unsigned capacityMask(std::uint64_t additional) const noexcept
    {
        return (entries.size() >= max_entries ? 1u : 0u) |
            (additional > max_bytes - std::min(bytes, max_bytes) ? 2u : 0u);
    }

    void remove(Entries::iterator at, Event kind, bool retaining = false) noexcept
    {
        const bool nested = trial && retaining;
        if (observing)
        {
            diagnostic.searches += at->resources.size();
            diagnostic.nested_removes += nested;
        }
        Sample sample(observing ? ++diagnostic.remove_calls + 31 : 0, trial ? 5 : 8,
                      nested ? diagnostic.nested_samples : diagnostic.remove_samples,
                      nested ? diagnostic.nested_cpu_ns : diagnostic.remove_cpu_ns);
        if (observing) observe(*at, kind);
        auto state = at->state;
        const auto publication = at->publication;
        const auto found_identity = lookup.find(state->identity());
        const bool owns_identity = found_identity != lookup.end() && found_identity->second == at;
        if (owns_identity) lookup.erase(found_identity);
        for (const auto& resource : at->resources)
        {
            const auto found = resources.find(resource.allocation);
            if (found != resources.end())
            {
                auto& accounting = found->second;
                if (resource.charge == Charge::full && --accounting.full_references == 0)
                    bytes -= accounting.bytes;
                if (--accounting.references == 0)
                {
                    referenced_bytes -= accounting.bytes;
                    resources.erase(found);
                }
            }
        }
        entries.erase(at);
        // Eviction is not a producer mutation. Never erase a newer source that
        // the same State published while an older packet remained in flight.
        if (owns_identity && sameOwner(publication, state->publication()))
        {
            if (observing) ++diagnostic.withdrawals;
            state->evict();
        }
    }

    std::uint64_t additionalBytes(const std::vector<Resource>& values) noexcept
    {
        if (observing) ++diagnostic.additional_bytes_calls;
        Sample sample(observing && !trial ? diagnostic.additional_bytes_calls + 61 : 0, 8,
                      diagnostic.additional_bytes_samples, diagnostic.additional_bytes_cpu_ns);
        if (observing) diagnostic.additional_bytes_backings_examined += values.size();
        std::uint64_t additional = 0;
        for (const auto& resource : values)
            if (resource.charge == Charge::full)
            {
                if (observing) ++diagnostic.searches;
                const auto existing = resources.find(resource.allocation);
                if (existing == resources.end() || existing->second.full_references == 0)
                    additional += resource.bytes;
            }
        return additional;
    }
};

ALNativeSourceWorkingSet::ALNativeSourceWorkingSet(
    std::size_t entries, std::uint64_t bytes, std::uint32_t age)
    : mImpl(std::make_unique<Impl>())
{
    mImpl->max_entries = entries;
    mImpl->max_bytes = bytes;
    mImpl->max_age = age;
}
ALNativeSourceWorkingSet::~ALNativeSourceWorkingSet() { clear(); }

bool ALNativeSourceWorkingSet::retain(
    std::shared_ptr<ALNativePublication::State> state, Serial serial,
    const std::shared_ptr<const void>& publication,
    std::span<const Resource> resources, std::uint32_t frame)
{
    ++mImpl->statistics.retain_calls;
    Impl::Sample sample(mImpl->observing ? mImpl->statistics.retain_calls : 0, mImpl->trial ? 5 : 8,
                        mImpl->diagnostic.retain_samples, mImpl->diagnostic.retain_cpu_ns);
    std::uint64_t own_capacity_evictions = 0;
    const auto result = [&](bool accepted)
    {
        if (accepted)
        {
            ++mImpl->statistics.retain_successes;
            mImpl->statistics.capacity_evictions_on_success += own_capacity_evictions;
        }
        else
        {
            ++mImpl->statistics.retain_failures;
            mImpl->statistics.capacity_evictions_on_false += own_capacity_evictions;
            if (own_capacity_evictions) ++mImpl->statistics.false_retains_with_capacity_evictions;
        }
        return accepted;
    };
    if (!state || !serial || !publication) return result(false);
    // The argument can alias State::publication(). Freeze its owner and keep
    // its resource span alive even when an eviction callback replaces State.
    const auto requested_publication = publication;
    const Weak requested(requested_publication);
    const auto revision = state->revision();
    const auto current = [&]
    {
        return state->revision() == revision && !state->dirty() &&
            sameOwner(requested, state->publication());
    };
    if (!current()) return result(false);
    const auto reject = [&]
    {
        if (current() && !mImpl->lookup.contains(state->identity()))
        {
            if (mImpl->observing) mImpl->rejectEvent(state->identity(), serial, frame);
            state->evict();
        }
        return false;
    };
    // A notification may have already retained this exact request, or a newer
    // publication. Never overwrite either reentrant ledger entry.
    const auto resume = [&]
    {
        if (!current()) return -1;
        const auto found = mImpl->lookup.find(state->identity());
        if (found == mImpl->lookup.end()) return 0;
        if (found->second->serial == serial && sameOwner(found->second->publication, requested))
            return touch(state->identity(), serial, frame) ? 1 : -1;
        return -1;
    };
    try
    {
        const auto prior = mImpl->lookup.find(state->identity());
        if (prior != mImpl->lookup.end())
        {
            if (serial < prior->second->serial) return result(false);
            const bool same_publication = sameOwner(prior->second->publication, requested);
            if (serial == prior->second->serial)
                return result(same_publication && touch(state->identity(), serial, frame));
            // A new serial qualifies a newly sealed payload, not a relabeling
            // of the current one. Invalid admission never withdraws it.
            if (same_publication) return result(false);
            mImpl->remove(prior->second, Impl::Event::replaced, true);
            const auto status = resume();
            if (status) return result(status > 0);
        }
        // remove() may evict only a matching old payload. A replacement is
        // checked again before admitting it into the residency ledger.
        while (!mImpl->entries.empty() &&
               std::uint32_t(frame - mImpl->entries.front().frame) > mImpl->max_age)
        {
            ++mImpl->statistics.age_evictions;
            mImpl->remove(mImpl->entries.begin(), Impl::Event::age, true);
            const auto status = resume();
            if (status) return result(status > 0);
        }
        Impl::Entry candidate{state, requested, serial, frame, {}};
        // Resolve small source tuples once. Larger group unions keep the
        // original validation path and require no extra allocation.
        std::array<Impl::Resolution, Impl::inline_limit> resolved;
        bool prepared = resources.size() < mImpl->prepare_before;
        std::uint64_t additional = 0;
        std::uint64_t source_bytes = 0;
        std::uint64_t referenced_source_bytes = 0, unreferenced_bytes = 0;
        constexpr auto maximum = std::numeric_limits<std::uint64_t>::max();
        using Charge = Resource::Charge;
        const auto charge_source = [&](std::uint64_t bytes)
        {
            if (bytes > mImpl->max_bytes - source_bytes)
            {
                ++mImpl->statistics.oversized_sources;
                if (bytes > mImpl->max_bytes) ++mImpl->statistics.oversized_resources;
                return false;
            }
            source_bytes += bytes;
            return true;
        };
        for (const auto& resource : resources)
        {
            if (!resource.allocation ||
                (resource.charge != Charge::full && resource.charge != Charge::authoritative_image))
            { ++mImpl->statistics.invalid_resources; return result(reject()); }
            const Weak weak(resource.allocation);
            const auto duplicate = std::find_if(candidate.resources.begin(), candidate.resources.end(),
                [&](const auto& prior_resource) { return sameOwner(prior_resource.allocation, weak); });
            if (duplicate != candidate.resources.end())
            {
                if (duplicate->bytes != resource.bytes)
                { ++mImpl->statistics.resource_size_conflicts; return result(reject()); }
                if (duplicate->charge != Charge::full && resource.charge == Charge::full)
                {
                    if (!charge_source(resource.bytes)) return result(reject());
                    if (prepared && resolved[static_cast<std::size_t>(duplicate - candidate.resources.begin())].needsCharge())
                        additional += resource.bytes;
                    duplicate->charge = Charge::full;
                }
                continue;
            }
            if (resource.bytes > maximum - referenced_source_bytes)
            { ++mImpl->statistics.invalid_resources; return result(reject()); }
            referenced_source_bytes += resource.bytes;
            if (resource.charge == Charge::full && !charge_source(resource.bytes))
                return result(reject());
            if (mImpl->observing) ++mImpl->diagnostic.searches;
            const auto position = mImpl->resources.lower_bound(weak);
            // lower_bound excluded all smaller owners. The reverse order
            // test distinguishes an equivalent owner from an insertion hint.
            auto* existing = position != mImpl->resources.end() && !weak.owner_before(position->first)
                ? &position->second : nullptr;
            // Native wrapper allocations have immutable capacity. An
            // inconsistent estimate must not silently under-account residency.
            if (existing && existing->bytes != resource.bytes)
            { ++mImpl->statistics.resource_size_conflicts; return result(reject()); }
            if (!existing)
            {
                if (resource.bytes > maximum - mImpl->referenced_bytes - unreferenced_bytes)
                { ++mImpl->statistics.invalid_resources; return result(reject()); }
                unreferenced_bytes += resource.bytes;
            }
            if (prepared)
            {
                auto& slot = resolved[candidate.resources.size()];
                slot = {position, existing};
                // Each increment is a subset of the checked source_bytes.
                if (resource.charge == Charge::full && slot.needsCharge())
                    additional += resource.bytes;
            }
            if (candidate.resources.empty()) candidate.resources.reserve(resources.size());
            candidate.resources.push_back({weak, resource.bytes, resource.charge});
        }
        if (!mImpl->max_entries)
        { ++mImpl->statistics.entry_disabled_rejections; return result(reject()); }
        if (!prepared) additional = mImpl->additionalBytes(candidate.resources);
        while (const auto mask = mImpl->capacityMask(additional))
        {
            ++mImpl->statistics.capacity_events[mask];
            // Preserve the current-frame working subset instead of making a
            // repeated overflow scan reconstruct every source on every view.
            if (mImpl->entries.empty() || mImpl->entries.front().frame == frame)
            {
                ++mImpl->statistics.capacity_rejections[mask];
                return result(reject());
            }
            ++mImpl->statistics.capacity_evictions;
            ++own_capacity_evictions;
            // remove can erase nodes, change charge counts and synchronously
            // invoke arbitrary producer callbacks (including clear/retain).
            // No saved position or accounting pointer may be used afterward.
            prepared = false;
            mImpl->remove(mImpl->entries.begin(), Impl::Event::capacity, true);
            const auto status = resume();
            if (status) return result(status > 0);
            if (source_bytes > mImpl->max_bytes)
            { ++mImpl->statistics.oversized_sources; return result(reject()); }
            additional = mImpl->additionalBytes(candidate.resources);
        }
        const auto status = resume();
        if (status) return result(status > 0);
        // Victim notifications may also have admitted shared allocations.
        // Validate their capacity before changing any reference accounting.
        if (!prepared)
        {
            if (mImpl->observing) ++mImpl->diagnostic.revalidated;
            unreferenced_bytes = 0;
            for (const auto& resource : candidate.resources)
            {
                if (mImpl->observing) ++mImpl->diagnostic.searches;
                const auto existing = mImpl->resources.find(resource.allocation);
                if (existing != mImpl->resources.end() && existing->second.bytes != resource.bytes)
                { ++mImpl->statistics.resource_size_conflicts; return result(reject()); }
                if (existing == mImpl->resources.end())
                {
                    if (resource.bytes > maximum - mImpl->referenced_bytes - unreferenced_bytes)
                    { ++mImpl->statistics.invalid_resources; return result(reject()); }
                    unreferenced_bytes += resource.bytes;
                }
            }
        }
        // Only non-mutating checks separate preparation from this commit
        // on the fast path. Map insertion preserves other nodes and hints.
        // A hint displaced by a previous insertion remains a valid hint.
        for (std::size_t i = 0; i < candidate.resources.size(); ++i)
        {
            const auto& resource = candidate.resources[i];
            if (mImpl->observing)
            {
                mImpl->diagnostic.searches += !prepared;
                mImpl->diagnostic.hints += prepared && !resolved[i].existing;
            }
            auto& accounting = !prepared ? mImpl->resources[resource.allocation] :
                resolved[i].existing ? *resolved[i].existing :
                mImpl->resources.try_emplace(resolved[i].position, resource.allocation)->second;
            if (accounting.references++ == 0)
            { accounting.bytes = resource.bytes; mImpl->referenced_bytes += resource.bytes; }
            if (resource.charge == Charge::full && accounting.full_references++ == 0)
                mImpl->bytes += resource.bytes;
        }
        mImpl->entries.push_back(std::move(candidate));
        const auto at = std::prev(mImpl->entries.end());
        if (!mImpl->lookup.emplace(state->identity(), at).second)
        {
            mImpl->remove(at, Impl::Event::collision, true);
            return result(resume() > 0);
        }
        ++mImpl->statistics.new_retains;
        if (mImpl->observing)
        {
            ++(prepared ? mImpl->diagnostic.fast : mImpl->diagnostic.fallback);
            mImpl->observe(*at, Impl::Event::admitted);
        }
        return result(true);
    }
    catch (...)
    {
        ++mImpl->statistics.retain_exceptions;
        mImpl->statistics.capacity_evictions_on_exception += own_capacity_evictions;
        clear();
        if (current() && !mImpl->lookup.contains(state->identity()))
        {
            if (mImpl->observing) mImpl->rejectEvent(state->identity(), serial, frame);
            state->evict();
        }
        throw;
    }
}

bool ALNativeSourceWorkingSet::touch(Identity identity, Serial serial, std::uint32_t frame) noexcept
{
    ++mImpl->statistics.touch_calls;
    const auto found = mImpl->lookup.find(identity);
    if (found == mImpl->lookup.end())
    { ++mImpl->statistics.touch_missing_identity; return false; }
    if (found->second->serial != serial)
    { ++mImpl->statistics.touch_serial_mismatch; return false; }
    auto at = found->second;
    if (!sameOwner(at->publication, at->state->publication()))
    { ++mImpl->statistics.touch_publication_mismatch; mImpl->remove(at, Impl::Event::stale); return false; }
    if (mImpl->observing && at->frame == frame) ++mImpl->diagnostic.duplicate_touches;
    at->frame = frame;
    mImpl->entries.splice(mImpl->entries.end(), mImpl->entries, at);
    ++mImpl->statistics.touch_hits;
    return true;
}

bool ALNativeSourceWorkingSet::erase(Identity identity, Serial serial) noexcept
{
    const auto found = mImpl->lookup.find(identity);
    if (found == mImpl->lookup.end() || found->second->serial != serial) return false;
    mImpl->remove(found->second, Impl::Event::erased);
    return true;
}

void ALNativeSourceWorkingSet::trim(std::uint32_t frame) noexcept
{
    Impl::Sample sample(mImpl->observing ? ++mImpl->diagnostic.trim_calls + 13 : 0, 5,
                        mImpl->diagnostic.trim_samples, mImpl->diagnostic.trim_cpu_ns);
    while (!mImpl->entries.empty() &&
        std::uint32_t(frame - mImpl->entries.front().frame) > mImpl->max_age)
    {
        ++mImpl->statistics.age_evictions;
        mImpl->remove(mImpl->entries.begin(), Impl::Event::age);
    }
}

void ALNativeSourceWorkingSet::clear() noexcept
{
    // Detach the old ledger before notifications. Reentrant publications and
    // their accounting belong to the live ledger and survive this clear.
    Impl::Entries previous;
    previous.splice(previous.end(), mImpl->entries);
    mImpl->lookup.clear();
    mImpl->resources.clear();
    mImpl->bytes = 0;
    mImpl->referenced_bytes = 0;
    if (mImpl->observing)
    {
        // A failing lookup insertion can leave a provisional entry in the
        // detached list that never contributed to the logical sum.
        mImpl->logical = 0;
        for (const auto& entry : previous) mImpl->observe(entry, Impl::Event::cleared);
    }
    for (const auto& entry : previous)
        if (sameOwner(entry.publication, entry.state->publication()))
        {
            if (mImpl->observing) ++mImpl->diagnostic.withdrawals;
            entry.state->evict();
        }
}

void ALNativeSourceWorkingSet::setByteBudget(std::uint64_t bytes) noexcept
{
    mImpl->max_bytes = bytes;
    while (mImpl->bytes > bytes && !mImpl->entries.empty())
    {
        ++mImpl->statistics.budget_shrink_evictions;
        mImpl->remove(mImpl->entries.begin(), Impl::Event::budget);
    }
}

std::size_t ALNativeSourceWorkingSet::entryCount() const noexcept { return mImpl->entries.size(); }
std::uint64_t ALNativeSourceWorkingSet::estimatedRetainedBytes() const noexcept { return mImpl->bytes; }
ALNativeSourceWorkingSet::Stats ALNativeSourceWorkingSet::stats() const noexcept
{
    auto result = mImpl->statistics;
    result.max_entries = mImpl->max_entries;
    result.max_bytes = mImpl->max_bytes;
    result.max_age = mImpl->max_age;
    result.entries = mImpl->entries.size();
    result.estimated_bytes = mImpl->bytes;
    result.referenced_estimated_bytes = mImpl->referenced_bytes;
    result.unique_resources = mImpl->resources.size();
    return result;
}

void ALNativeSourceWorkingSet::setAccountingTrial(bool active, bool fast) noexcept
{
    mImpl->trial = active;
    mImpl->prepare_before = active && fast ? Impl::inline_limit + 1 : 0;
    setDiagnosticEnabled(active);
}

void ALNativeSourceWorkingSet::setDiagnosticEnabled(bool enabled) noexcept
{
    if (mImpl->observing == enabled) return;
    mImpl->observing = enabled;
    if (!enabled) return;
    mImpl->diagnostic = {};
    mImpl->logical = 0;
    mImpl->diagnostic.high_water_bytes = mImpl->bytes;
    for (const auto& entry : mImpl->entries)
        for (const auto& r : entry.resources) mImpl->logical += r.bytes;
}

void ALNativeSourceWorkingSet::setDiagnosticObserver(DiagnosticObserver observer) noexcept
{
    mImpl->observer = observer;
}

ALNativeSourceWorkingSet::DiagnosticSnapshot ALNativeSourceWorkingSet::diagnosticSnapshot() const noexcept
{
    auto result = mImpl->diagnostic;
    static_cast<Stats&>(result) = stats();
    constexpr auto maximum = std::numeric_limits<std::uint64_t>::max();
    result.logical_bytes = mImpl->logical > maximum ? maximum : static_cast<std::uint64_t>(mImpl->logical);
    return result;
}
