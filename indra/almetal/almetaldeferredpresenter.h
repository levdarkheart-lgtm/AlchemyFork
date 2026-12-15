/** Bounded deferred drawable acquisition/copy owner. SPDX-License-Identifier: LGPL-2.1-only */
#pragma once
#include "almetalresource.h"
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
        std::uint64_t copy_submitted = 0, copy_completed = 0;
    };
    struct Ready
    {
        // Borrowed only for this callback; receiver must retain native drawables.
        void* generated = nullptr;
        void* real = nullptr;
        std::uint64_t epoch = 0, generation = 0;
        double half_interval = 0., gpu_start = 0., gpu_end = 0., completed_at = 0.;
        std::function<void(const ALMetalSurfacePairEvent&)> pair_observer;
        std::function<void(double)> real_observer;
    };
    using Current = std::function<bool(std::uint64_t, std::uint64_t)>;
    using Completed = std::function<void(Ready)>;
    class Ticket final
    {
    public:
        Ticket() = default;
        ~Ticket();
        Ticket(const Ticket&) = delete;
        Ticket& operator=(const Ticket&) = delete;
        void submitted() noexcept { mSubmitted = true; }
    private:
        std::shared_ptr<State> mState;
        std::shared_ptr<const ALMetalCommandCompletion> mProducer;
        std::uint32_t mSlot = 0;
        std::uint64_t mSerial = 0;
        bool mSubmitted = false;
        friend class ALMetalDeferredPresenter;
    };

    static std::unique_ptr<ALMetalDeferredPresenter> create(
        const ALMetalDevice&, void* native_layer, const ALMetalSurfaceInfo&,
        Current, Completed, std::string*);
    ~ALMetalDeferredPresenter();
    // Main-only, never waits for a slot/drawable. Producer owns all snapshot
    // writes. Only successful producer completion wakes the serial worker.
    Result capture(ALMetalCommandBuffer& producer, const ALMetalTexture& real_ui,
        std::shared_ptr<const ALMetalRenderTarget> generated, double half_interval,
        std::uint64_t epoch, std::uint64_t generation,
        std::function<void(const ALMetalSurfacePairEvent&)>, std::function<void(double)>, Ticket&, std::string*);
    Stats stats() const noexcept;
    bool isIdle() const noexcept;
    bool isStopped() const noexcept;
    void stop() noexcept;
private:
    explicit ALMetalDeferredPresenter(std::shared_ptr<State>);
    std::shared_ptr<State> mState;
};
