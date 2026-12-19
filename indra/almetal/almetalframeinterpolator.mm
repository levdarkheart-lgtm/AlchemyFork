/**
 * @file almetalframeinterpolator.mm
 * @brief Transactional classic MetalFX interpolation, without presentation.
 * Copyright (C) 2026, Alchemy Viewer Project
 * SPDX-License-Identifier: LGPL-2.1-only
 */
#include "almetalframeinterpolator.h"

#import <Metal/Metal.h>
#import <MetalFX/MetalFX.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <new>
#include <utility>
#include <vector>

namespace
{
namespace RP = ALMetalResourcePlanning;
using Failure = ALMetalFrameInterpolatorFailure;

MTLPixelFormat nativeFormat(ALMetalPixelFormat format) noexcept
{
    switch (format)
    {
    case ALMetalPixelFormat::bgra8_unorm: return MTLPixelFormatBGRA8Unorm;
    case ALMetalPixelFormat::r32_float: return MTLPixelFormatR32Float;
    case ALMetalPixelFormat::depth32_float: return MTLPixelFormatDepth32Float;
    case ALMetalPixelFormat::rg16_float: return MTLPixelFormatRG16Float;
    case ALMetalPixelFormat::rgba16_float: return MTLPixelFormatRGBA16Float;
    default: return MTLPixelFormatInvalid;
    }
}

ALMetalTextureUsage typedUsage(MTLTextureUsage value) noexcept
{
    auto result = ALMetalTextureUsage::none;
    if (value & MTLTextureUsageShaderRead) result = result | ALMetalTextureUsage::shader_read;
    if (value & MTLTextureUsageShaderWrite) result = result | ALMetalTextureUsage::shader_write;
    if (value & MTLTextureUsageRenderTarget) result = result | ALMetalTextureUsage::render_target;
    return result;
}

constexpr std::array identitySwizzle{
    ALMetalTextureSwizzle::red, ALMetalTextureSwizzle::green,
    ALMetalTextureSwizzle::blue, ALMetalTextureSwizzle::alpha};

bool aliases(const ALMetalTexture& a, const ALMetalTexture& b) noexcept
{
    // View identity is a backing identity, not merely a wrapper identity.
    // Native parent traversal additionally covers independently imported views.
    if (a.resourceView().identity() &&
        a.resourceView().identity() == b.resourceView().identity()) return true;
    auto root = [](const ALMetalTexture& texture) {
        id<MTLTexture> native = (__bridge id<MTLTexture>)texture.nativeHandle();
        while (native.parentTexture) native = native.parentTexture;
        return native;
    };
    return root(a) == root(b);
}

bool compatible(const ALMetalTexture* texture, id<MTLDevice> device,
    std::uint32_t width, std::uint32_t height, ALMetalPixelFormat format,
    std::uint64_t usage, bool output = false) noexcept
{
    if (!texture) return false;
    const auto native = (__bridge id<MTLTexture>)texture->nativeHandle();
    const auto& d = texture->descriptor();
    return native && native.device == device && d.type == ALMetalTextureType::texture_2d &&
        native.textureType == MTLTextureType2D && d.width == width && d.height == height &&
        native.width == width && native.height == height && d.format == format &&
        native.pixelFormat == nativeFormat(format) && d.sample_count == 1 && native.sampleCount == 1 &&
        d.array_length == 1 && native.arrayLength == 1 && d.mipmap_level_count == 1 &&
        native.mipmapLevelCount == 1 && d.swizzle == identitySwizzle &&
        d.hazard_tracking == ALMetalHazardTrackingMode::tracked &&
        native.hazardTrackingMode == MTLHazardTrackingModeTracked &&
        d.storage != ALMetalStorageMode::memoryless && native.storageMode != MTLStorageModeMemoryless &&
        (!output || (d.storage == ALMetalStorageMode::private_gpu && native.storageMode == MTLStorageModePrivate)) &&
        (native.usage & usage) == usage;
}

struct ResourcePass
{
    ALMetalCommandBuffer& command;
    std::uint64_t identity = 0;
    bool active = false;
    ResourcePass(ALMetalCommandBuffer& value, std::string* error) : command(value)
    { active = command.beginResourcePass(RP::Pass::render, identity, error); }
    ~ResourcePass() { if (active) command.endResourcePass(identity); }
    bool end(std::string* error)
    {
        if (!active) return false;
        active = false;
        return command.endResourcePass(identity, error);
    }
};
}

struct ALMetalFrameInterpolator::Impl
{
    struct Entry
    {
        ALMetalFrameInterpolatorDescriptor descriptor;
        ALMetalFrameInterpolatorRequirements requirements;
        id<MTLFXFrameInterpolator> effect = nil;
    };
    struct ColorIdentity
    {
        std::uint64_t backing = 0, generation = 0;
        const void* native = nullptr;
        bool operator==(const ColorIdentity&) const = default;
        static ColorIdentity of(const ALMetalTexture& t)
        { return {t.resourceView().identity(), t.resourceView().generation(), t.nativeHandle()}; }
    };
    id<MTLDevice> device = nil;
    id<MTLCommandQueue> queue = nil;
    std::uint32_t maximum_dimension = 0;
    std::shared_ptr<Entry> current;
    ALMetalFrameInterpolatorStats counters;
    Failure last_failure = Failure::none;
    bool needs_reset = true;
    std::uint32_t consecutive_submitted = 0;
    Ticket next_ticket = 1, encoded_ticket = 0;
    std::uint64_t last_world = 0, encoded_world = 0;
    bool last_depth_reversed = true, encoded_depth_reversed = true, encoded_reset = false;
    ALMetalFrameInterpolatorContext last_context, encoded_context;
    ColorIdentity last_color, encoded_color;
    std::shared_ptr<const ALMetalCommandCompletion> encoded_completion;
    // Admission belongs to the existing scheduler/budget, not this vector.
    // Reserve BEFORE encode, so submitted() has no vector growth.
    std::vector<std::shared_ptr<const ALMetalCommandCompletion>> submitted;

    bool fail(Failure f, const char* text, std::string* error)
    { last_failure = f; if (error) *error = text; return false; }
    void invalidate() noexcept
    { needs_reset = true; consecutive_submitted = 0; counters.history_valid = false; last_world = 0; last_color = {}; }
    void poll() noexcept
    {
        std::size_t keep = 0;
        for (const auto& completion : submitted)
        {
            const auto status = completion->status();
            if (status == ALMetalCommandStatus::error || status == ALMetalCommandStatus::unknown)
            { ++counters.gpu_failures; invalidate(); }
            else if (!completion->isComplete()) submitted[keep++] = completion;
        }
        submitted.resize(keep);
    }
};

bool ALMetalFrameInterpolator::supported(const ALMetalDevice& device) noexcept
{
    @try
    {
        if (@available(macOS 26.0, *))
        {
            const auto native = (__bridge id<MTLDevice>)device.nativeHandle();
            return native && [MTLFXFrameInterpolatorDescriptor supportsDevice:native];
        }
    }
    @catch (NSException*) {}
    return false;
}

bool ALMetalFrameInterpolator::supportsInfiniteProjection(const ALMetalDevice& device) noexcept
{
    (void)device;
#if __MAC_OS_X_VERSION_MAX_ALLOWED >= 270000
    if (@available(macOS 27.0, *)) return supported(device);
#endif
    return false;
}

std::unique_ptr<ALMetalFrameInterpolator> ALMetalFrameInterpolator::create(
    const ALMetalDevice& device, std::string* error)
{
    if (!supported(device))
    { if (error) *error = "Classic MetalFX frame interpolation is unavailable"; return nullptr; }
    try
    {
        auto impl = std::make_unique<Impl>();
        impl->device = (__bridge id<MTLDevice>)device.nativeHandle();
        impl->queue = (__bridge id<MTLCommandQueue>)device.nativeCommandQueue();
        impl->maximum_dimension = device.info().max_texture_2d_dimension;
        impl->submitted.reserve(8);
        return std::unique_ptr<ALMetalFrameInterpolator>(new ALMetalFrameInterpolator(std::move(impl)));
    }
    catch (const std::bad_alloc&)
    { if (error) *error = "Could not allocate frame interpolation owner"; return nullptr; }
}

ALMetalFrameInterpolator::ALMetalFrameInterpolator(std::unique_ptr<Impl> impl) : mImpl(std::move(impl)) {}
ALMetalFrameInterpolator::~ALMetalFrameInterpolator() = default;

bool ALMetalFrameInterpolator::prepare(const ALMetalFrameInterpolatorDescriptor& d,
    ALMetalFrameInterpolatorRequirements& requirements, std::string* error)
{
    requirements = {};
    auto& impl = *mImpl;
    impl.poll();
    if (impl.encoded_ticket)
        return impl.fail(Failure::transaction_pending, "Resolve the pending interpolation transaction first", error);
    if (impl.current && impl.current->descriptor == d)
    {
        requirements = impl.current->requirements;
        ++impl.counters.prepare_reuses; impl.last_failure = Failure::none; return true;
    }
    if (!d.input_width || !d.input_height || !d.output_width || !d.output_height ||
        d.input_width > d.output_width || d.input_height > d.output_height ||
        d.output_width > impl.maximum_dimension || d.output_height > impl.maximum_dimension)
        return impl.fail(Failure::invalid_descriptor, "Interpolation dimensions are invalid", error);
    if ((d.color_format != ALMetalPixelFormat::rgba16_float && d.color_format != ALMetalPixelFormat::bgra8_unorm) ||
        d.output_format != d.color_format || d.motion_format != ALMetalPixelFormat::rg16_float ||
        (d.depth_format != ALMetalPixelFormat::r32_float && d.depth_format != ALMetalPixelFormat::depth32_float))
        return impl.fail(Failure::unsupported_format, "Interpolation requires matching SDR/EDR color, RG16F motion and R32F/D32 depth", error);
    try
    {
        auto entry = std::make_shared<Impl::Entry>(); entry->descriptor = d;
        @try
        {
            auto native = [MTLFXFrameInterpolatorDescriptor new];
            // Do not infer this from the SDK's documented default: the
            // macOS27.2.1 factory was observed to default to NO on M1 Max.
#if __MAC_OS_X_VERSION_MAX_ALLOWED >= 270000
            if (@available(macOS 27.0, *)) native.requiresPrevColorTexture = YES;
#endif
            native.inputWidth = d.input_width; native.inputHeight = d.input_height;
            native.outputWidth = d.output_width; native.outputHeight = d.output_height;
            native.colorTextureFormat = nativeFormat(d.color_format);
            native.outputTextureFormat = nativeFormat(d.output_format);
            native.depthTextureFormat = nativeFormat(d.depth_format);
            native.motionTextureFormat = nativeFormat(d.motion_format);
            native.uiTextureFormat = d.composited_ui ? nativeFormat(d.color_format) : MTLPixelFormatInvalid;
            ++impl.counters.creation_attempts;
            entry->effect = [native newFrameInterpolatorWithDevice:impl.device];
        }
        @catch (NSException*) { entry->effect = nil; }
        if (!entry->effect)
            return impl.fail(Failure::creation_failed, "MetalFX rejected the frame interpolator descriptor", error);
        auto& r = entry->requirements;
        r.native_color_usage = entry->effect.colorTextureUsage;
        r.native_depth_usage = entry->effect.depthTextureUsage;
        r.native_motion_usage = entry->effect.motionTextureUsage;
        r.native_output_usage = entry->effect.outputTextureUsage;
        r.native_ui_usage = d.composited_ui ? entry->effect.uiTextureUsage : 0;
        constexpr auto known = MTLTextureUsageShaderRead | MTLTextureUsageShaderWrite | MTLTextureUsageRenderTarget;
        if ((r.native_color_usage | r.native_depth_usage | r.native_motion_usage |
             r.native_output_usage | r.native_ui_usage) & ~known)
            return impl.fail(Failure::unsupported_usage, "Interpolation requires unknown native resource usages", error);
        r.color_usage = typedUsage(static_cast<MTLTextureUsage>(r.native_color_usage));
        r.depth_usage = typedUsage(static_cast<MTLTextureUsage>(r.native_depth_usage));
        r.motion_usage = typedUsage(static_cast<MTLTextureUsage>(r.native_motion_usage));
        r.ui_usage = typedUsage(static_cast<MTLTextureUsage>(r.native_ui_usage));
        r.output_usage = typedUsage(static_cast<MTLTextureUsage>(r.native_output_usage));
        impl.current = std::move(entry); impl.invalidate();
        ++impl.counters.creation_successes; requirements = impl.current->requirements;
        impl.last_failure = Failure::none; return true;
    }
    catch (const std::bad_alloc&)
    { return impl.fail(Failure::creation_failed, "Could not allocate interpolation state", error); }
}

bool ALMetalFrameInterpolator::encode(ALMetalCommandBuffer& command,
    const ALMetalFrameInterpolatorDescriptor& d, const ALMetalFrameInterpolatorInputs& input,
    const ALMetalFrameInterpolatorFrame& f, Encoding& result, std::string* error)
{
    result = {};
    ALMetalFrameInterpolatorRequirements requirements;
    if (!prepare(d, requirements, error)) return false;
    auto& impl = *mImpl; const auto entry = impl.current;
    const bool matrices_finite = !f.camera_matrices ||
        (std::all_of(f.world_to_view.begin(), f.world_to_view.end(), [](float v) { return std::isfinite(v); }) &&
         std::all_of(f.view_to_clip.begin(), f.view_to_clip.end(), [](float v) { return std::isfinite(v); }));
    bool exact_projection_available = false;
#if __MAC_OS_X_VERSION_MAX_ALLOWED >= 270000
    if (@available(macOS 27.0, *)) exact_projection_available = f.camera_matrices;
#endif
    if (std::isinf(f.far_plane) && !exact_projection_available)
        return impl.fail(Failure::invalid_descriptor,
            "Infinite projection interpolation requires SDK/runtime27 exact matrices; real-only", error);
    if (!f.context.surface_identity || !f.context.surface_generation || !f.world_id ||
        !std::isfinite(f.delta_seconds) || f.delta_seconds <= 0.f || f.delta_seconds > 1.f ||
        !std::isfinite(f.jitter_x) || !std::isfinite(f.jitter_y) ||
        std::abs(f.jitter_x) > .5f || std::abs(f.jitter_y) > .5f ||
        !std::isfinite(f.near_plane) || f.near_plane <= 0.f ||
        !(f.far_plane > f.near_plane) ||
        (!std::isfinite(f.far_plane) && !(exact_projection_available && std::isinf(f.far_plane))) ||
        !std::isfinite(f.vertical_fov_degrees) || f.vertical_fov_degrees <= 0.f || f.vertical_fov_degrees >= 180.f ||
        !std::isfinite(f.aspect_ratio) || f.aspect_ratio <= 0.f || !matrices_finite)
        return impl.fail(Failure::invalid_descriptor, "Interpolation requires coherent finite camera/time/context metadata", error);
    const auto& r = requirements;
    if (!compatible(input.color, impl.device, d.output_width, d.output_height, d.color_format, r.native_color_usage) ||
        !compatible(input.previous_color, impl.device, d.output_width, d.output_height, d.color_format, r.native_color_usage) ||
        !compatible(input.depth, impl.device, d.input_width, d.input_height, d.depth_format, r.native_depth_usage) ||
        !compatible(input.motion, impl.device, d.input_width, d.input_height, d.motion_format, r.native_motion_usage) ||
        !compatible(input.output, impl.device, d.output_width, d.output_height, d.output_format, r.native_output_usage, true) ||
        (d.composited_ui && !compatible(input.composited_ui, impl.device, d.output_width, d.output_height,
                                      d.color_format, r.native_ui_usage)))
        return impl.fail(Failure::incompatible_texture, "Interpolation inputs or output are missing or incompatible", error);
    for (const auto* texture : {input.color, input.previous_color, input.depth, input.motion, input.composited_ui})
        if (texture && aliases(*texture, *input.output))
            return impl.fail(Failure::incompatible_texture, "Interpolation output must not alias an input", error);
    const bool reset = f.reset || impl.needs_reset || !impl.counters.history_valid ||
        f.context != impl.last_context || f.depth_reversed != impl.last_depth_reversed;
    if (!reset && aliases(*input.color, *input.previous_color))
        return impl.fail(Failure::invalid_pair, "Interpolation real-frame pair must have distinct immutable color backings", error);
    if (!reset && (f.previous_world_id != impl.last_world || f.world_id <= f.previous_world_id ||
                   Impl::ColorIdentity::of(*input.previous_color) != impl.last_color))
        return impl.fail(Failure::invalid_pair, "Interpolation previous color/world is not the last submitted real packet", error);
    if (command.isCommitted() || command.nativeDevice() != (__bridge void*)impl.device)
        return impl.fail(Failure::incompatible_command, "Interpolation requires the existing owner's uncommitted command", error);
    const auto completion = command.completionToken();
    if (!completion || !command.retainUntilCompletion(entry, error))
        return impl.fail(Failure::retention_failed, "Could not retain interpolation state/completion", error);
    try { impl.submitted.reserve(impl.submitted.size() + 1); }
    catch (const std::bad_alloc&)
    { return impl.fail(Failure::retention_failed, "Could not reserve completion observation before interpolation", error); }
    ResourcePass pass(command, error);
    if (!pass.active ||
        !command.useResource(input.color->resourceView(), RP::Access::read, error) ||
        !command.useResource(input.previous_color->resourceView(), RP::Access::read, error) ||
        !command.useResource(input.depth->resourceView(), RP::Access::read, error) ||
        !command.useResource(input.motion->resourceView(), RP::Access::read, error) ||
        (d.composited_ui && !command.useResource(input.composited_ui->resourceView(), RP::Access::read, error)) ||
        !command.useResource(input.output->resourceView(), RP::Access::write, error))
        return impl.fail(Failure::resource_tracking_failed, "Could not declare interpolation resource accesses", error);
    // MetalFX owns hidden resources/encoders: nativeHandle intentionally marks
    // this command opaque, preserving conservative existing-plan semantics.
    auto native_command = (__bridge id<MTLCommandBuffer>)command.nativeHandle();
    if (!native_command || native_command.commandQueue != impl.queue || !native_command.retainedReferences)
        return impl.fail(Failure::incompatible_command, "Interpolation requires the existing retained-resource queue", error);
    @try
    {
        auto effect = entry->effect;
        effect.colorTexture = (__bridge id<MTLTexture>)input.color->nativeHandle();
        effect.prevColorTexture = (__bridge id<MTLTexture>)input.previous_color->nativeHandle();
        effect.depthTexture = (__bridge id<MTLTexture>)input.depth->nativeHandle();
        effect.motionTexture = (__bridge id<MTLTexture>)input.motion->nativeHandle();
        effect.outputTexture = (__bridge id<MTLTexture>)input.output->nativeHandle();
        effect.uiTexture = d.composited_ui ? (__bridge id<MTLTexture>)input.composited_ui->nativeHandle() : nil;
        effect.uiTextureComposited = d.composited_ui;
        effect.motionVectorScaleX = float(d.output_width) / d.input_width;
        effect.motionVectorScaleY = float(d.output_height) / d.input_height;
        effect.jitterOffsetX = f.jitter_x; effect.jitterOffsetY = f.jitter_y;
        effect.deltaTime = f.delta_seconds; effect.nearPlane = f.near_plane; effect.farPlane = f.far_plane;
        effect.fieldOfView = f.vertical_fov_degrees; effect.aspectRatio = f.aspect_ratio;
        effect.depthReversed = f.depth_reversed; effect.shouldResetHistory = reset;
#if __MAC_OS_X_VERSION_MAX_ALLOWED >= 270000
        if (@available(macOS 27.0, *))
        {
            effect.contentWidth = d.input_width; effect.contentHeight = d.input_height;
            simd_float4x4 view = matrix_identity_float4x4, projection = matrix_identity_float4x4;
            if (f.camera_matrices)
            {
                std::memcpy(&view, f.world_to_view.data(), sizeof(view));
                std::memcpy(&projection, f.view_to_clip.data(), sizeof(projection));
            }
            effect.worldToViewMatrix = view; effect.viewToClipMatrix = projection;
        }
#endif
        [effect encodeToCommandBuffer:native_command];
    }
    @catch (NSException*)
    { impl.invalidate(); return impl.fail(Failure::encoding_failed, "Interpolation raised a native exception; abandon the command", error); }
    @finally
    {
        entry->effect.colorTexture = nil; entry->effect.prevColorTexture = nil;
        entry->effect.depthTexture = nil; entry->effect.motionTexture = nil;
        entry->effect.outputTexture = nil; entry->effect.uiTexture = nil;
    }
    if (!pass.end(error))
    { impl.invalidate(); return impl.fail(Failure::resource_tracking_failed, "Interpolation resource-pass finalization failed", error); }
    impl.encoded_ticket = impl.next_ticket++; if (!impl.next_ticket) ++impl.next_ticket;
    impl.encoded_world = f.world_id; impl.encoded_context = f.context;
    impl.encoded_depth_reversed = f.depth_reversed;
    impl.encoded_reset = reset;
    impl.encoded_color = Impl::ColorIdentity::of(*input.color); impl.encoded_completion = completion;
    // On the physical M1 Max/macOS27.2.1, reset plus the next coherent call
    // both produced exact current-image copies; generation started at call3.
    // Do not count those seed outputs as generated display frames.
    result.ticket = impl.encoded_ticket;
    result.interpolation_ready = !reset && impl.consecutive_submitted >= 2;
    ++impl.counters.encoded_calls; if (reset) ++impl.counters.reset_calls;
    impl.last_failure = Failure::none; return true;
}

bool ALMetalFrameInterpolator::submitted(Ticket ticket, std::string* error)
{
    auto& impl = *mImpl;
    if (!ticket || ticket != impl.encoded_ticket || !impl.encoded_completion)
        return impl.fail(Failure::invalid_transaction, "Interpolation ticket does not match the encoded command", error);
    const auto status = impl.encoded_completion->status();
    if (status == ALMetalCommandStatus::not_enqueued || status == ALMetalCommandStatus::enqueued ||
        status == ALMetalCommandStatus::unknown)
        return impl.fail(Failure::invalid_transaction, "Interpolation history cannot advance before command submission", error);
    impl.submitted.push_back(std::move(impl.encoded_completion)); impl.encoded_ticket = 0;
    impl.last_world = impl.encoded_world; impl.last_context = impl.encoded_context; impl.last_color = impl.encoded_color;
    impl.last_depth_reversed = impl.encoded_depth_reversed;
    if (impl.encoded_reset) impl.consecutive_submitted = 1;
    else if (impl.consecutive_submitted < 2) ++impl.consecutive_submitted;
    impl.needs_reset = false; impl.counters.history_valid = true; ++impl.counters.submitted_calls;
    impl.poll(); impl.last_failure = Failure::none; return true;
}

void ALMetalFrameInterpolator::abandon(Ticket ticket) noexcept
{
    auto& impl = *mImpl;
    if (ticket && ticket == impl.encoded_ticket)
    {
        impl.encoded_ticket = 0; impl.encoded_completion.reset();
        ++impl.counters.abandoned_calls; impl.invalidate();
    }
}
void ALMetalFrameInterpolator::invalidate() noexcept { mImpl->invalidate(); }
ALMetalFrameInterpolatorFailure ALMetalFrameInterpolator::lastFailure() const noexcept { return mImpl->last_failure; }
ALMetalFrameInterpolatorStats ALMetalFrameInterpolator::stats() const noexcept
{
    auto result = mImpl->counters;
    result.pending_submissions = static_cast<std::uint32_t>(mImpl->submitted.size());
    return result;
}
