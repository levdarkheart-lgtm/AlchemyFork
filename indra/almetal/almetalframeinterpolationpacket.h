/**
 * @file almetalframeinterpolationpacket.h
 * @brief Immutable real-world interpolation inputs and completion admission.
 * Copyright (C) 2026, Alchemy Viewer Project
 * SPDX-License-Identifier: LGPL-2.1-only
 */
#pragma once
#include "almetalframeinterpolator.h"
#include "almetalretainedbackground.h"

struct ALMetalFrameInterpolationPacket
{
    bool requested = false;
    bool retained_ui_redraw = false;
    std::string suspension;
    std::uint64_t source_frame = 0;
    double world_time_seconds = 0.;
    ALMetalFrameInterpolatorFrame camera;
    ALMetalRetainedBackground::Lease color_owner;
    std::shared_ptr<const ALMetalRenderTarget> motion_owner;
    // Exactly the outer ALNativeFrameBudget::Work::frame_interpolation credit.
    // The backend has no budget singleton or second admission domain. Erasure
    // avoids a low-level backend dependency on the viewer's llcommon owner.
    std::shared_ptr<const void> generation_credit;
};

struct ALMetalFrameInterpolationStatus
{
    bool requested = false;
    std::string state = "off", reason, last_failure;
    std::uint64_t real_submitted = 0, generated_submitted = 0;
    std::uint64_t real_presented = 0, generated_presented = 0, dropped = 0;
    std::uint64_t cancelled = 0, old_epoch_callbacks = 0;
    double last_gpu_completion_time = 0., last_request_time = 0.;
    double generated_deadline = 0., real_deadline = 0., scheduled_tail_seconds = 0.;
    double last_generated_time = 0., last_real_time = 0., last_pair_interval = 0., desired_pair_interval = 0.;
};
