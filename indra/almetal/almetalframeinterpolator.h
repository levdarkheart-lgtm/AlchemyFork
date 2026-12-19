/**
 * @file almetalframeinterpolator.h
 * @brief Opt-in classic MetalFX frame interpolation on the existing queue.
 * Copyright (C) 2026, Alchemy Viewer Project
 * SPDX-License-Identifier: LGPL-2.1-only
 */
#pragma once

#include "almetalresource.h"

#include <array>
#include <cstdint>
#include <memory>
#include <string>

struct ALMetalFrameInterpolatorDescriptor
{
    std::uint32_t input_width = 0, input_height = 0;
    std::uint32_t output_width = 0, output_height = 0;
    ALMetalPixelFormat color_format = ALMetalPixelFormat::rgba16_float;
    ALMetalPixelFormat depth_format = ALMetalPixelFormat::r32_float;
    ALMetalPixelFormat motion_format = ALMetalPixelFormat::rg16_float;
    ALMetalPixelFormat output_format = ALMetalPixelFormat::rgba16_float;
    // The first experiment uses the current world+UI composition, rather
    // than changing destination-dependent UI blending into a new overlay.
    bool composited_ui = true;
    bool operator==(const ALMetalFrameInterpolatorDescriptor&) const = default;
};

struct ALMetalFrameInterpolatorRequirements
{
    ALMetalTextureUsage color_usage = ALMetalTextureUsage::none;
    ALMetalTextureUsage depth_usage = ALMetalTextureUsage::none;
    ALMetalTextureUsage motion_usage = ALMetalTextureUsage::none;
    ALMetalTextureUsage ui_usage = ALMetalTextureUsage::none;
    ALMetalTextureUsage output_usage = ALMetalTextureUsage::none;
    std::uint64_t native_color_usage = 0, native_depth_usage = 0;
    std::uint64_t native_motion_usage = 0, native_ui_usage = 0;
    std::uint64_t native_output_usage = 0;
};

struct ALMetalFrameInterpolatorInputs
{
    // Color is post-tone-map, pre-UI at output extent. Motion/depth describe
    // that same REAL world at input extent, never a retained UI-depth copy.
    const ALMetalTexture* color = nullptr;
    const ALMetalTexture* previous_color = nullptr;
    const ALMetalTexture* depth = nullptr;
    const ALMetalTexture* motion = nullptr;
    const ALMetalTexture* composited_ui = nullptr;
    const ALMetalTexture* output = nullptr;
};

struct ALMetalFrameInterpolatorContext
{
    const void* surface_identity = nullptr;
    std::uint64_t surface_generation = 0, output_epoch = 0;
    bool linear_display = false;
    bool operator==(const ALMetalFrameInterpolatorContext&) const = default;
};

struct ALMetalFrameInterpolatorFrame
{
    ALMetalFrameInterpolatorContext context;
    std::uint64_t world_id = 0, previous_world_id = 0;
    // Previous-minus-current motion in INPUT pixels, top-left/Y down. The
    // adapter maps it to the full-resolution color through the native scales.
    float delta_seconds = 0.f;
    float jitter_x = 0.f, jitter_y = 0.f;
    float near_plane = 0.f, far_plane = 0.f;
    float vertical_fov_degrees = 0.f, aspect_ratio = 0.f;
    bool depth_reversed = true, reset = false;
    // macOS27 can take the exact projection, including reverse infinite-Z.
    // Older SDKs/runtimes reject infinite far instead of inventing a plane.
    bool camera_matrices = false;
    std::array<float, 16> world_to_view{}, view_to_clip{};
};

enum class ALMetalFrameInterpolatorFailure
{
    none, unsupported_device, invalid_descriptor, unsupported_format,
    creation_failed, unsupported_usage, incompatible_texture,
    incompatible_command, invalid_pair, resource_tracking_failed,
    retention_failed, encoding_failed, transaction_pending, invalid_transaction,
};

struct ALMetalFrameInterpolatorStats
{
    std::uint64_t creation_attempts = 0, creation_successes = 0;
    std::uint64_t prepare_reuses = 0, encoded_calls = 0, submitted_calls = 0;
    std::uint64_t abandoned_calls = 0, reset_calls = 0, gpu_failures = 0;
    std::uint32_t pending_submissions = 0;
    bool history_valid = false;
};

class ALMetalFrameInterpolator final
{
public:
    using Ticket = std::uint64_t;
    struct Encoding
    {
        Ticket ticket = 0;
        // A reset seeds native state; its output must not be presented as a
        // valid midpoint. This flag is provisional until submitted succeeds.
        bool interpolation_ready = false;
    };
    static bool supported(const ALMetalDevice&) noexcept;
    // The viewer uses infinite projection and requires the exact-camera APIs.
    // Device support alone does not establish that SDK/runtime contract.
    static bool supportsInfiniteProjection(const ALMetalDevice&) noexcept;
    static std::unique_ptr<ALMetalFrameInterpolator> create(
        const ALMetalDevice&, std::string* error = nullptr);
    ~ALMetalFrameInterpolator();
    ALMetalFrameInterpolator(const ALMetalFrameInterpolator&) = delete;
    ALMetalFrameInterpolator& operator=(const ALMetalFrameInterpolator&) = delete;

    bool prepare(const ALMetalFrameInterpolatorDescriptor&,
                 ALMetalFrameInterpolatorRequirements&, std::string* error = nullptr);
    // No queue creation/submission/wait/presentation. The outer owner must
    // retain immutable pool/backing leases for BOTH real packets until every
    // interpolation/presentation consumer retires; retaining an ObjC texture
    // alone does not grant permission to overwrite pooled storage.
    bool encode(ALMetalCommandBuffer&, const ALMetalFrameInterpolatorDescriptor&,
                const ALMetalFrameInterpolatorInputs&, const ALMetalFrameInterpolatorFrame&,
                Encoding&, std::string* error = nullptr);
    bool submitted(Ticket, std::string* error = nullptr);
    void abandon(Ticket) noexcept;
    void invalidate() noexcept;
    ALMetalFrameInterpolatorFailure lastFailure() const noexcept;
    ALMetalFrameInterpolatorStats stats() const noexcept;

private:
    struct Impl;
    explicit ALMetalFrameInterpolator(std::unique_ptr<Impl>);
    std::unique_ptr<Impl> mImpl;
};
