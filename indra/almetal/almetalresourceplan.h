/**
 * @file almetalresourceplan.h
 * @brief Native backing identity, command uses and ordered reuse authority.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#pragma once

#include <atomic>
#include <cstdint>
#include <memory>
#include <optional>
#include <unordered_map>
#include <vector>

namespace ALMetalResourcePlanning
{
enum class Kind { buffer, texture, staging_buffer, indirect_commands };
enum class Origin { viewer_owned, external_unknown };
enum class Access : unsigned { read = 1, write = 2, read_write = 3 };
enum class Pass { render = 1, compute = 2, blit = 4, present = 8, readback = 16 };
enum class Outcome { completed, error, abandoned };
struct Description
{
    Kind kind = Kind::buffer;
    Origin origin = Origin::viewer_owned;
    bool memoryless = false;
    std::uint64_t declared_bytes = 0;
    std::optional<std::uint64_t> metal_reported_bytes;
};
struct Stats
{
    // Unique backing LEASES, not wrappers, logical admission debts, or physical
    // resident UMA. Driver currentAllocatedSize remains a separate metric.
    std::uint64_t owned_backings = 0, owned_declared_bytes = 0;
    std::uint64_t owned_metal_reported_bytes = 0, owned_unknown_metal_sizes = 0;
    std::uint64_t owned_unknown_declared_bytes = 0;
    std::uint64_t memoryless_backings = 0, memoryless_declared_bytes = 0;
    std::uint64_t external_unknown_records = 0;
    std::uint64_t backing_creations = 0, backing_retirements = 0;
    std::uint64_t logical_aliases = 0, active_commands = 0;
    std::uint64_t uncommitted_uses = 0, submitted_uses = 0;
    std::uint64_t opaque_uncommitted_commands = 0;
    std::uint64_t opaque_submitted_commands = 0;
    std::uint64_t completed_commands = 0, errored_commands = 0, abandoned_commands = 0;
};
struct CommandStats
{
    // Resource counts are distinct (backing, logical generation) uses; they
    // must not be added to Plan::Stats unique backing allocation bytes.
    std::uint64_t resources = 0, read_resources = 0, write_resources = 0;
    std::uint64_t passes = 0, active_pass = 0, submission_serial = 0;
    bool opaque = false, submitted = false, retired = false, valid = true;
};
// Bounded scalar observations only. Neither leases nor pointers leave the
// existing submission lock. An absent sample must never imply an absent use.
struct SubmissionSample
{
    struct Use
    {
        std::uint64_t identity, generation, first_pass, last_pass;
        unsigned access, pass_kinds, kind;
    };
    CommandStats stats;
    std::uint64_t count = 0;
    Use uses[64];
    std::uint64_t frame = 0, images = 0, bytes = 0, cold = 0, shared = 0, buffers = 0,
        other = 0, new_bytes = 0, new_other = 0, new_buffers = 0, new_images = 0;
    std::uint64_t secondary=0, cold_original=0, cold_secondary=0, first=0, first_secondary=0,
        tx_secondary=0, tx_cold=0, tx_cold_secondary=0, shared_ns_bytes=0, secondary_count=0;
    bool main = false;
};
struct State;
struct TextureStudy;
struct TextureSet;
struct TextureUse;
struct ProbeFace
{
    std::uint64_t transaction = 0, probe = 0;
    unsigned face = 0;
    bool radiance = false;
    explicit operator bool() const noexcept { return transaction && probe && face < 6; }
};
class View;
class Command;
class Plan;

// Creation metadata only. Never copy a native reference into the census.
struct CensusInfo
{
    std::uint64_t time = 0, family = 0, dimensions = 0, shape = 0;
    std::uint64_t texture = 0, options = 0, mode = 0;
};

class Allocation final
{
public:
    ~Allocation();
    std::uint64_t identity() const noexcept { return mIdentity; }
    const Description& description() const noexcept { return mDescription; }
private:
    Allocation(std::shared_ptr<State>, Description, std::shared_ptr<const void>, const void*);
    std::shared_ptr<State> mState;
    Description mDescription;
    // Optional actual native backing owner. Never retains a command or viewer
    // owner; command-use leases keep this owner through native retirement.
    std::shared_ptr<const void> mNativeOwner;
    const void* mNativeIdentity = nullptr;
    std::uint64_t mIdentity = 0, mGeneration = 1, mAliases = 0;
    std::uint64_t mUncommitted = 0, mSubmitted = 0;
    std::uint64_t mUncommittedOwner = 0;
    // Last recorded use, guarded by State::mutex. Valid only while the named
    // command is still uncommitted; command identities are never reused.
    std::uint64_t mLastCommand = 0, mLastGeneration = 0;
    std::uint32_t mLastIndex = 0;
    std::uint64_t mUncommittedWrites = 0, mSubmittedWrites = 0;
    bool mRegistered = false;
    bool mReported = false;
    CensusInfo mCensus;
    // Private diagnostic stamps. Access under the same plan lock as mUses.
    std::uint64_t mObservedGeneration = 0, mObservedFrame = 0, mObservedMain = 0, mObservedTx = 0;
    friend struct TextureStudy;
    const void* mImageDevice = nullptr;
    std::uint64_t mLastUseNs=0, mLastMainNs=0, mLastColdTx=0, mAgeGeneration=0;
    bool mSecondary=false;
    std::uint32_t mStudyEpoch = 0, mStudySlot = 0;
    void reportBacking() noexcept;
    friend class View;
    friend class Command;
    friend class Plan;
};

// A CPU-visible logical alias. Shader-format views within one typed wrapper
// share this value; retainSharedBacking copies it into an independent alias.
class View final
{
public:
    View() = default;
    View(const View&);
    View& operator=(const View&);
    View(View&&) noexcept;
    View& operator=(View&&) noexcept;
    ~View();
    explicit operator bool() const noexcept { return bool(mAllocation); }
    std::uint64_t identity() const noexcept;
    // Factory-captured native backing, for validating a declared import or
    // format view. It grants no encoding permission and owns no extra lease.
    const void* nativeIdentity() const noexcept;
    std::uint64_t backingBytes() const noexcept
    {
        if (!mAllocation) return 0;
        const auto& d = mAllocation->description();
        return d.metal_reported_bytes.value_or(d.declared_bytes);
    }
    void markImageSource(const void* device, bool secondary=false) noexcept;
    void observeCreation(const CensusInfo&) noexcept;
    std::uint64_t generation() const noexcept { return mGeneration; }
    bool canIssueGeneration(const std::shared_ptr<Command>& current = {}) const noexcept;
    // CPU writes cannot use same-queue ordering: every recorded native user
    // must actually retire, including submitted opaque commands. False for an
    // absent view or independent CPU alias. This query does not reserve a
    // writer lease; the caller must exclude new CPU/encoder admissions until
    // its write ends (e.g. exclusive render-owner access to a retired store).
    bool canWriteFromCPU() const noexcept;
    bool issueGeneration(const std::shared_ptr<Command>& current = {}) noexcept;
    // A synchronous same-queue readback may settle submitted writers. It
    // cannot submit somebody else's uncommitted or unknown native producer.
    // This certifies queue/lifetime readiness, NOT successful output contents;
    // existing producer command/publication status remains authoritative.
    bool canReadAfterQueueBarrier() const noexcept;
private:
    explicit View(std::shared_ptr<Allocation>);
    void release() noexcept;
    bool mayIssueGeneration(const std::shared_ptr<Command>&) const noexcept;
    std::shared_ptr<Allocation> mAllocation;
    std::uint64_t mGeneration = 0;
    friend class Plan;
    friend class Command;
};

// One native command's exact uses. Encoding is owner-thread work; completion
// may retire concurrently. No command creation serial establishes queue order.
class Command final
{
public:
    enum class ReadUseResult { failed, recorded, cached };
    // One encoder-owner-thread cache. Weak registry identity prevents address
    // ABA; a matching command epoch proves its recorded-use map still pins the
    // exact allocation ticket. No native/View lease or weak ref changes on an
    // ordinary index change. Not shared between concurrent encoders.
    class ReadUseCache final
    {
    public:
        ReadUseCache() = default;
    private:
        std::weak_ptr<State> registry;
        const Allocation* allocation = nullptr;
        std::uint64_t command = 0, generation = 0, epoch = 0;
        friend class Command;
    };
    ~Command();
    std::uint64_t beginPass(Pass);
    bool endPass(std::uint64_t) noexcept;
    bool use(const View&, Access);
    ReadUseResult useCachedRead(const View&, ReadUseCache&);
    void markOpaque() noexcept;
    void invalidate() noexcept;
    // Set on the encoding owner before publication. This observer is separate
    // from pass registration (which can also include present and opaque work).
    struct EncoderObservation
    {
        using Clock = std::uint64_t (*)() noexcept;
        Clock clock = nullptr, thread = nullptr;
        std::uint64_t first = 0, last = 0, first_thread = 0, begins = 0, ends = 0;
        void begin() noexcept
        {
            if (!clock) return;
            if (!begins++) { first_thread = thread(); first = clock(); }
        }
        void end() noexcept
        {
            if (clock) { last = clock(); ++ends; }
        }
    };
    EncoderObservation encoderObservation;
    ProbeFace probeFace;
    bool prepareSubmit(SubmissionSample* sample = nullptr, bool detailed = false,
                       std::uint64_t census_id = 0, TextureUse* texture = nullptr) noexcept;
    bool submitted(std::uint64_t actual_queue_serial) noexcept;
    void retire(Outcome) noexcept;
    CommandStats stats() const noexcept;
private:
    explicit Command(std::shared_ptr<State>);
    bool useLocked(const View&, unsigned access);
    void advanceReadEpoch() noexcept;
    struct Key
    {
        std::uint64_t identity, generation;
        bool operator==(const Key&) const = default;
    };
    struct Hash { std::size_t operator()(const Key&) const noexcept; };
    struct Use
    {
        // Append this owner only for a new allocation/generation key.
        // Existing uses update access/pass state without shared ownership churn.
        Use(const std::shared_ptr<Allocation>& backing, std::uint64_t generation_, std::uint64_t pass)
        : allocation(backing), generation(generation_), first_pass(pass), last_pass(pass) {}
        std::shared_ptr<Allocation> allocation;
        std::uint64_t generation = 0;
        std::uint16_t access = 0, pass_kinds = 0;
        std::uint32_t registrations = 0;
        std::uint64_t first_pass = 0, last_pass = 0;
    };
    std::shared_ptr<State> mState;
    std::vector<Use> mUses;
    // Built only when another open command also uses one of our allocations.
    std::unordered_map<Key, std::uint32_t, Hash> mIndex;
    bool mIndexed = false;
    bool mCensusEnabled = false;
    std::uint64_t mCachedReads = 0;
    CommandStats mStats;
    std::uint64_t mActivePass = 0;
    unsigned mPassKind = 0;
    friend struct TextureStudy;
    TextureUse* mPendingTexture = nullptr; // protected by State, only through native commit
    std::shared_ptr<TextureSet> mTextureReader;
    bool mSubmitting = false;
    std::uint64_t mIdentity = 0;
    // Release stores publish every transition that can end the cached read's
    // active-pass/retention proof. Zero permanently disables hits on overflow.
    std::atomic<std::uint64_t> mReadEpoch{1};
    friend class Plan;
    friend class View;
};

class Plan final
{
public:
    Plan();
    View allocate(Description, std::shared_ptr<const void> native_owner = {},
                  const void* native_identity = nullptr);
    bool containsCurrent(const View&) const noexcept;
    std::shared_ptr<Command> command();
    Stats stats() const noexcept;
    // One-shot allocation exception seam, independent of the native allocator.
    // Normal devices never arm this; ownership must remain transactional.
    void failNextAllocationForTesting() noexcept;
    friend struct TextureStudy;
private:
    std::shared_ptr<State> mState;
};
}
