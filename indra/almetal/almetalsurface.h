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

#include <cstdint>
#include <memory>
#include <string>
#include <array>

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
    float current_headroom = 1.f;
    float potential_headroom = 1.f;
};

// Registration/submission are distinct from actual display. This bounded ring
// retains timing identities only; it owns no drawable or world/history state.
struct ALMetalPresentationSample
{
    std::uint64_t request = 0;
    double deadline = 0.;
    double target = 0.;
    double present_called = 0.;
    double presented = 0.;
};

struct ALMetalDisplayLinkStats
{
    std::uint64_t callbacks = 0;
    std::uint64_t superseded = 0;
    std::uint64_t expired = 0;
    std::uint64_t registered = 0;
    std::uint64_t deadline_misses = 0;
    std::uint64_t canceled = 0;
    std::uint64_t presented = 0;
    std::uint64_t dropped = 0;
    std::array<ALMetalPresentationSample, 256> samples{};
    std::uint32_t sample_count = 0;
    std::uint32_t next_sample = 0;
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
    // main thread. Ordinary drawable acquisition/encoding may happen elsewhere;
    // display-linked acquisition, registration and commit stay on the main thread.
    static std::unique_ptr<ALMetalSurface> create(
        SDL_Window* window,
        const ALMetalDevice& device,
        const ALMetalSurfaceConfig& config = {},
        std::string* error = nullptr);

    const ALMetalSurfaceInfo& info() const noexcept;
    void* nativeLayer() const noexcept;

    bool resizeFromWindow(std::string* error = nullptr);
    bool resize(std::uint32_t width, std::uint32_t height, std::string* error = nullptr);
    bool setDisplaySyncEnabled(bool enabled, std::string* error = nullptr);
    bool setOpaque(bool opaque, std::string* error = nullptr);

    // Main-thread owner. The private run-loop mode is explicitly serviced by
    // demand/acquisition, independent of SDL's callback-vs-poll event mode.
    // Disabled/VSync-off/suspended routes have no active link and use the
    // ordinary native layer path. No simulation runs in the delegate callback.
    bool setDisplayLinkEnabled(bool enabled, std::string* error = nullptr);
    bool setDisplayLinkSuspended(bool suspended, std::string* error = nullptr);
    bool displayLinkActive() const noexcept;
    bool hasPresentationDemand();
    // Fullscreen will/did boundaries on this surface's exact NSWindow also
    // retire demand, including unchanged pixel extents. They do not suspend
    // rendering while waiting for a matching transition-end notification.
    void invalidateDisplayLinkUpdates();
    ALMetalDisplayLinkStats displayLinkStats() const;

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

    std::unique_ptr<ALMetalDrawable> nextDrawable(std::string* error = nullptr,
                                               bool* demand_unavailable = nullptr);

    // Encode presentation before committing. The command buffer and drawable
    // remain owned by the caller so completion/error state can be observed.
    bool present(
        ALMetalCommandBuffer& command_buffer,
        ALMetalDrawable& drawable,
        std::string* error = nullptr);

private:
    bool updateDisplayLink(std::string* error);
    void stopWindowLifecycleObservation();
    void stopDisplayLink();
    void serviceDisplayLink();
    struct Impl;
    explicit ALMetalSurface(std::unique_ptr<Impl> impl, ALMetalSurfaceInfo info);
    std::unique_ptr<Impl> mImpl;
    ALMetalSurfaceInfo mInfo;
};
