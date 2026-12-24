/**
 * @file almetalresourceplan.cpp
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#include "almetalresourceplan.h"
#include "almetalprobeintervention.h"
#include "almetalprobeconsumers.h"
#include "almetalresidencycensus.h"
#include "almetaltexturestudy.h"
#include <algorithm>
#include <limits>
#include <mutex>
#include <stdexcept>
#include <utility>

namespace ALMetalResourcePlanning
{
struct State
{
    mutable std::mutex mutex;
    Stats stats;
    std::shared_ptr<TextureStudy> study;
    unsigned texture_epoch = 0;
    std::uint64_t next_identity = 1;
    std::uint64_t next_command_identity = 1;
    bool fail_next_allocation = false;
};
namespace
{
bool room(std::uint64_t value, std::uint64_t increment) noexcept
{
    return increment <= std::numeric_limits<std::uint64_t>::max() - value;
}
void addDescription(Stats& s, const Description& d)
{
    if (d.origin == Origin::external_unknown) ++s.external_unknown_records;
    else if (d.memoryless)
    { ++s.memoryless_backings; s.memoryless_declared_bytes += d.declared_bytes; }
    else
    {
        ++s.owned_backings; s.owned_declared_bytes += d.declared_bytes;
        if (d.metal_reported_bytes) s.owned_metal_reported_bytes += *d.metal_reported_bytes;
        else { ++s.owned_unknown_metal_sizes; s.owned_unknown_declared_bytes += d.declared_bytes; }
    }
    ++s.backing_creations;
}
}
Allocation::Allocation(std::shared_ptr<State> state, Description d,
                       std::shared_ptr<const void> owner, const void* identity)
: mState(std::move(state)), mDescription(d), mNativeOwner(std::move(owner)), mNativeIdentity(identity) {}
namespace RC = ALResidencyCensus;
void View::markImageSource(const void* device, bool secondary) noexcept
{
    // Called only during native construction, before the first publication.
    if (mAllocation && mAllocation->mNativeOwner && mAllocation->mNativeIdentity &&
        mAllocation->mDescription.kind == Kind::texture &&
        mAllocation->mDescription.origin == Origin::viewer_owned &&
        !mAllocation->mDescription.memoryless && mAllocation->mDescription.metal_reported_bytes.value_or(0))
    {
        mAllocation->mImageDevice = device;
        mAllocation->mSecondary = secondary;
    }
}
void Allocation::reportBacking() noexcept
{
    if (mReported) return;
    RC::Packet packet(2);
    if (!packet) return;
    const auto& d = mDescription;
    packet[0] = {2, mIdentity, static_cast<unsigned>(d.kind), d.declared_bytes,
        d.metal_reported_bytes.value_or(UINT64_MAX), mCensus.time, mCensus.family,
        std::uint64_t(d.origin) + 2u*d.memoryless};
    packet[1] = {3, mIdentity, mCensus.dimensions, mCensus.shape, mCensus.texture,
                 mCensus.options, mCensus.mode, 0};
    mReported = true;
}
void View::observeCreation(const CensusInfo& info) noexcept
{
    // Private to the factory until the first wrapper is published.
    if (!mAllocation) return;
    mAllocation->mCensus = info;
    if (RC::active.load(std::memory_order_relaxed)) mAllocation->reportBacking();
}
Allocation::~Allocation()
{
    if (!mRegistered) return;
    if (RC::active.load(std::memory_order_relaxed))
    {
        reportBacking();
        RC::emit({4, mIdentity, mGeneration, RC::now(), 0,0,0,0});
    }
    std::lock_guard lock(mState->mutex);
    auto& s = mState->stats;
    if (mDescription.origin == Origin::external_unknown) --s.external_unknown_records;
    else if (mDescription.memoryless)
    { --s.memoryless_backings; s.memoryless_declared_bytes -= mDescription.declared_bytes; }
    else
    {
        --s.owned_backings; s.owned_declared_bytes -= mDescription.declared_bytes;
        if (mDescription.metal_reported_bytes) s.owned_metal_reported_bytes -= *mDescription.metal_reported_bytes;
        else { --s.owned_unknown_metal_sizes; s.owned_unknown_declared_bytes -= mDescription.declared_bytes; }
    }
    ++s.backing_retirements;
}
View::View(std::shared_ptr<Allocation> allocation) : mAllocation(std::move(allocation))
{
    std::lock_guard lock(mAllocation->mState->mutex);
    mGeneration = mAllocation->mGeneration;
    ++mAllocation->mAliases; ++mAllocation->mState->stats.logical_aliases;
}
View::View(const View& other) : mAllocation(other.mAllocation), mGeneration(other.mGeneration)
{
    if (mAllocation)
    {
        std::lock_guard lock(mAllocation->mState->mutex);
        ++mAllocation->mAliases; ++mAllocation->mState->stats.logical_aliases;
    }
}
View& View::operator=(const View& other)
{
    if (this != &other) { View copy(other); *this = std::move(copy); }
    return *this;
}
View::View(View&& other) noexcept
: mAllocation(std::move(other.mAllocation)), mGeneration(std::exchange(other.mGeneration, 0)) {}
View& View::operator=(View&& other) noexcept
{
    if (this != &other)
    { release(); mAllocation = std::move(other.mAllocation); mGeneration = std::exchange(other.mGeneration, 0); }
    return *this;
}
View::~View() { release(); }
void View::release() noexcept
{
    if (!mAllocation) return;
    {
        std::lock_guard lock(mAllocation->mState->mutex);
        --mAllocation->mAliases; --mAllocation->mState->stats.logical_aliases;
        if (!mAllocation->mAliases && mAllocation->mStudyEpoch && mAllocation->mState->study)
            mAllocation->mState->study->changed(*mAllocation, TexturePolicy::withdrawn);
    }
    mAllocation.reset(); mGeneration = 0;
}
std::uint64_t View::identity() const noexcept { return mAllocation ? mAllocation->identity() : 0; }
const void* View::nativeIdentity() const noexcept
{ return mAllocation ? mAllocation->mNativeIdentity : nullptr; }
bool View::mayIssueGeneration(const std::shared_ptr<Command>& current) const noexcept
{
    if (current && (current->mState != mAllocation->mState || current->mActivePass ||
        current->mStats.opaque || current->mStats.submitted || current->mStats.retired ||
        !current->mStats.valid || current->mSubmitting)) return false;
    return mGeneration == mAllocation->mGeneration && mAllocation->mAliases == 1 &&
        (mAllocation->mUncommitted == 0 ||
            (current && mAllocation->mUncommittedOwner == current->mIdentity)) &&
        mAllocation->mState->stats.opaque_uncommitted_commands == 0 &&
        mGeneration != std::numeric_limits<std::uint64_t>::max();
}
bool View::canIssueGeneration(const std::shared_ptr<Command>& current) const noexcept
{
    if (!mAllocation) return false;
    std::lock_guard lock(mAllocation->mState->mutex);
    return mayIssueGeneration(current);
}
bool View::canWriteFromCPU() const noexcept
{
    if (!mAllocation) return false;
    std::lock_guard lock(mAllocation->mState->mutex);
    return mayIssueGeneration({}) && mAllocation->mSubmitted == 0 &&
        mAllocation->mState->stats.opaque_submitted_commands == 0;
}
bool View::issueGeneration(const std::shared_ptr<Command>& current) noexcept
{
    if (!mAllocation) return false;
    std::lock_guard lock(mAllocation->mState->mutex);
    if (!mayIssueGeneration(current)) return false;
    mGeneration = ++mAllocation->mGeneration;
    if (mAllocation->mImageDevice && mAllocation->mState->study)
        mAllocation->mState->study->changed(*mAllocation, TexturePolicy::rollover);
    if (RC::active.load(std::memory_order_relaxed))
    {
        mAllocation->reportBacking();
        RC::emit({5,identity(),mGeneration,RC::now(),0,0,0,0});
    }
    return true;
}
bool View::canReadAfterQueueBarrier() const noexcept
{
    if (!mAllocation) return false;
    std::lock_guard lock(mAllocation->mState->mutex);
    return mGeneration == mAllocation->mGeneration &&
        mAllocation->mUncommittedWrites == 0 &&
        mAllocation->mState->stats.opaque_uncommitted_commands == 0;
}
Command::Command(std::shared_ptr<State> state) : mState(std::move(state))
{
    mCensusEnabled = RC::active.load(std::memory_order_relaxed);
    std::lock_guard lock(mState->mutex);
    if (!mState->next_command_identity) throw std::overflow_error("Metal command-use identity exhausted");
    mIdentity = mState->next_command_identity++;
    ++mState->stats.active_commands;
}
Command::~Command() { retire(Outcome::abandoned); }
std::size_t Command::Hash::operator()(const Key& key) const noexcept
{
    return std::hash<std::uint64_t>{}(key.identity) ^
        (std::hash<std::uint64_t>{}(key.generation) + 0x9e3779b9u + (key.identity << 6) + (key.identity >> 2));
}
std::uint64_t Command::beginPass(Pass kind)
{
    std::lock_guard lock(mState->mutex);
    if (!mStats.valid || mStats.retired || mSubmitting || mStats.submitted || mActivePass ||
        mStats.passes == std::numeric_limits<std::uint64_t>::max()) return 0;
    mPassKind = static_cast<unsigned>(kind); mActivePass = ++mStats.passes;
    advanceReadEpoch();
    return mActivePass;
}
bool Command::endPass(std::uint64_t pass) noexcept
{
    std::lock_guard lock(mState->mutex);
    if (!pass || mActivePass != pass) return false;
    mActivePass = 0; mPassKind = 0; advanceReadEpoch(); return true;
}
bool Command::use(const View& view, Access access)
{
    if (!view.mAllocation || view.mAllocation->mState != mState) return false;
    const auto bits = static_cast<unsigned>(access);
    if (!bits || (bits & ~3u)) return false;
    std::lock_guard lock(mState->mutex);
    return useLocked(view, bits);
}
bool Command::useLocked(const View& view, unsigned bits)
{
    if (!mStats.valid || mStats.retired || mSubmitting || mStats.submitted || !mActivePass ||
        view.mGeneration != view.mAllocation->mGeneration) return false;
    Allocation& allocation = *view.mAllocation;
    std::uint32_t index = 0;
    bool inserted = false;
    if (allocation.mLastCommand == mIdentity && allocation.mLastGeneration == view.mGeneration)
        index = allocation.mLastIndex;
    else
    {
        // This command is uncommitted. With no uncommitted use of the backing
        // at all, it cannot have recorded one, so no lookup is needed.
        bool known = false;
        if (allocation.mUncommitted != 0)
        {
            if (!mIndexed)
            {
                mIndex.reserve(mUses.size() + 1);
                for (std::uint32_t i = 0; i < mUses.size(); ++i)
                    mIndex.emplace(Key{mUses[i].allocation->identity(), mUses[i].generation}, i);
                mIndexed = true;
            }
            if (const auto at = mIndex.find(Key{view.identity(), view.mGeneration}); at != mIndex.end())
            { index = at->second; known = true; }
        }
        if (!known)
        {
            if (mUses.size() >= std::numeric_limits<std::uint32_t>::max()) return false;
            index = static_cast<std::uint32_t>(mUses.size());
            mUses.emplace_back(view.mAllocation, view.mGeneration, mActivePass);
            if (mIndexed)
            {
                try { mIndex.emplace(Key{view.identity(), view.mGeneration}, index); }
                catch (...) { mUses.pop_back(); throw; }
            }
            inserted = true;
        }
        allocation.mLastCommand = mIdentity; allocation.mLastGeneration = view.mGeneration;
        allocation.mLastIndex = index;
    }
    auto& use = mUses[index];
    if (mCensusEnabled) ++use.registrations;
    if (inserted)
    {
        if (use.allocation->mUncommitted == 0) use.allocation->mUncommittedOwner = mIdentity;
        else if (use.allocation->mUncommittedOwner != mIdentity) use.allocation->mUncommittedOwner = 0;
        ++use.allocation->mUncommitted; ++mState->stats.uncommitted_uses;
        ++mStats.resources;
    }
    if ((bits & 1u) && !(use.access & 1u)) ++mStats.read_resources;
    if ((bits & 2u) && !(use.access & 2u))
    {
        ++mStats.write_resources; ++use.allocation->mUncommittedWrites;
        if (allocation.mStudyEpoch && mState->study)
            mState->study->changed(allocation, TexturePolicy::write);
    }
    use.access |= bits; use.pass_kinds |= mPassKind; use.last_pass = mActivePass;
    return true;
}
void Command::advanceReadEpoch() noexcept
{
    // Called only with the registry lock held. Do not wrap into a previously
    // valid cache epoch; ordinary recorded uses remain available at zero.
    const auto epoch = mReadEpoch.load(std::memory_order_relaxed);
    mReadEpoch.store(epoch && epoch != std::numeric_limits<std::uint64_t>::max() ? epoch + 1 : 0,
                     std::memory_order_release);
}
Command::ReadUseResult Command::useCachedRead(const View& view, ReadUseCache& cache)
{
    if (!view.mAllocation || view.mAllocation->mState != mState)
    { cache = {}; return ReadUseResult::failed; }
    const auto epoch = mReadEpoch.load(std::memory_order_acquire);
    if (epoch && cache.epoch == epoch &&
        cache.command == mIdentity && cache.generation == view.mGeneration &&
        cache.allocation == view.mAllocation.get() &&
        !cache.registry.owner_before(mState) && !mState.owner_before(cache.registry))
    {
        if (mCensusEnabled) ++mCachedReads;
        return ReadUseResult::cached;
    }
    std::lock_guard lock(mState->mutex);
    if (!useLocked(view, static_cast<unsigned>(Access::read)))
    { cache = {}; return ReadUseResult::failed; }
    if (cache.command != mIdentity || cache.registry.owner_before(mState) || mState.owner_before(cache.registry))
        cache.registry = mState;
    cache.allocation = view.mAllocation.get(); cache.command = mIdentity;
    cache.generation = view.mGeneration;
    cache.epoch = mReadEpoch.load(std::memory_order_relaxed);
    return ReadUseResult::recorded;
}
void Command::markOpaque() noexcept
{
    std::lock_guard lock(mState->mutex);
    if (mStats.opaque || mStats.retired || mStats.submitted) return;
    mStats.opaque = true; ++mState->stats.opaque_uncommitted_commands; advanceReadEpoch();
}
bool Command::prepareSubmit(SubmissionSample* sample, bool detailed, std::uint64_t census_id,
                            TextureUse* texture) noexcept
{
    std::lock_guard lock(mState->mutex);
    if (!mStats.valid || mStats.retired || mSubmitting || mStats.submitted || mActivePass) return false;
    if (auto* output=ALProbeConsumers::active())
    {
        // Every queue participates, including uploads and other commands
        // without a timing token. One packet per submission, no per-use I/O.
        const auto start=RC::cpu();
        const auto stamp=RC::now();
        RC::N images=0;
        for (const auto& use:mUses) images+=use.allocation->mImageDevice!=nullptr;
        if (images)
        {
            RC::Packet rows(1+images,output);
            if (rows)
            {
                const auto* audit=ALProbeIntervention::audit;
                rows[0]={20,census_id,stamp,images,sample ? sample->frame : 0,
                         sample && sample->main,audit ? audit->transaction : 0,mStats.opaque};
                RC::N i=1;
                for (const auto& use:mUses)
                {
                    const auto& a=*use.allocation;
                    if (!a.mImageDevice) continue;
                    const auto& d=a.description();
                    rows[i++]={21,census_id,a.identity(),use.generation,
                               d.metal_reported_bytes.value_or(d.declared_bytes),
                               use.access | (RC::N(use.pass_kinds)<<8),use.registrations,
                               d.metal_reported_bytes.has_value()};
                }
            }
        }
        output->submitCPU.fetch_add(RC::cpu()-start,std::memory_order_relaxed);
    }
    if (census_id && mCensusEnabled && RC::active.load(std::memory_order_acquire))
    {
        // Snapshot each distinct use at the existing, locked submission boundary.
        // No filter, no new per-draw lookup, no copy of an ownership token.
        const auto start = RC::cpu();
        RC::Packet packet(1+mUses.size());
        if (packet)
        {
            packet[0] = {1, census_id, RC::now(), mUses.size(), mCachedReads,
                         mStats.read_resources, mStats.write_resources, mStats.opaque};
            RC::N i = 1;
            for (const auto& use : mUses)
            {
                auto& backing = *use.allocation;
                if (!backing.mReported) backing.reportBacking();
                packet[i++] = {6, census_id, backing.identity(), use.generation,
                    use.access | (RC::N(use.pass_kinds) << 8), use.first_pass, use.last_pass,
                    use.registrations};
            }
        }
        RC::stream->submitCPU.fetch_add(RC::cpu()-start, std::memory_order_relaxed);
    }
    namespace PI=ALProbeIntervention;
    // The historical frame proxy is kept intact. This separate clock also
    // sees untagged upload/other queues under the same plan lock.
    const bool observe_time=PI::isolation.load(std::memory_order_relaxed);
    const auto now=observe_time ? RC::now() : 0;
    auto age=[&](auto& a, const auto& use, auto* result, std::uint64_t bytes)
    {
        if (a.mAgeGeneration!=use.generation)
        {
            a.mAgeGeneration=use.generation;
            a.mLastUseNs=a.mLastMainNs=a.mLastColdTx=0;
        }
        if (result)
        {
            if (a.mSecondary) { result->secondary+=bytes; ++result->secondary_count; }
            if (!a.mLastUseNs)
                (a.mSecondary ? result->first_secondary : result->first)+=bytes;
            else if (now>=a.mLastUseNs+1000000000ULL)
            {
                (a.mSecondary ? result->cold_secondary : result->cold_original)+=bytes;
                if (PI::audit && a.mLastColdTx!=PI::audit->transaction)
                {
                    a.mLastColdTx=PI::audit->transaction;
                    (a.mSecondary ? result->tx_cold_secondary : result->tx_cold)+=bytes;
                }
            }
            if (a.mLastMainNs && now<a.mLastMainNs+1000000000ULL)
                result->shared_ns_bytes+=bytes;
            if (result->main) a.mLastMainNs=now;
        }
        a.mLastUseNs=now;
    };
    if (observe_time && (!sample || !sample->frame))
        for (const auto& use:mUses)
            if (use.allocation->mImageDevice) age(*use.allocation,use,static_cast<SubmissionSample*>(nullptr),0);
    if (sample)
    {
        if (sample->frame)
        {
            auto* const audit = PI::audit;
            for (const auto& use : mUses)
            {
                auto& a = *use.allocation;
                const auto& d = a.description();
                const auto bytes = d.metal_reported_bytes.value_or(d.declared_bytes);
                if (a.mObservedGeneration != use.generation)
                {
                    a.mObservedGeneration = use.generation;
                    a.mObservedFrame = a.mObservedMain = a.mObservedTx = 0;
                }
                const bool fresh = audit && audit->transaction != a.mObservedTx;
                if (fresh) a.mObservedTx = audit->transaction;
                if (a.mImageDevice)
                {
                    if (observe_time)
                    {
                        age(a,use,sample,bytes);
                        if (fresh && a.mSecondary) sample->tx_secondary+=bytes;
                    }
                    if (audit) audit->add(a.identity(), use.generation, bytes, PI::planned);
                    ++sample->images;
                    sample->bytes += bytes;
                    if (!a.mObservedFrame || sample->frame > a.mObservedFrame + 120) sample->cold += bytes;
                    if (a.mObservedMain && sample->frame <= a.mObservedMain + 120) sample->shared += bytes;
                    if (fresh) { sample->new_bytes += bytes; ++sample->new_images; }
                    a.mObservedFrame = std::max(a.mObservedFrame, sample->frame);
                    if (sample->main) a.mObservedMain = a.mObservedFrame;
                }
                else if (d.kind == Kind::texture)
                {
                    sample->other += bytes;
                    if (fresh) sample->new_other += bytes;
                }
                else
                {
                    sample->buffers += bytes;
                    if (fresh) sample->new_buffers += bytes;
                }
            }
        }
        sample->stats = mStats;
        sample->count = 0;
        const auto limit = detailed ? 64u : 4u;
        const auto scanned = std::min<std::size_t>(mUses.size(), 256);
        for (std::size_t i = 0; i < scanned && sample->count < limit; ++i)
        {
            const auto& use = mUses[i];
            if (!(detailed && i < 16) && !(use.access & 2u)) continue;
            sample->uses[sample->count++] = {use.allocation->identity(), use.generation,
                use.first_pass, use.last_pass, use.access, use.pass_kinds,
                static_cast<unsigned>(use.allocation->description().kind)};
        }
    }
    if (texture && mState->study && !mState->study->failure.load())
    {
        mPendingTexture = texture;
        texture->epoch = mState->study->epoch;
        if (probeFace && !mStats.opaque && mState->study->published)
        {
            mTextureReader = mState->study->published;
            ++mTextureReader->readers;
            texture->set = mTextureReader.get();
        }
    }
    mSubmitting = true; advanceReadEpoch(); return true;
}
bool Command::submitted(std::uint64_t serial) noexcept
{
    std::lock_guard lock(mState->mutex);
    if (!serial || !mSubmitting || mStats.submitted) return false;
    mStats.submitted = true; mStats.submission_serial = serial;
    advanceReadEpoch();
    // A very short native command may complete before commit() returns. Its
    // callback has already retired these uses; do not resurrect or subtract twice.
    if (mStats.retired) return true;
    if (mPendingTexture && mState->study) mState->study->observe(*this);
    mPendingTexture = nullptr;
    if (mStats.opaque)
    {
        --mState->stats.opaque_uncommitted_commands;
        ++mState->stats.opaque_submitted_commands;
    }
    for (auto& use : mUses)
    {
        --use.allocation->mUncommitted; --mState->stats.uncommitted_uses;
        if (use.allocation->mUncommitted == 0) use.allocation->mUncommittedOwner = 0;
        ++use.allocation->mSubmitted; ++mState->stats.submitted_uses;
        if (use.access & 2u)
        { --use.allocation->mUncommittedWrites; ++use.allocation->mSubmittedWrites; }
    }
    return true;
}
void Command::retire(Outcome outcome) noexcept
{
    // Destroy backing leases after releasing the registry lock: an allocation
    // may be the final owner and its destructor updates this same registry.
    std::shared_ptr<TextureSet> reader;
    decltype(mUses) retired;
    decltype(mIndex) retired_index;
    {
        std::lock_guard lock(mState->mutex);
        if (mStats.retired) return;
        // A completion can win the race with submitted(). Observe once,
        // under the same registry lock, before the registered uses disappear.
        if (mPendingTexture && mState->study && outcome != Outcome::abandoned)
            mState->study->observe(*this);
        mPendingTexture = nullptr;
        if (outcome == Outcome::error && mState->study)
            mState->study->invalidate(TexturePolicy::gpu);
        reader = std::move(mTextureReader);
        if (reader) --reader->readers;
        mStats.retired = true;
        advanceReadEpoch();
        --mState->stats.active_commands;
        if (mStats.opaque && !mStats.submitted) --mState->stats.opaque_uncommitted_commands;
        if (mStats.opaque && mStats.submitted) --mState->stats.opaque_submitted_commands;
        for (auto& use : mUses)
        {
            if (mStats.submitted)
            {
                --use.allocation->mSubmitted; --mState->stats.submitted_uses;
                if (use.access & 2u) --use.allocation->mSubmittedWrites;
            }
            else
            {
                --use.allocation->mUncommitted; --mState->stats.uncommitted_uses;
                if (use.allocation->mUncommitted == 0) use.allocation->mUncommittedOwner = 0;
                if (use.access & 2u) --use.allocation->mUncommittedWrites;
            }
        }
        if (outcome == Outcome::completed) ++mState->stats.completed_commands;
        else if (outcome == Outcome::error) ++mState->stats.errored_commands;
        else ++mState->stats.abandoned_commands;
        retired.swap(mUses);
        retired_index.swap(mIndex);
    }
}
CommandStats Command::stats() const noexcept
{ std::lock_guard lock(mState->mutex); auto result = mStats; result.active_pass = mActivePass; return result; }
void Command::invalidate() noexcept
{ std::lock_guard lock(mState->mutex); mStats.valid = false; advanceReadEpoch(); }
Plan::Plan() : mState(std::make_shared<State>()) {}
View Plan::allocate(Description d, std::shared_ptr<const void> owner, const void* native_identity)
{
    bool fail_allocation = false;
    {
        std::lock_guard lock(mState->mutex);
        fail_allocation = std::exchange(mState->fail_next_allocation, false);
    }
    // Both the record and shared control block are created outside the
    // registry lock. Failed shared_ptr construction deletes its raw record;
    // that unregistered record must neither lock nor subtract a live charge.
    auto pending = std::unique_ptr<Allocation>(new Allocation(mState, d, std::move(owner), native_identity));
    if (fail_allocation) throw std::bad_alloc();
    std::shared_ptr<Allocation> allocation(pending.release());
    {
        std::lock_guard lock(mState->mutex);
        const auto& s = mState->stats;
        if (!mState->next_identity || !room(s.backing_creations, 1) ||
            (d.origin == Origin::viewer_owned && d.memoryless && !room(s.memoryless_declared_bytes, d.declared_bytes)) ||
            (d.origin == Origin::viewer_owned && !d.memoryless &&
             (!room(s.owned_declared_bytes, d.declared_bytes) ||
              (d.metal_reported_bytes && !room(s.owned_metal_reported_bytes, *d.metal_reported_bytes))))) return {};
        allocation->mIdentity = mState->next_identity;
        allocation->mRegistered = true;
        ++mState->next_identity; addDescription(mState->stats, d);
    }
    return View(std::move(allocation));
}
bool Plan::containsCurrent(const View& view) const noexcept
{
    std::lock_guard lock(mState->mutex);
    return view.mAllocation && view.mAllocation->mState == mState &&
        view.mGeneration == view.mAllocation->mGeneration;
}
std::shared_ptr<Command> Plan::command() { return std::shared_ptr<Command>(new Command(mState)); }
Stats Plan::stats() const noexcept { std::lock_guard lock(mState->mutex); return mState->stats; }
void Plan::failNextAllocationForTesting() noexcept
{ std::lock_guard lock(mState->mutex); mState->fail_next_allocation = true; }
}

namespace ALMetalResourcePlanning
{
namespace TP = TexturePolicy;
bool TextureStudy::start(Plan& plan, const std::shared_ptr<TextureStudy>& self) noexcept
{
    auto& registry = *plan.mState;
    std::lock_guard lock(registry.mutex);
    if (!device || epoch || self.get() != this || registry.study ||
        registry.texture_epoch == std::numeric_limits<unsigned>::max()) return false;
    epoch = ++registry.texture_epoch;
    registry.study = self;
    return true;
}
void TextureStudy::changed(Allocation& allocation, unsigned reason) noexcept
{
    if (allocation.mStudyEpoch != epoch)
    {
        if (!learning || allocation.mImageDevice != device || reason != TP::rollover) return;
        // A generation issued during training disqualifies even a first sighting.
        allocation.mStudyEpoch = epoch;
        allocation.mStudySlot = TP::histories;
        return;
    }
    if (allocation.mStudySlot >= observed) return;
    auto& h = records[allocation.mStudySlot].history;
    h.rejected = true;
    if (h.selected) invalidate(reason);
}
void TextureStudy::observe(Command& command) noexcept
{
    auto& batch = *command.mPendingTexture;
    if (batch.epoch != epoch || failure.load()) return;
    const bool scene = bool(command.probeFace) && !command.mStats.opaque;
    for (const auto& use : command.mUses)
    {
        auto& a = *use.allocation;
        if (a.mImageDevice != device) continue;
        if (a.mStudyEpoch != epoch)
        {
            if (observed >= records.size()) { invalidate(TP::overflow); return; }
            a.mStudyEpoch = epoch;
            a.mStudySlot = observed++;
            records[a.mStudySlot].allocation = use.allocation;
        }
        if (a.mStudySlot >= observed) continue;
        auto& h = records[a.mStudySlot].history;
        const auto size = *a.mDescription.metal_reported_bytes;
        const bool shader = use.access == 1 && (use.pass_kinds & ~3u) == 0 &&
            use.generation == a.mGeneration && !a.mUncommittedWrites && !a.mSubmittedWrites;
        const bool returning = h.observe(use.generation, batch.stamp, shader,
                                         scene && !command.probeFace.radiance, learning);
        if (h.selected && h.rejected) invalidate(TP::write);
        if (scene)
        {
            ++batch.images;
            batch.bytes += size;
            if (returning) batch.old += size;
            if (h.main && batch.frame >= h.main && batch.frame-h.main <= 3) batch.recentMain += size;
            if (h.selected)
            {
                ++batch.selected;
                batch.selectedBytes += size;
                if (returning) batch.selectedOld += size;
            }
        }
        if (batch.main) h.main = batch.frame;
    }
}
void TextureStudy::freeze(Plan& plan) noexcept
{
    std::lock_guard lock(plan.mState->mutex);
    if (plan.mState->study.get() != this || !learning) { invalidate(TP::scene); return; }
    learning = false;
    eligible = observed; // number of records at cutoff, including disqualifications
}
void TextureStudy::select(Plan& plan, bool retain, std::FILE* report) noexcept
{
    // Do not release even a temporary Allocation while holding State::mutex.
    // The last strong reference can run its destructor and reacquire that lock.
    const auto cutoff = eligible;
    eligible = 0;
    for (unsigned i=0; i<cutoff && !failure.load(); ++i)
    {
        auto a = records[i].allocation.lock();
        std::lock_guard lock(plan.mState->mutex);
        const auto& h = records[i].history;
        if (!a || h.rejected || !a->mAliases || !h.generation) { ++rejected; continue; }
        ++eligible;
        if (h.returns < 2) continue;
        if (ranked == ranking.size()) { invalidate(TP::overflow); return; }
        ranking[ranked++] = {a->identity(), *a->description().metal_reported_bytes, h.returns, i};
    }
    std::sort(ranking.begin(), ranking.begin()+ranked);
    bool prefix = true;
    if (report) std::fprintf(report,"epoch,rank,backing_identity,generation,allocated_bytes,returns,selected,retained,valid\n");
    for (unsigned i=0; i<ranked && !failure.load(); ++i)
    {
        const auto& key = ranking[i];
        auto& record = records[key.slot];
        auto a = record.allocation.lock();
        bool valid, selected = false;
        N generation;
        {
            std::lock_guard lock(plan.mState->mutex);
            generation = record.history.generation;
            valid = a && plan.mState->study.get() == this && a->mState == plan.mState &&
                a->mImageDevice == device && a->mStudyEpoch == epoch && a->mStudySlot == key.slot &&
                a->identity() == key.identity && a->mGeneration == generation && !record.history.rejected &&
                a->mNativeOwner && a->mNativeIdentity && a->mAliases && !a->mUncommittedWrites &&
                !a->mSubmittedWrites && a->description().metal_reported_bytes == key.bytes;
            if (!valid) ++rejected;
            else if (prefix)
            {
                prefix = selected = selection.take(key.bytes);
                if (selected && retain)
                {
                    leases[selection.count-1] = {a->mNativeOwner, a->mNativeIdentity};
                    record.history.selected = true;
                }
            }
        }
        if (report) std::fprintf(report,"%u,%u,%llu,%llu,%llu,%u,%d,%d,%d\n",epoch,i+1,
            (unsigned long long)key.identity,(unsigned long long)generation,(unsigned long long)key.bytes,
            key.returns,selected,selected && retain,valid);
    }
    if (!selection.count) invalidate(TP::empty);
}
bool TextureStudy::publish(Plan& plan, const std::shared_ptr<TextureSet>& set) noexcept
{
    std::lock_guard lock(plan.mState->mutex);
    if (plan.mState->study.get()!=this || failure.load() || published || !set ||
        learning || !selection.count || !leases[0].owner) return false;
    published = set;
    return true;
}
void TextureStudy::stop(Plan& plan, bool release) noexcept
{
    std::shared_ptr<TextureSet> retired;
    std::lock_guard lock(plan.mState->mutex);
    if (plan.mState->study.get() != this) return;
    retired = std::move(published);
    if (release) plan.mState->study.reset();
}
}
