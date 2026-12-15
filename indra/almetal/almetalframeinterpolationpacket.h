/**
 * @file almetalframeinterpolationpacket.h
 * @brief Immutable real-world interpolation inputs and completion admission.
 * Copyright (C) 2026, Alchemy Viewer Project
 * SPDX-License-Identifier: LGPL-2.1-only
 */
#pragma once
#include "almetalframeinterpolator.h"
#include "almetalretainedbackground.h"

enum class ALMetalFrameInterpolationDisposition
{
    real_packet,
    // Ordinary Spatial75 admitted motion. Generation-only history expiry can
    // reseed this stream without invalidating compatible real presentation.
    spatial_real_packet,
    // Spatial75 skipped only optional motion/generation admission. Its last
    // admitted pose/color predecessor remains authoritative; real UI proceeds.
    spatial_budget_skip,
    // The fixed display owner has no capacity. No optional motion/MetalFX
    // work or generation credit was started for this real world.
    spatial_display_skip
};

struct ALMetalFrameInterpolationPacket
{
    bool requested = false;
    bool retained_ui_redraw = false;
    ALMetalFrameInterpolationDisposition disposition = ALMetalFrameInterpolationDisposition::real_packet;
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
    // Successfully committed, MetalFX-ready outputs versus outputs withheld
    // because an intervening real-only world has already entered display.
    std::uint64_t generated_encoded = 0, generated_withheld = 0, spatial_budget_skipped = 0;
    std::uint64_t spatial_display_skipped = 0;
    std::uint64_t real_presented = 0, generated_presented = 0, dropped = 0;
    std::uint64_t cancelled = 0, old_epoch_callbacks = 0;
    double last_gpu_completion_time = 0., last_request_time = 0.;
    double generated_deadline = 0., real_deadline = 0., scheduled_tail_seconds = 0.;
    // Requested R target is anchored before optional FX. Scheduled lateness is
    // native ordering/readiness delay, not an observed display callback delay.
    double requested_real_deadline = 0., scheduled_real_lateness = 0.;
    std::uint32_t input_width = 0, input_height = 0, output_width = 0, output_height = 0;
    bool copy_readiness_at_request = false, producer_complete_at_request = false;
    std::uint32_t native_status_at_request = 0;
    double last_generated_time = 0., last_real_time = 0., last_pair_interval = 0., desired_pair_interval = 0.;
    // Actual Spatial predecessor interval evaluated by the no-FX expiry or
    // generation gate, in seconds; initialized to zero before any observation.
    // Observed values are never clamped or replaced with a seed interval.
    double last_actual_delta_seconds = 0.;
};
