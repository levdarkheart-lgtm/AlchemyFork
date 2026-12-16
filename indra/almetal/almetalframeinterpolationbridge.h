/**
 * @file almetalframeinterpolationbridge.h
 * @brief Existing-owner bridge for the default-off interpolation experiment.
 * Copyright (C) 2026, Alchemy Viewer Project
 * SPDX-License-Identifier: LGPL-2.1-only
 */
#pragma once
#include "almetalframeinterpolationpacket.h"
#include "almetalpairedpresentationpolicy.h"
#include "almetalsurface.h"
#include <functional>

struct ALMetalInterpolationUIReplay
{
    std::shared_ptr<const void> lifetime;
    ALMetalPixelFormat depth_format = ALMetalPixelFormat::invalid;
    const char* unavailable_reason = "ordered UI replay is unavailable";
};

class ALMetalFrameInterpolationBridge
{
public:
    explicit ALMetalFrameInterpolationBridge(const ALMetalDevice&);
    ~ALMetalFrameInterpolationBridge();
    // Must run after the UI encoder ends and any required producer R copy,
    // before the optional generated copy is finalized.
    // false means partial native encoding may exist: abandon the command.
    // Compatible generic packets without display admission omit optional FX;
    // their next motion predecessor may require generation-only reseeding.
    bool encode(ALMetalSurface&, ALMetalCommandBuffer&, const ALMetalTexture& composited_ui,
                const ALMetalFrameInterpolationPacket*, std::string*, bool display_admitted = true,
                ALMetalDeferredPresenter::Ticket* presentation_ticket = nullptr,
                const ALMetalInterpolationUIReplay* ui_replay = nullptr);
    // Present-ready only. A post-budget-gap MetalFX output is ingested into
    // history without exposing a midpoint older than an intervening real UI.
    const ALMetalTexture* generated() const noexcept;
    double halfInterval() const noexcept;
    // Real UI readiness uses the Surface's Core Animation clock. Source keys
    // describe retained world content, independently of UI redraw frame IDs.
    ALMetalRealPresentationSchedule presentationSchedule() const;
    std::shared_ptr<const void> presentationOwner() const noexcept;
    // Copies need only the generated target, not input motion/world/credit.
    std::shared_ptr<const ALMetalRenderTarget> generatedOwner() const noexcept;
    ALMetalSurface::PairObserver pairObserver();
    std::function<void(double)> presentedHandler(bool generated);
    // A committed real-only omission creates a display gap only when its real
    // image actually entered the bounded presentation owner.
    void settle(bool committed, const std::string* failure = nullptr,
                bool presentation_admitted = true) noexcept;
    ALMetalFrameInterpolationStatus status() const;
private:
    // Only the UI producer may finish its unpublished generated color/depth.
    // Presentation consumers continue to receive a const target lease.
    ALMetalRenderTarget* generatedUIOutput(ALMetalCommandBuffer&) noexcept;
    friend class ALMetalUIRenderer;
    struct Impl;
    std::unique_ptr<Impl> mImpl;
};
