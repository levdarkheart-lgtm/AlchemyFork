/** Bounded deferred drawable acquisition/copy owner. SPDX-License-Identifier: LGPL-2.1-only */
#pragma once
#include "almetalresource.h"
#include "almetalpairedpresentationpolicy.h"
#include <functional>

struct ALMetalSurfaceInfo;
struct ALMetalSurfacePairEvent;

class ALMetalDeferredPresenter final
{
    struct State;
public:
    enum class Result { queued, skipped, failed, unsupported };
    struct Stats
    {
        std::uint64_t queued = 0, skipped = 0, stale = 0, cancelled = 0;
        // Compatibility totals count transactions: required R submission,
        // then retirement of all submitted reads/optional work for that R.
        std::uint64_t copy_submitted = 0, copy_completed = 0;
        std::uint64_t real_copy_submitted = 0, real_copy_completed = 0;
        std::uint64_t generated_copy_submitted = 0, generated_copy_completed = 0, generated_closed = 0;
        std::uint64_t producer_real_copies = 0, producer_generated_copies = 0, fallback_real_copies = 0;
        std::uint64_t real_gpu_readiness = 0, generated_gpu_readiness = 0;
        std::uint32_t prefetched_available = 0, pending_slots = 0;
        double real_readiness_seconds = 0., generated_readiness_seconds = 0.;
        std::uint64_t unassigned_acquire_samples = 0;
        double unassigned_acquire_seconds = 0.;
        // Cumulative observed intervals in seconds, with distinct sample
        // populations. Producer GPU time is nested within producer wall time;
        // slot residence contains all phases and is not an additive component.
        std::uint64_t producer_wall_samples = 0, producer_gpu_samples = 0;
        std::uint64_t ready_wait_samples = 0, generated_acquire_samples = 0, real_acquire_samples = 0;
        std::uint64_t copy_wall_samples = 0, copy_gpu_samples = 0, slot_residence_samples = 0;
        double producer_wall_seconds = 0., producer_gpu_seconds = 0., ready_wait_seconds = 0.;
        double generated_acquire_seconds = 0., generated_acquire_max_seconds = 0.;
        double real_acquire_seconds = 0., real_acquire_max_seconds = 0.;
        double copy_wall_seconds = 0., copy_gpu_seconds = 0., slot_residence_seconds = 0.;
    };
    class GenerationControl
    {
    public:
        void close(bool selected = false) const noexcept;
    private:
        std::weak_ptr<State> mState;
        unsigned mSlot = 0;
        std::uint64_t mSerial = 0;
        friend struct State;
    };
    enum class CopyStage { realSubmitted, generatedSubmitted, realCompleted, generatedCompleted, producerCompleted, retired };
    struct Ready
    {
        // Borrowed only for this callback; receiver must retain native drawables.
        CopyStage stage = CopyStage::realCompleted;
        bool success = true, all_reads_retired = false;
        bool gpu_readiness_proven = false, producer_complete = false;
        std::uint32_t native_command_status = 0;
        std::int64_t native_error_code = 0;
        std::shared_ptr<void> presentation;
        GenerationControl generation_control;
        void* generated = nullptr;
        void* real = nullptr;
        std::uint64_t epoch = 0, generation = 0;
        double half_interval = 0., gpu_start = 0., gpu_end = 0., completed_at = 0.;
        std::function<void(const ALMetalSurfacePairEvent&)> pair_observer;
        std::function<void(double)> real_observer;
    };
    using Current = std::function<bool(std::uint64_t, std::uint64_t)>;
    using Completed = std::function<void(Ready)>;
    using GeneratedCurrent = std::function<bool(const std::shared_ptr<void>&)>;
    class Ticket final
    {
    public:
        Ticket() = default;
        ~Ticket();
        Ticket(const Ticket&) = delete;
        Ticket& operator=(const Ticket&) = delete;
        // A reservation is not a GPU writer. A skipped Surface finalization
        // must still abandon it even if the unrelated UI producer committed.
        void submitted() noexcept;
        bool producerRealCopyPrepared() const noexcept { return mProducerReal; }
        double readyHostTime() const noexcept { return mReadyHostTime; }

    private:
        std::shared_ptr<State> mState;
        std::shared_ptr<void> mPresentation;
        std::shared_ptr<const ALMetalCommandCompletion> mProducer;
        std::uint32_t mSlot = 0;
        std::uint64_t mSerial = 0;
        bool mSubmitted = false, mPrepared = false, mProducerReal = false, mGeneratedReserved = false;
        double mReadyHostTime = 0.;
        friend class ALMetalDeferredPresenter;
        friend class ALMetalSurface;
    };

    static std::unique_ptr<ALMetalDeferredPresenter> create(
        const ALMetalDevice&, void* native_layer, const ALMetalSurfaceInfo&,
        Current, Completed, std::string*, GeneratedCurrent = {});
    ~ALMetalDeferredPresenter();
    // Main-only capacity hint. The worker only retires slots; reservation is
    // still required before optional encoding. Neither call waits for a slot.
    bool hasCapacity() const noexcept;
    Result reserve(Ticket&, std::string*);
    Result prepareReal(ALMetalCommandBuffer&, const ALMetalTexture&, Ticket&, std::string*);
    bool reserveGenerated(Ticket&) noexcept;
    bool acquisitionInFlight() const noexcept;
    // Main-only, never waits for a slot/drawable. prepareReal encodes an
    // already-prefetched R copy in the original producer, or an immutable
    // fallback snapshot. capture finalizes metadata and optional G after FX.
    // CPU-confirmed submission wakes fallback copying; actual GPU event/command
    // proof gates issue, and whole-producer completion retains all read leases.
    // One-call callers prepare and finalize together for source compatibility.
    Result capture(ALMetalCommandBuffer& producer, const ALMetalTexture& real_ui,
        std::shared_ptr<const ALMetalRenderTarget> generated, double half_interval,
        std::uint64_t epoch, std::uint64_t generation,
        std::function<void(const ALMetalSurfacePairEvent&)>, std::function<void(double)>, Ticket&, std::string*,
        const ALMetalRealPresentationSchedule& = {}, std::shared_ptr<void> presentation = {});
    Stats stats() const noexcept;
    bool isIdle() const noexcept;
    bool isStopped() const noexcept;
    void stop() noexcept;
private:
    explicit ALMetalDeferredPresenter(std::shared_ptr<State>);
    std::shared_ptr<State> mState;
};
