/**
 * @file almetalresource.h
 * @brief Typed Metal buffers, textures, render targets and transfer paths.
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

#include <array>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

enum class ALMetalStorageMode
{
    shared,
    private_gpu,
    memoryless,
};

enum class ALMetalHazardTrackingMode
{
    tracked,
    untracked,
};

enum class ALMetalCpuCacheMode
{
    default_cache,
    write_combined,
};

// Process-wide C++ ownership counters. These deliberately describe resources
// whose typed wrappers are still live; comparing them with
// ALMetalDevice::currentAllocatedSize() distinguishes a viewer ownership leak
// from driver allocation churn after the wrappers have been released.
struct ALMetalResourceAllocationStats
{
    std::uint64_t buffers_created = 0;
    std::uint64_t buffers_destroyed = 0;
    std::uint64_t buffer_bytes_live = 0;
    std::uint64_t textures_created = 0;
    std::uint64_t textures_destroyed = 0;
    std::uint64_t texture_bytes_live = 0;
    std::uint64_t image_textures_live = 0;
    std::uint64_t image_texture_bytes_live = 0;
};

ALMetalResourceAllocationStats
alMetalResourceAllocationStats() noexcept;

struct ALMetalBufferDescriptor
{
    std::size_t length = 0;
    ALMetalStorageMode storage = ALMetalStorageMode::shared;
    ALMetalHazardTrackingMode hazard_tracking = ALMetalHazardTrackingMode::tracked;
    ALMetalCpuCacheMode cpu_cache = ALMetalCpuCacheMode::default_cache;
    std::string label;
};

class ALMetalBuffer final
{
public:
    ALMetalBuffer(const ALMetalBuffer&) = delete;
    ALMetalBuffer& operator=(const ALMetalBuffer&) = delete;
    ALMetalBuffer(ALMetalBuffer&&) = delete;
    ALMetalBuffer& operator=(ALMetalBuffer&&) = delete;
    ~ALMetalBuffer();

    static std::unique_ptr<ALMetalBuffer> create(
        const ALMetalDevice& device,
        const ALMetalBufferDescriptor& descriptor,
        std::string* error = nullptr);

    void* nativeHandle() const noexcept;
    // Immutable creation-device identity; no native property query at bind time.
    void* nativeDevice() const noexcept;
    const ALMetalResourcePlanning::View& resourceView() const noexcept;
    std::size_t length() const noexcept;
    ALMetalStorageMode storageMode() const noexcept;
    void* mappedBytes() const noexcept;
    // Debugger/capture annotation only; never changes storage or submits work.
    // An empty label clears the annotation.
    void setLabel(const std::string& label);

    bool write(std::size_t offset, const void* bytes, std::size_t length,
               std::string* error = nullptr);
    bool read(std::size_t offset, void* bytes, std::size_t length,
              std::string* error = nullptr) const;

    // Shared buffers are updated directly before submission. Private buffers
    // receive a retained staging buffer and a blit on the supplied command.
    bool upload(ALMetalCommandBuffer& command_buffer,
                std::size_t offset,
                const void* bytes,
                std::size_t length,
                std::string* error = nullptr);

    // Encode ordered GPU-side buffer operations on the supplied command.
    // fillWords writes one 32-bit pattern throughout a four-byte-aligned range;
    // copyFrom permits a same-buffer copy only when the ranges do not overlap.
    bool fillWords(ALMetalCommandBuffer& command_buffer,
                   std::size_t offset,
                   std::size_t length,
                   std::uint32_t value,
                   std::string* error = nullptr);
    bool copyFrom(ALMetalCommandBuffer& command_buffer,
                  const ALMetalBuffer& source,
                  std::size_t source_offset,
                  std::size_t destination_offset,
                  std::size_t length,
                  std::string* error = nullptr);

    // Explicitly synchronous and intended for screenshots, picking, tests and
    // other exceptional readback paths rather than the steady-state frame.
    bool readback(const ALMetalDevice& device,
                  std::size_t offset,
                  void* bytes,
                  std::size_t length,
                  std::string* error = nullptr) const;

private:
    struct Impl;
    ALMetalBuffer(std::unique_ptr<Impl> impl, ALMetalBufferDescriptor descriptor);
    std::unique_ptr<Impl> mImpl;
    ALMetalBufferDescriptor mDescriptor;
};

// One shared Metal visibility-result store and the command buffer that
// produces it.  The store remains CPU-readable only after that command has
// completed; steady-state callers poll status and never wait in the cull.
class ALMetalVisibilityResultBatch final
{
public:
    enum class Status
    {
        pending,
        ready,
        failed,
    };

    ALMetalVisibilityResultBatch(const ALMetalVisibilityResultBatch&) = delete;
    ALMetalVisibilityResultBatch& operator=(
        const ALMetalVisibilityResultBatch&) = delete;
    ~ALMetalVisibilityResultBatch();

    static std::shared_ptr<ALMetalVisibilityResultBatch> create(
        const ALMetalDevice& device,
        std::size_t result_count,
        std::string* error = nullptr);

    std::size_t resultCount() const noexcept;
    Status status() const noexcept;
    bool result(std::size_t index, std::uint64_t& value) const noexcept;
    bool wait(std::size_t index, std::uint64_t& value,
              std::string* error = nullptr) const;

private:
    struct Impl;
    explicit ALMetalVisibilityResultBatch(std::unique_ptr<Impl> impl);
    std::unique_ptr<Impl> mImpl;

    void* nativeBufferHandle() const noexcept;
    bool attachCommand(const ALMetalCommandBuffer& command,
                       std::string* error = nullptr);

    friend class ALMetalRenderPass;
    friend class ALMetalRenderTarget;
    friend class ALMetalWorldGBufferRenderer;
};

enum class ALMetalPixelFormat
{
    invalid,
    r8_unorm,
    r8_sint,
    r8_uint,
    rg8_unorm,
    rg8_sint,
    rg8_uint,
    rgba8_unorm,
    rgba8_unorm_srgb,
    rgba8_sint,
    rgba8_uint,
    bgra8_unorm,
    bgra8_unorm_srgb,
    r16_unorm,
    r16_float,
    r16_sint,
    r16_uint,
    rg16_float,
    rg16_sint,
    rg16_uint,
    rgba16_unorm,
    rgba16_float,
    rgba16_sint,
    rgba16_uint,
    r32_float,
    r32_sint,
    r32_uint,
    rg32_float,
    rg32_sint,
    rg32_uint,
    rgba32_float,
    rgba32_sint,
    rgba32_uint,
    rgb10a2_unorm,
    rgb10a2_uint,
    rg11b10_float,
    bc1_rgba,
    bc1_rgba_srgb,
    bc2_rgba,
    bc2_rgba_srgb,
    bc3_rgba,
    bc3_rgba_srgb,
    depth32_float,
    depth32_float_stencil8,
};

// A view-compatible non-sRGB format for render or shader operations that must
// preserve and filter encoded storage values. Other formats are unchanged.
constexpr ALMetalPixelFormat alMetalLinearFormat(ALMetalPixelFormat format)
{
    switch (format)
    {
        case ALMetalPixelFormat::rgba8_unorm_srgb:
            return ALMetalPixelFormat::rgba8_unorm;
        case ALMetalPixelFormat::bgra8_unorm_srgb:
            return ALMetalPixelFormat::bgra8_unorm;
        case ALMetalPixelFormat::bc1_rgba_srgb:
            return ALMetalPixelFormat::bc1_rgba;
        case ALMetalPixelFormat::bc2_rgba_srgb:
            return ALMetalPixelFormat::bc2_rgba;
        case ALMetalPixelFormat::bc3_rgba_srgb:
            return ALMetalPixelFormat::bc3_rgba;
        default:
            return format;
    }
}

enum class ALMetalTextureSwizzle
{
    zero,
    one,
    red,
    green,
    blue,
    alpha,
};

enum class ALMetalTextureType
{
    texture_2d,
    texture_2d_array,
    texture_cube,
    texture_cube_array,
    texture_2d_multisample,
};

enum class ALMetalTextureUsage : std::uint32_t
{
    none = 0,
    shader_read = 1u << 0,
    shader_write = 1u << 1,
    render_target = 1u << 2,
};

constexpr ALMetalTextureUsage operator|(ALMetalTextureUsage lhs, ALMetalTextureUsage rhs)
{
    return static_cast<ALMetalTextureUsage>(
        static_cast<std::uint32_t>(lhs) | static_cast<std::uint32_t>(rhs));
}

constexpr ALMetalTextureUsage operator&(ALMetalTextureUsage lhs, ALMetalTextureUsage rhs)
{
    return static_cast<ALMetalTextureUsage>(
        static_cast<std::uint32_t>(lhs) & static_cast<std::uint32_t>(rhs));
}

constexpr bool alMetalHasUsage(ALMetalTextureUsage value, ALMetalTextureUsage flag)
{
    return (value & flag) != ALMetalTextureUsage::none;
}

struct ALMetalTextureDescriptor
{
    ALMetalTextureType type = ALMetalTextureType::texture_2d;
    ALMetalPixelFormat format = ALMetalPixelFormat::rgba8_unorm;
    std::uint32_t width = 1;
    std::uint32_t height = 1;
    std::uint32_t array_length = 1;
    std::uint32_t mipmap_level_count = 1;
    std::uint32_t sample_count = 1;
    ALMetalStorageMode storage = ALMetalStorageMode::private_gpu;
    ALMetalHazardTrackingMode hazard_tracking = ALMetalHazardTrackingMode::tracked;
    ALMetalTextureUsage usage = ALMetalTextureUsage::shader_read;
    std::array<ALMetalTextureSwizzle, 4> swizzle = {
        ALMetalTextureSwizzle::red,
        ALMetalTextureSwizzle::green,
        ALMetalTextureSwizzle::blue,
        ALMetalTextureSwizzle::alpha,
    };
    std::string label;
    // Set only by the viewer image upload owner, never by target factories.
    bool image_source = false;
};

struct ALMetalRegion2D
{
    std::uint32_t x = 0;
    std::uint32_t y = 0;
    std::uint32_t width = 0;
    std::uint32_t height = 0;
};

struct ALMetalTextureCopy
{
    std::uint32_t source_mip_level = 0;
    std::uint32_t source_slice = 0;
    ALMetalRegion2D source_region{};
    std::uint32_t destination_mip_level = 0;
    std::uint32_t destination_slice = 0;
    std::uint32_t destination_x = 0;
    std::uint32_t destination_y = 0;
};

class ALMetalTexture final
{
public:
    ALMetalTexture(const ALMetalTexture&) = delete;
    ALMetalTexture& operator=(const ALMetalTexture&) = delete;
    ALMetalTexture(ALMetalTexture&&) = delete;
    ALMetalTexture& operator=(ALMetalTexture&&) = delete;
    ~ALMetalTexture();

    static std::unique_ptr<ALMetalTexture> create(
        const ALMetalDevice& device,
        const ALMetalTextureDescriptor& descriptor,
        std::string* error = nullptr);

    // Retain the same native allocation and existing shader views in a new
    // independent wrapper, without allocating/copying a GPU texture. This
    // does not prevent a source owner from writing/recycling its backing:
    // retain that owner's pool lease and exclude subsequent borrowed writes.
    static std::unique_ptr<ALMetalTexture> retainSharedBacking(
        const ALMetalTexture& source, std::string* error = nullptr);

    // Import one IOSurface plane without a CPU copy. The caller retains its
    // IOSurface reference for at least as long as the returned texture. This
    // is deliberately a narrow macOS ingress boundary for shared media frames;
    // ordinary viewer textures continue through create() and upload().
    static std::unique_ptr<ALMetalTexture> createFromIOSurface(
        const ALMetalDevice& device,
        void* iosurface,
        std::uint32_t plane,
        const ALMetalTextureDescriptor& descriptor,
        std::string* error = nullptr);

    void* nativeHandle() const noexcept;
    // Immutable native creation device, shared by the backing and its views.
    void* nativeDevice() const noexcept;
    const ALMetalResourcePlanning::View& resourceView() const noexcept;
    // Shader-compatible view that suppresses automatic RGBA/BGRA sRGB
    // decoding while retaining any channel swizzle. Equal to nativeHandle for
    // formats without a supported linear view.
    void* nativeLinearHandle() const noexcept;
    const ALMetalTextureDescriptor& descriptor() const noexcept;
    // Same format/block/mip estimate used by native allocation telemetry.
    // Includes backing size, not just the currently visible image level.
    std::uint64_t estimatedAllocationBytes() const noexcept;
    // Update diagnostic metadata and the actual native backing/views. Empty
    // explicitly clears a label; storage and allocation identity stay intact.
    void setLabel(const std::string& label);
    std::uint32_t width(std::uint32_t mip_level = 0) const noexcept;
    std::uint32_t height(std::uint32_t mip_level = 0) const noexcept;
    std::size_t bytesPerPixel() const noexcept;
    std::uint32_t blockWidth() const noexcept;
    std::uint32_t blockHeight() const noexcept;
    std::size_t bytesPerBlock() const noexcept;
    bool isCompressed() const noexcept;

    // Uploads one uncompressed 2D region. Source rows may be tightly packed;
    // the backend supplies Metal's required staging-row alignment.
    bool upload(ALMetalCommandBuffer& command_buffer,
                std::uint32_t mip_level,
                std::uint32_t slice,
                ALMetalRegion2D region,
                const void* bytes,
                std::size_t bytes_per_row,
                std::string* error = nullptr);

    // GPU-only subresource copy. A zero-sized source region means the complete
    // selected source mip. Source and destination formats must match.
    bool copyFrom(ALMetalCommandBuffer& command_buffer,
                  const ALMetalTexture& source,
                  ALMetalTextureCopy copy = {},
                  std::string* error = nullptr);

    // Generates every level after level zero in this texture's allocated mip
    // chain. The texture must be uncompressed and have more than one level.
    bool generateMipmaps(ALMetalCommandBuffer& command_buffer,
                         std::string* error = nullptr);

    // Synchronous counterpart for exceptional CPU consumers. Destination row
    // pitch is caller-selected and need not have Metal's blit alignment. A
    // combined depth32-float/stencil8 texture returns its four-byte float
    // depth plane; stencil remains render-state-owned and is not interleaved.
    bool readback(const ALMetalDevice& device,
                  std::uint32_t mip_level,
                  std::uint32_t slice,
                  ALMetalRegion2D region,
                  void* bytes,
                  std::size_t bytes_per_row,
                  std::string* error = nullptr) const;

    // Optional, exact suffix prepared by the image upload owner only.
    void prepareProbeMips(const ALMetalDevice&, ALMetalCommandBuffer&) noexcept;
    bool protectProbeSource() const noexcept;
    struct ProbePins
    {
        explicit ProbePins(ALMetalCommandBuffer& owner) : command(owner) {}
        ALMetalCommandBuffer& command;
        // The isolated path preallocates this once per command, indexed by
        // backing slot. Retention and cache lookup use the same storage.
        std::shared_ptr<std::vector<std::shared_ptr<const void>>> owners;
        bool protect = true;
        void prepare() noexcept;

        // Only remember irreversible denials. No texture pointers or grants.
        struct Denial { std::uint64_t id, generation; };
        using Denials = std::array<Denial, 256>;
        std::unique_ptr<Denials> denied; // encoder-local, never read by the GPU
        bool blocked(std::uint64_t id, std::uint64_t generation) const noexcept
        {
            if (!denied || !id || !generation) return false;
            const auto& d=(*denied)[id % denied->size()];
            return d.id==id && d.generation==generation;
        }
        void remember(std::uint64_t id, std::uint64_t generation) noexcept
        {
            if (denied && id && generation) (*denied)[id % denied->size()]={id,generation};
        }
    };
    const ALMetalTexture* probeMips(ProbePins& pins, std::uint64_t* reason=nullptr,
                                    bool* firstPin=nullptr) const noexcept;
    // Render-owner-only visual probe. Shares the original allocation.
    const ALMetalTexture* probePreview(unsigned levels) const noexcept;

    // Snapshot-oriented readback for display-encoded eight-bit color. The
    // selected RGBA/BGRA region is returned as tightly ordered RGB channels;
    // caller-selected row padding is preserved. This stays synchronous for
    // the same exceptional CPU consumers as readback().
    bool readbackRGB8(const ALMetalDevice& device,
                      std::uint32_t mip_level,
                      std::uint32_t slice,
                      ALMetalRegion2D region,
                      void* bytes,
                      std::size_t bytes_per_row,
                      std::string* error = nullptr) const;

private:
    struct Impl;
    ALMetalTexture(std::unique_ptr<Impl> impl, ALMetalTextureDescriptor descriptor);
    std::unique_ptr<Impl> mImpl;
    ALMetalTextureDescriptor mDescriptor;
    // Uploads and labels do not change the immutable backing dimensions/format.
    const std::uint64_t mEstimatedAllocationBytes;
    bool issueResourceGeneration(const std::shared_ptr<ALMetalResourcePlanning::Command>&) noexcept;

    friend class ALMetalRenderTarget;
    friend class ALMetalRenderTargetPool;
};

// A bounded FIFO of texture-to-shared-buffer copies for recurring CPU
// consumers. request() commits a blit without waiting; collect() returns the
// oldest completed result, or false without stalling while it is in flight.
// Source rows are staged at Metal's alignment and compacted into the caller's
// selected row pitch. Combined depth/stencil exposes the float depth plane,
// matching ALMetalTexture::readback. Non-copyable and device-bound.
class ALMetalTextureReadbackRing final
{
public:
    ALMetalTextureReadbackRing();
    ~ALMetalTextureReadbackRing();

    ALMetalTextureReadbackRing(const ALMetalTextureReadbackRing&) = delete;
    ALMetalTextureReadbackRing& operator=(
        const ALMetalTextureReadbackRing&) = delete;
    ALMetalTextureReadbackRing(ALMetalTextureReadbackRing&&) = delete;
    ALMetalTextureReadbackRing& operator=(
        ALMetalTextureReadbackRing&&) = delete;

    // Replaces current state. Slot storage grows lazily to the largest request
    // that reaches each slot and is then reused.
    bool allocate(const ALMetalDevice& device,
                  std::uint32_t slots = 3,
                  std::string label = {},
                  std::string* error = nullptr);
    // Waits only for submitted slots during explicit teardown/reconfigure.
    void release();

    bool isAllocated() const noexcept;
    std::uint32_t pending() const noexcept;

    // A zero-sized region selects the complete mip. False without an error
    // when every slot still holds an uncollected result.
    bool request(const ALMetalTexture& source,
                 std::uint32_t mip_level = 0,
                 std::uint32_t slice = 0,
                 ALMetalRegion2D region = {},
                 std::string* error = nullptr);

    // Copies the oldest completed request. `wait` is for tests and teardown-
    // adjacent exceptional callers; steady-state consumers leave it false.
    // An invalid destination leaves the request pending for a corrected retry.
    bool collect(void* bytes,
                 std::size_t bytes_per_row,
                 bool wait = false,
                 std::string* error = nullptr);

private:
    struct Impl;
    std::unique_ptr<Impl> mImpl;
};

enum class ALMetalLoadAction
{
    dont_care,
    load,
    clear,
};

enum class ALMetalStoreAction
{
    dont_care,
    store,
    multisample_resolve,
    store_and_multisample_resolve,
};

struct ALMetalClearColor
{
    double red = 0.0;
    double green = 0.0;
    double blue = 0.0;
    double alpha = 0.0;
};

struct ALMetalRenderTargetColorDescriptor
{
    ALMetalPixelFormat format = ALMetalPixelFormat::rgba16_float;
    bool shader_read = true;
    bool shader_write = false;
    // Optional externally-owned resolved attachment. The texture must outlive
    // the render target and match its device, dimensions, format, mip count,
    // and render-target usage. A 2D-array attachment binds texture_slice;
    // ordinary 2D attachments require slice zero. This is the native
    // equivalent of lending an image to an offscreen target; no second
    // texture is allocated.
    const ALMetalTexture* texture = nullptr;
    std::uint32_t texture_slice = 0;
    std::string label;
};

constexpr std::size_t AL_METAL_MAX_COLOR_ATTACHMENTS = 8;

struct ALMetalRenderTargetDescriptor
{
    std::uint32_t width = 1;
    std::uint32_t height = 1;
    std::uint32_t sample_count = 1;
    std::uint32_t mipmap_level_count = 1;
    std::uint32_t color_attachment_count = 1;
    std::array<ALMetalRenderTargetColorDescriptor, AL_METAL_MAX_COLOR_ATTACHMENTS> colors{};
    ALMetalPixelFormat depth_stencil_format = ALMetalPixelFormat::invalid;
    bool depth_stencil_shader_read = false;
    // Optional externally-owned depth/stencil attachment. The texture must
    // outlive the target. This makes shared-depth target graphs explicit and
    // keeps one physical Metal depth texture as their sole authority.
    const ALMetalTexture* depth_stencil_texture = nullptr;
    bool memoryless_multisample = true;
    bool memoryless_depth_stencil = false;
    std::string label;
};

class ALMetalRenderTargetPool;

struct ALMetalRenderTargetPoolStats
{
    std::uint64_t acquisitions = 0;
    std::uint64_t reuses = 0;
    std::uint64_t evictions = 0;
    std::size_t cached_targets = 0;
    std::uint64_t cached_bytes = 0;
    std::uint64_t dependency_deferrals = 0;
};

struct ALMetalRenderPassColorConfig
{
    // Keep the owned attachment out of this pass. Metal permits gaps in the
    // color attachment table, which is required for clear/draw-buffer
    // selection without manufacturing temporary targets.
    bool bind = true;
    ALMetalLoadAction load = ALMetalLoadAction::clear;
    ALMetalStoreAction store = ALMetalStoreAction::store;
    ALMetalClearColor clear{};
    // Bind a view-compatible non-sRGB view of this attachment. This keeps
    // fixed-function blending in raw UNORM storage space for legacy passes
    // that deliberately wrote encoded display values with framebuffer sRGB
    // disabled. Only single-sample sRGB attachments support this mode.
    bool linear_storage_view = false;
};

// Native raster tile geometry only. This does not reserve threadgroup memory
// or change any attachment, shader, draw, or visibility contract.
enum class ALMetalRasterTileSize
{
    automatic,
    tile16,
};

struct ALMetalRenderPassConfig
{
    std::array<ALMetalRenderPassColorConfig, AL_METAL_MAX_COLOR_ATTACHMENTS> colors{};
    ALMetalLoadAction depth_load = ALMetalLoadAction::clear;
    ALMetalStoreAction depth_store = ALMetalStoreAction::dont_care;
    double clear_depth = 1.0;
    ALMetalLoadAction stencil_load = ALMetalLoadAction::clear;
    ALMetalStoreAction stencil_store = ALMetalStoreAction::dont_care;
    std::uint32_t clear_stencil = 0;
    // A target may carry depth for a later owner while a color-only pipeline
    // writes one intermediate pass. Leave the attachment owned but unbound
    // for that pass so the pipeline does not need a false depth contract.
    bool bind_depth_stencil = true;
    // Visibility buffers are render-pass state in Metal. The result owner
    // retains this buffer and the producing command independently of the
    // descriptor wrapper.
    const ALMetalVisibilityResultBatch* visibility_results = nullptr;
    // Automatic preserves Metal's descriptor defaults. An explicit size is
    // admitted only by makeRenderPass on a supporting native target device.
    ALMetalRasterTileSize raster_tile_size = ALMetalRasterTileSize::automatic;
};

class ALMetalRenderPass final
{
public:
    ALMetalRenderPass(const ALMetalRenderPass&) = delete;
    ALMetalRenderPass& operator=(const ALMetalRenderPass&) = delete;
    ALMetalRenderPass(ALMetalRenderPass&&) = delete;
    ALMetalRenderPass& operator=(ALMetalRenderPass&&) = delete;
    ~ALMetalRenderPass();

    // A swapchain drawable is externally owned rather than part of an
    // ALMetalRenderTarget. Build the same typed pass wrapper around that one
    // color attachment after validating device, format and renderability.
    static std::unique_ptr<ALMetalRenderPass> createForColorAttachment(
        const ALMetalDevice& device,
        void* native_texture,
        ALMetalPixelFormat format,
        const ALMetalRenderPassColorConfig& config,
        std::string* error = nullptr);

    // A previously imported drawable or an owned typed texture supplies the
    // SAME backing token used by its producer/presenter. The factory verifies
    // the device, registry, generation and native texture/format-view ancestry.
    static std::unique_ptr<ALMetalRenderPass> createForColorAttachment(
        const ALMetalDevice& device, void* native_texture, ALMetalPixelFormat format,
        const ALMetalRenderPassColorConfig& config,
        const ALMetalResourcePlanning::View& supplied_backing,
        std::string* error = nullptr);

    void* nativeHandle() const noexcept;

private:
    static std::unique_ptr<ALMetalRenderPass> createColorAttachment(
        const ALMetalDevice&, void*, ALMetalPixelFormat,
        const ALMetalRenderPassColorConfig&, const ALMetalResourcePlanning::View*, std::string*);
    bool registerResourceUses(ALMetalCommandBuffer&, std::uint64_t pass, std::string* error) const;
    friend class ALMetalRenderEncoder;
    struct Impl;
    explicit ALMetalRenderPass(std::unique_ptr<Impl> impl);
    std::unique_ptr<Impl> mImpl;

    friend class ALMetalRenderTarget;
};

class ALMetalRenderTarget final
{
public:
    ALMetalRenderTarget(const ALMetalRenderTarget&) = delete;
    ALMetalRenderTarget& operator=(const ALMetalRenderTarget&) = delete;
    ALMetalRenderTarget(ALMetalRenderTarget&&) = delete;
    ALMetalRenderTarget& operator=(ALMetalRenderTarget&&) = delete;
    ~ALMetalRenderTarget();

    static std::unique_ptr<ALMetalRenderTarget> create(
        const ALMetalDevice& device,
        const ALMetalRenderTargetDescriptor& descriptor,
        std::string* error = nullptr);

    // Stage an ordinary single-sample target using matching previous
    // attachments as borrowed inputs. Only after successful allocation are
    // matching owned attachments transferred; failure leaves previous usable.
    // Pooled/parent-owned graphs are deliberately outside this transaction.
    static std::unique_ptr<ALMetalRenderTarget> rebuildPreservingAttachments(
        const ALMetalDevice& device,
        const ALMetalRenderTargetDescriptor& descriptor,
        ALMetalRenderTarget& previous,
        std::string* error = nullptr);

    // Carry a scene's existing depth through a color-only target without a
    // depth allocation or copy. The returned wrapper owns color_owner, so
    // pooled color attachments return to their pool only when the wrapper
    // retires. Depth remains externally owned and MUST outlive this wrapper.
    // Only owned, single-sample color-only targets are accepted.
    static std::unique_ptr<ALMetalRenderTarget> attachBorrowedDepth(
        const ALMetalDevice& device,
        std::unique_ptr<ALMetalRenderTarget> color_owner,
        const ALMetalTexture& depth,
        std::string* error = nullptr);

    const ALMetalRenderTargetDescriptor& descriptor() const noexcept;
    // Rename this owner and only the attachments it owns. Borrowed textures,
    // including shared depth, retain their producer's names.
    void setLabel(const std::string& label);
    const ALMetalTexture* colorTexture(std::uint32_t index) const noexcept;
    // Transfers one resolved color attachment out of the target. The caller
    // must not create another render pass from this target afterwards.
    std::unique_ptr<ALMetalTexture> takeColorTexture(std::uint32_t index) noexcept;
    const ALMetalTexture* multisampleColorTexture(std::uint32_t index) const noexcept;
    const ALMetalTexture* depthStencilTexture() const noexcept;

    // Encode GPU-only copies into this target's owned attachments. These are
    // the safe bridge between independently produced render targets when a
    // later pass must retain both an earlier color result and scene depth.
    bool copyColorFrom(ALMetalCommandBuffer& command_buffer,
                       std::uint32_t destination_index,
                       const ALMetalTexture& source,
                       ALMetalTextureCopy copy = {},
                       std::string* error = nullptr);
    bool copyDepthStencilFrom(ALMetalCommandBuffer& command_buffer,
                              const ALMetalTexture& source,
                              ALMetalTextureCopy copy = {},
                              std::string* error = nullptr);

    std::unique_ptr<ALMetalRenderPass> makeRenderPass(
        const ALMetalRenderPassConfig& config,
        std::string* error = nullptr) const;

private:
    struct Impl;
    ALMetalRenderTarget(std::unique_ptr<Impl> impl, ALMetalRenderTargetDescriptor descriptor);
    std::unique_ptr<Impl> mImpl;
    ALMetalRenderTargetDescriptor mDescriptor;
    // A pooled target returns only its owned attachments when the short-lived
    // wrapper is retired. The pool is shared so an outstanding target remains
    // safe even when its renderer owner is torn down first.
    std::shared_ptr<ALMetalRenderTargetPool> mPool;

    friend class ALMetalRenderTargetPool;
};

// Exact-descriptor render-target reuse for frame graphs. The original GL
// renderer keeps its screen targets until the resource plan changes; this is
// the equivalent native ownership boundary for Metal passes whose C++ result
// wrappers are intentionally short-lived. Borrowed attachments are never
// admitted, and the byte bound prevents stale window sizes from accumulating.
class ALMetalRenderTargetPool final
    : public std::enable_shared_from_this<ALMetalRenderTargetPool>
{
public:
    ALMetalRenderTargetPool(const ALMetalRenderTargetPool&) = delete;
    ALMetalRenderTargetPool& operator=(const ALMetalRenderTargetPool&) = delete;
    ~ALMetalRenderTargetPool();

    static std::shared_ptr<ALMetalRenderTargetPool> create(
        const ALMetalDevice& device,
        std::uint64_t maximum_cached_bytes = 0);

    std::unique_ptr<ALMetalRenderTarget> acquire(
        const ALMetalRenderTargetDescriptor& descriptor,
        std::string* error = nullptr,
        const std::shared_ptr<ALMetalResourcePlanning::Command>& current_command = {});
    void purge() noexcept;
    std::size_t cachedTargetCount() const noexcept;
    std::uint64_t cachedBytes() const noexcept;
    ALMetalRenderTargetPoolStats stats() const noexcept;

private:
    struct Impl;
    explicit ALMetalRenderTargetPool(std::unique_ptr<Impl> impl);
    void recycle(ALMetalRenderTarget& target) noexcept;

    std::unique_ptr<Impl> mImpl;

    friend class ALMetalRenderTarget;
};
