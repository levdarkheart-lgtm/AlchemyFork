/**
 * @file almetalsurface.h
 * @brief SDL-window Cocoa overlay and CAMetalLayer drawable lifecycle.
 *
 * $LicenseInfo:firstyear=2026&license=viewerlgpl$
 * Alchemy Viewer Source Code
 * Copyright (C) 2026, Alchemy Viewer Project
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation;
 * version 2.1 of the License only.
 * $/LicenseInfo$
 */

#pragma once

#include "almetaldevice.h"
#include "almetaldeferredpresenter.h"
#include "almetalpresentedfps.h"

#include <cstdint>
#include <functional>
#include <memory>
#include <string>

struct SDL_Window;

enum class ALMetalSurfaceFormat
{
    bgra8_unorm,
    bgra8_unorm_srgb,
    bgr10_xr,
    rgba16_float,
};

struct ALMetalSurfaceConfig
{
    ALMetalSurfaceFormat format = ALMetalSurfaceFormat::bgra8_unorm;
    std::uint32_t maximum_drawable_count = 3;
    bool display_sync_enabled = true;
    bool framebuffer_only = true;
    bool allows_next_drawable_timeout = true;
    bool extended_dynamic_range = false;
    bool opaque = true;
};

struct ALMetalSurfaceInfo
{
    std::uint32_t width = 0;
    std::uint32_t height = 0;
    std::uint64_t generation = 0;
    ALMetalSurfaceFormat format = ALMetalSurfaceFormat::bgra8_unorm;
    std::uint32_t maximum_drawable_count = 0;
    bool display_sync_enabled = true;
    bool framebuffer_only = true;
    bool extended_dynamic_range = false;
    bool opaque = true;
};

// Current display headroom can remain 1 until an onscreen layer requests EDR.
// Potential headroom describes capability independently of activation. Values
// are relative to SDR reference white (1), not absolute display luminance.
struct ALMetalDisplayCapabilities
{
    std::uint64_t display_id = 0;
    bool known = false;
    bool application_suppressed = false;
    float current_headroom = 1.f;
    float potential_headroom = 1.f;
};

// Main-thread observation of this actual Cocoa window, never focus-based.
// Completion callbacks use the latest snapshot and report its age explicitly.
struct ALMetalPresentationVisibility
{
    bool known = false, window_visible = false, miniaturized = false;
    bool occluded = false, application_hidden = false, layer_attached = false;
    bool visible = false;
    double sampled_host_time = 0.;
    std::string reason;
};

enum class ALMetalSurfacePairEventKind
{
    scheduled, generatedPresented, realPresented, cancelled, gpuFailed, skipped, optionalExpired,
};

struct ALMetalSurfacePairEvent
{
    ALMetalSurfacePairEventKind kind = ALMetalSurfacePairEventKind::cancelled;
    std::uint64_t pair_id = 0, surface_generation = 0;
    std::uint64_t generated_drawable_id = 0, real_drawable_id = 0;
    // Copy-ready host observation, from a GPU-event notification or terminal
    // command callback. This is not whole-producer completion or GPU execution
    // cost; the typed readiness/producer flags distinguish those facts.
    double gpu_completion_time = 0., gpu_start_time = 0., gpu_end_time = 0., request_time = 0.;
    double generated_deadline = 0., real_deadline = 0., presented_time = 0.;
    ALMetalPresentationVisibility visibility;
    double visibility_age_seconds = 0.;
    std::uint32_t native_command_status = 0;
    std::int64_t native_error_code = 0;
    std::uint32_t expected_mask = 3, observed_mask = 0;
    double requested_real_deadline = 0., real_lateness = 0.;
    // Early shared-event proof has no whole-command GPU timestamps. If a fused
    // producer has completed, its timestamps cover that entire UI/FX command.
    bool gpu_readiness_proven = false, producer_complete = false;
    bool old_epoch = false;
    std::string reason;
};

class ALMetalDrawable final
{
public:
    ALMetalDrawable(const ALMetalDrawable&) = delete;
    ALMetalDrawable& operator=(const ALMetalDrawable&) = delete;
    ALMetalDrawable(ALMetalDrawable&&) = delete;
    ALMetalDrawable& operator=(ALMetalDrawable&&) = delete;
    ~ALMetalDrawable();
    // One imported identity per acquired drawable, shared by its color pass
    // and presentation. Platform backing bytes remain explicitly unknown.
    bool prepareResourceUse(const ALMetalDevice& device, std::string* error = nullptr);
    const ALMetalResourcePlanning::View& resourceView() const noexcept;

    // Non-owning Objective-C handles, valid for this drawable's lifetime.
    void* nativeHandle() const noexcept;
    void* nativeTexture() const noexcept;
    std::uint32_t width() const noexcept;
    std::uint32_t height() const noexcept;
    std::uint64_t generation() const noexcept;
    bool wasPresented() const noexcept;

private:
    struct Impl;
    explicit ALMetalDrawable(std::unique_ptr<Impl> impl);
    std::unique_ptr<Impl> mImpl;

    friend class ALMetalSurface;
};

class ALMetalSurface final
{
public:
    ALMetalSurface(const ALMetalSurface&) = delete;
    ALMetalSurface& operator=(const ALMetalSurface&) = delete;
    ALMetalSurface(ALMetalSurface&&) = delete;
    ALMetalSurface& operator=(ALMetalSurface&&) = delete;
    ~ALMetalSurface();

    // Creation, mutation and destruction of the Cocoa overlay happen on the
    // main thread. Drawable acquisition and command encoding may happen elsewhere.
    static std::unique_ptr<ALMetalSurface> create(
        SDL_Window* window,
        const ALMetalDevice& device,
        const ALMetalSurfaceConfig& config = {},
        std::string* error = nullptr);

    const ALMetalSurfaceInfo& info() const noexcept;
    void* nativeLayer() const noexcept;

    // UI-thread query, sampled at the caller's existing low refresh cadence.
    // Collection is disabled when no FPS UI is visible. This never changes
    // display admission, history, completion retirement or presentation timing.
    double presentationFPS(bool enabled) noexcept;
    // Optional interval work runs only for a visible statistics view. Reuses
    // the same stored timestamps; native callbacks and frame pacing are unchanged.
    ALMetalPresentedFPS::Snapshot presentationStats(bool enabled,
        bool include_intervals = false,
        ALMetalPresentedFPS::IntervalHistory* history = nullptr) const noexcept;

    bool resizeFromWindow(std::string* error = nullptr);
    bool resize(std::uint32_t width, std::uint32_t height, std::string* error = nullptr);
    bool setDisplaySyncEnabled(bool enabled, std::string* error = nullptr);
    bool setOpaque(bool opaque, std::string* error = nullptr);

    // Main-thread query of this overlay's actual window screen. A missing
    // screen or invalid native values returns unknown with safe unit headroom.
    // There is no screen inventory/main-screen substitute or background poll.
    ALMetalDisplayCapabilities displayCapabilities() const;

    // Call before new frame acquisition, after the caller has settled pending
    // presentation work at a format transition. The caller owns eligibility and
    // SDR/automatic/requested policy. EDR means display-referred linear sRGB in
    // RGBA16Float; SDR retains encoded sRGB in BGRA8Unorm. Changing this coherent
    // descriptor invalidates older drawable and retained-color generations.
    bool setDisplayOutput(bool edr, std::string* error = nullptr);

    std::unique_ptr<ALMetalDrawable> nextDrawable(std::string* error = nullptr);

    // Encode presentation before committing. The command buffer and drawable
    // remain owned by the caller so completion/error state can be observed.
    bool present(
        ALMetalCommandBuffer& command_buffer,
        ALMetalDrawable& drawable,
        std::string* error = nullptr,
        double previous_minimum_duration = 0.,
        std::function<void(double)> presented_handler = {});

    // Real-only fallback after an experiment transition must not overtake an
    // already-issued paired tail. At an expired/absent tail, ordinary present
    // behavior is retained. The successful command may still arrive GPU-late.
    bool presentRealAfterPairs(ALMetalCommandBuffer& command_buffer,
        ALMetalDrawable& drawable, std::function<void(double)> presented_handler = {},
        std::string* error = nullptr);

    ALMetalPresentationVisibility presentationVisibility() const;
    // Cancel not-yet-issued pairs after a main-thread mode/toggle transition.
    // Native presentation requests already issued cannot be unscheduled.
    void cancelPendingPairs(const char* reason = "paired presentation disabled") noexcept;
    double lastPairedPresentationDeadline() const noexcept;
    double pairedPresentationTailSeconds() const noexcept;
    // Metal callbacks may outlive Surface and run concurrently. Pair identity
    // and timestamps, rather than observer delivery order, are authoritative.
    using PairObserver = std::function<void(const ALMetalSurfacePairEvent&)>;
    // Experimental conservative pacing: both copy writes belong to this
    // uncommitted command. Successful GPU completion publishes to a fixed-size
    // main-owner handoff and returns without waiting. The coalescing main wake
    // and visibility/acquisition pumps assign future host deadlines, generated
    // then real, separated by half_interval. Native issue/layer mutation is
    // main-only and holds no application state/event mutex. Drawable acquisition
    // can wait up to 100ms for an older submitted pair's handoff, never its own
    // unsubmitted command. This adds
    // latency and is not proof of actual display spacing. Main-only window
    // observations and generation cancellation outlive this Surface safely.
    // At most two pairs are retained. The source/backing owner ends at copy
    // GPU completion; native presentation ownership remains through callbacks.
    // A split producer must supply its native completion token, which is
    // checked without waiting before either copied image can be presented.
    // Normal real-only present() keeps its existing behavior.
    bool presentPair(ALMetalCommandBuffer& command_buffer,
        ALMetalDrawable& generated, ALMetalDrawable& real, double half_interval,
        std::shared_ptr<const void> consumers_owner, PairObserver observer,
        std::string* error = nullptr,
        std::shared_ptr<const ALMetalCommandCompletion> producer_completion = {});

    // Main-only nonblocking capture admission. Queued means the producer owns
    // an immutable UI snapshot write; it is NOT a copy/presentation submission.
    bool deferredPresentationHasCapacity() const noexcept;
    ALMetalDeferredPresenter::Result reserveDeferredPresentation(const ALMetalDevice&,
        ALMetalDeferredPresenter::Ticket&, std::string* error = nullptr);
    ALMetalDeferredPresenter::Result prepareDeferredRealPresentation(const ALMetalDevice&, ALMetalCommandBuffer&,
        const ALMetalTexture& real_ui, ALMetalDeferredPresenter::Ticket&, std::string* error = nullptr);
    bool displayCopiesAwaitingCommit() const noexcept;
    void pumpPresentationHandoff() noexcept;
    ALMetalDeferredPresenter::Result deferPresentation(const ALMetalDevice&, ALMetalCommandBuffer&,
        const ALMetalTexture& real_ui, std::shared_ptr<const ALMetalRenderTarget> generated,
        double half_interval, PairObserver, std::function<void(double)>,
        ALMetalDeferredPresenter::Ticket&, std::string* error = nullptr,
        const ALMetalRealPresentationSchedule& schedule = {});
    ALMetalDeferredPresenter::Stats deferredPresentationStats() const noexcept;
    void stopDeferredPresentation() noexcept;

private:
    struct Impl;
    ALMetalDeferredPresenter::Result prepareDeferredPresentation(const ALMetalDevice&, std::string*);
    bool presentWithTiming(ALMetalCommandBuffer&, ALMetalDrawable&, std::string*,
        double previous_minimum_duration, std::function<void(double)> presented_handler,
        double absolute_host_time);
    explicit ALMetalSurface(std::unique_ptr<Impl> impl, ALMetalSurfaceInfo info);
    std::unique_ptr<Impl> mImpl;
    ALMetalSurfaceInfo mInfo;
};
