/**
 * @file almetalsurface.mm
 * @brief SDL-window Cocoa overlay and CAMetalLayer drawable lifecycle.
 *
 * $LicenseInfo:firstyear=2026&license=viewerlgpl$
 * Alchemy Viewer Source Code
 * Copyright (C) 2026, Alchemy Viewer Project
 * $/LicenseInfo$
 */

#include "almetalsurface.h"
#include "almetalpairedpresentationpolicy.h"
#include "almetalsurfacecallback.h"

#import <AppKit/AppKit.h>
#import <Metal/Metal.h>
#import <QuartzCore/CAMetalLayer.h>
#import <QuartzCore/CATransaction.h>

#include <SDL3/SDL.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <limits>
#include <mutex>
#include <new>
#include <utility>

// The product keeps SDL responsible for window/input lifecycle while this
// non-interactive Cocoa child view owns the sole drawable CAMetalLayer. Using
// the explicit view keeps layer format, opacity, drawable count and resize
// semantics under the native renderer without asking SDL to create a second
// graphics backend.
@interface ALMetalOverlayView : NSView
@end

@implementation ALMetalOverlayView

+ (Class)layerClass
{
    return [CAMetalLayer class];
}

- (BOOL)wantsUpdateLayer
{
    return YES;
}

- (CALayer*)makeBackingLayer
{
    return [CAMetalLayer layer];
}

- (NSView*)hitTest:(NSPoint)point
{
    return nil;
}

@end

namespace
{
    void setError(std::string* destination, const std::string& message)
    {
        if (destination)
        {
            *destination = message;
        }
    }

    bool requireMainThread(std::string* error)
    {
        if ([NSThread isMainThread])
        {
            return true;
        }
        setError(error, "SDL Metal surface mutation must run on the main thread");
        return false;
    }

    MTLPixelFormat pixelFormat(ALMetalSurfaceFormat format)
    {
        switch (format)
        {
            case ALMetalSurfaceFormat::bgra8_unorm:      return MTLPixelFormatBGRA8Unorm;
            case ALMetalSurfaceFormat::bgra8_unorm_srgb: return MTLPixelFormatBGRA8Unorm_sRGB;
            case ALMetalSurfaceFormat::bgr10_xr:         return MTLPixelFormatBGR10_XR;
            case ALMetalSurfaceFormat::rgba16_float:     return MTLPixelFormatRGBA16Float;
        }
        return MTLPixelFormatInvalid;
    }

    CGColorSpaceRef createColorSpace(bool extended_dynamic_range)
    {
        if (extended_dynamic_range)
        {
            // Scene and authored UI RGB use sRGB primaries. Core Animation
            // performs the display-profile conversion; do not relabel them P3.
            return CGColorSpaceCreateWithName(kCGColorSpaceExtendedLinearSRGB);
        }
        return CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
    }

    struct PairedPresentationOwner;
    struct PairedPresentationState
    {
        std::mutex mutex;
        std::atomic<unsigned> pending{0};
        bool alive = true;
        std::uint64_t epoch = 1, generation = 0, next_pair = 1;
        std::string cancellation_reason = "surface generation changed";
        ALMetalPresentationVisibility visibility;
        ALMetalPairedPresentationPolicy timeline;
        double last_issued_real_deadline = 0.;
        std::array<std::weak_ptr<PairedPresentationOwner>, 2> active;
        void invalidate(std::uint64_t new_generation, const char* reason) noexcept;
    };

    struct PairedPresentationOwner
    {
        std::shared_ptr<PairedPresentationState> state;
        std::shared_ptr<const void> consumers;
        ALMetalSurface::PairObserver observer;
        std::mutex event_mutex;
        ALMetalSurfacePairEvent event;
        std::uint64_t epoch = 0;
        double half_interval = 0.;
        std::atomic<unsigned> presented_mask{0};
        std::atomic<bool> retired{false};
        std::atomic<bool> gpu_complete{false};
        bool reserved = false;

        void observe(const ALMetalSurfacePairEvent& value) const noexcept
        { try { if (observer) observer(value); } catch (...) {} }
        bool retire() noexcept
        {
            if (!reserved) return false;
            if (!retired.exchange(true, std::memory_order_acq_rel))
            {
                consumers.reset();
                state->pending.fetch_sub(1, std::memory_order_acq_rel);
                return true;
            }
            return false;
        }
        void retireUnobserved(double now) noexcept
        {
            if (retired.load(std::memory_order_acquire) ||
                !gpu_complete.load(std::memory_order_acquire) ||
                presented_mask.load(std::memory_order_acquire) == 3) return;
            try
            {
                ALMetalSurfacePairEvent value;
                { std::lock_guard lock(event_mutex); value = event; }
                if (!ALMetalPairedPresentationPolicy::unobservedRetirementDue(now,
                    value.real_deadline, gpu_complete.load(std::memory_order_acquire),
                    presented_mask.load(std::memory_order_acquire) == 3) || !retire()) return;
                {
                    std::lock_guard lock(state->mutex);
                    value.old_epoch = !state->alive || state->epoch != epoch ||
                        state->generation != value.surface_generation;
                }
                value.kind = ALMetalSurfacePairEventKind::cancelled;
                value.reason = "GPU-complete pair retired after presentation callback timeout; display outcome unknown";
                observe(value);
            }
            catch (...) {}
        }
        void presented(bool generated, double time) noexcept
        {
            const unsigned bit = generated ? 1u : 2u;
            const auto prior = presented_mask.fetch_or(bit, std::memory_order_acq_rel);
            if (prior & bit) return;
            try
            {
                ALMetalSurfacePairEvent value;
                { std::lock_guard lock(event_mutex); value = event; }
                {
                    std::lock_guard lock(state->mutex);
                    value.old_epoch = !state->alive || state->epoch != epoch ||
                        state->generation != value.surface_generation;
                }
                value.kind = generated ? ALMetalSurfacePairEventKind::generatedPresented
                                       : ALMetalSurfacePairEventKind::realPresented;
                value.presented_time = time;
                if (!std::isfinite(time) || time <= 0.)
                    value.reason = "drawable was skipped or not presented; cause unknown";
                observe(value);
            }
            catch (...) {}
            if ((prior | bit) == 3) retire();
        }
        ~PairedPresentationOwner()
        {
            if (reserved && !retired.load(std::memory_order_acquire))
            {
                try
                {
                    auto value = event;
                    value.kind = ALMetalSurfacePairEventKind::cancelled;
                    value.reason = "paired command abandoned before presentation retirement";
                    observe(value);
                }
                catch (...) {}
            }
            retire();
        }
    };

    void PairedPresentationState::invalidate(std::uint64_t new_generation, const char* reason) noexcept
    {
        // Caller holds mutex, including across the native layer change.
        ++epoch; generation = new_generation;
        try { cancellation_reason = reason ? reason : "paired presentation cancelled"; }
        catch (...) { cancellation_reason.clear(); }
        timeline.reset();
        for (auto& weak : active)
            if (const auto pair = weak.lock(); pair && pair->gpu_complete.load(std::memory_order_acquire))
            {
                // Native drawable copies no longer read the source pool.
                // Already-issued timestamps remain observable, not revocable.
                pair->retire(); weak.reset();
            }
    }

    void completePresentationPair(const std::shared_ptr<PairedPresentationOwner>& pair,
        id<CAMetalDrawable> generated, id<CAMetalDrawable> real, id<MTLCommandBuffer> command)
    try
    {
        std::unique_lock event_lock(pair->event_mutex);
        auto& event = pair->event;
        event.gpu_completion_time = CACurrentMediaTime();
        event.native_command_status = static_cast<std::uint32_t>(command.status);
        event.native_error_code = command.error.code;
        pair->gpu_complete.store(true, std::memory_order_release);
        {
            std::lock_guard lock(pair->state->mutex);
            event.old_epoch = !pair->state->alive || pair->state->epoch != pair->epoch ||
                pair->state->generation != event.surface_generation;
            event.visibility = pair->state->visibility;
            event.visibility_age_seconds = event.visibility.sampled_host_time > 0.
                ? std::max(0., event.gpu_completion_time - event.visibility.sampled_host_time)
                : std::numeric_limits<double>::infinity();
        }
        if (command.status != MTLCommandBufferStatusCompleted)
        {
            event.kind = ALMetalSurfacePairEventKind::gpuFailed;
            event.reason = "paired UI/copy command did not complete successfully";
            const auto observed = event; event_lock.unlock();
            pair->observe(observed); pair->retire(); return;
        }
        event.gpu_start_time = command.GPUStartTime;
        event.gpu_end_time = command.GPUEndTime;
        bool accepted = false;
        @try
        {
            // Only native presentation and scalar state are protected here.
            // No observer, AppKit call, GPU wait or main-queue dispatch runs
            // under this lock. Surface mutation takes the same short lock.
            std::lock_guard lock(pair->state->mutex);
            auto& state = *pair->state;
            event.visibility = state.visibility;
            const double now = CACurrentMediaTime();
            event.visibility_age_seconds = event.visibility.sampled_host_time > 0.
                ? std::max(0., now - event.visibility.sampled_host_time)
                : std::numeric_limits<double>::infinity();
            if (!state.alive || state.epoch != pair->epoch || state.generation != event.surface_generation)
            {
                event.old_epoch = true;
                event.reason = state.cancellation_reason.empty()
                    ? "surface presentation epoch changed" : state.cancellation_reason;
            }
            else if (!event.visibility.known || !event.visibility.visible)
                event.reason = event.visibility.reason.empty() ? "window visibility is unknown" : event.visibility.reason;
            else if (event.visibility_age_seconds > .5)
                event.reason = "main-thread window visibility snapshot is stale";
            else
            {
                ALMetalPairedPresentationPolicy::Deadlines deadlines;
                // Already-issued native requests cannot be unscheduled. A
                // newer epoch may not overtake that finite old-epoch tail.
                state.timeline.previous_real_deadline = std::max(
                    state.timeline.previous_real_deadline, state.last_issued_real_deadline);
                if (!state.timeline.plan(now, pair->half_interval, deadlines))
                    event.reason = "paired host-deadline policy rejected the interval or future horizon";
                else
                {
                    event.request_time = now;
                    event.generated_deadline = deadlines.generated;
                    event.real_deadline = deadlines.real;
                    // pair is a reference parameter. Each native block must
                    // own a value copy after the completed block has returned.
                    [generated addPresentedHandler:ALMetalSurfaceCallbacks::makePresentedHandler(pair,true)];
                    [real addPresentedHandler:ALMetalSurfaceCallbacks::makePresentedHandler(pair,false)];
                    // Work has completed. Distinct future absolute deadlines
                    // cannot collapse because the producer finished GPU-late.
                    // This conservative experiment intentionally adds latency.
                    [generated presentAtTime:deadlines.generated];
                    state.last_issued_real_deadline = std::max(
                        state.last_issued_real_deadline, deadlines.generated);
                    [real presentAtTime:deadlines.real];
                    state.last_issued_real_deadline = deadlines.real;
                    accepted = true;
                }
            }
        }
        @catch (NSException*) { event.reason = "native paired presentation raised an exception"; }
        event.kind = accepted ? ALMetalSurfacePairEventKind::scheduled : ALMetalSurfacePairEventKind::cancelled;
        const auto observed = event; event_lock.unlock();
        pair->observe(observed);
        if (!accepted) pair->retire();
    }
    catch (...) { pair->retire(); }
}

struct ALMetalDrawable::Impl
{
    id<CAMetalDrawable> drawable = nil;
    id<MTLTexture> texture = nil;
    std::uint32_t width = 0;
    std::uint32_t height = 0;
    std::uint64_t generation = 0;
    bool presented = false;
    ALMetalResourcePlanning::View resource_view;
};

struct ALMetalSurface::Impl
{
    SDL_Window* window = nullptr;
    NSView* view = nil;
    CAMetalLayer* layer = nil;
    id<MTLDevice> device = nil;
    std::shared_ptr<PairedPresentationState> paired;
};

ALMetalDrawable::ALMetalDrawable(std::unique_ptr<Impl> impl)
: mImpl(std::move(impl))
{
}

ALMetalDrawable::~ALMetalDrawable() = default;

const ALMetalResourcePlanning::View& ALMetalDrawable::resourceView() const noexcept
{
    static const ALMetalResourcePlanning::View empty;
    return mImpl ? mImpl->resource_view : empty;
}

bool ALMetalDrawable::prepareResourceUse(const ALMetalDevice& device, std::string* error)
{
    if (!mImpl || !mImpl->texture || mImpl->presented ||
        device.nativeHandle() != (__bridge void*)mImpl->texture.device)
    {
        setError(error, "Metal drawable resource use requires its current device and unpresented generation");
        return false;
    }
    if (mImpl->resource_view)
    {
        const auto& registry = device.resourcePlan();
        if (registry && registry->containsCurrent(mImpl->resource_view) &&
            mImpl->resource_view.nativeIdentity() == (__bridge void*)mImpl->texture) return true;
        setError(error, "Metal drawable backing belongs to another resource plan");
        return false;
    }
    ALMetalResourcePlanning::Description description;
    description.kind = ALMetalResourcePlanning::Kind::texture;
    description.origin = ALMetalResourcePlanning::Origin::external_unknown;
    return device.registerNativeBacking((__bridge void*)mImpl->texture,
        description, mImpl->resource_view, error);
}

void* ALMetalDrawable::nativeHandle() const noexcept
{
    return mImpl ? (__bridge void*)mImpl->drawable : nullptr;
}

void* ALMetalDrawable::nativeTexture() const noexcept
{
    return mImpl ? (__bridge void*)mImpl->texture : nullptr;
}

std::uint32_t ALMetalDrawable::width() const noexcept
{
    return mImpl ? mImpl->width : 0;
}

std::uint32_t ALMetalDrawable::height() const noexcept
{
    return mImpl ? mImpl->height : 0;
}

std::uint64_t ALMetalDrawable::generation() const noexcept
{
    return mImpl ? mImpl->generation : 0;
}

bool ALMetalDrawable::wasPresented() const noexcept
{
    return mImpl && mImpl->presented;
}

ALMetalSurface::ALMetalSurface(std::unique_ptr<Impl> impl, ALMetalSurfaceInfo info)
: mImpl(std::move(impl)),
  mInfo(std::move(info))
{
}

ALMetalSurface::~ALMetalSurface()
{
    if (mImpl && mImpl->paired)
    {
        std::lock_guard lock(mImpl->paired->mutex);
        mImpl->paired->alive = false;
        mImpl->paired->invalidate(mInfo.generation, "surface was destroyed");
    }
    if (!mImpl || !mImpl->view)
    {
        return;
    }

    mImpl->layer = nil;
    NSView* view = mImpl->view;
    mImpl->view = nil;
    if ([NSThread isMainThread])
    {
        [view removeFromSuperview];
    }
    else
    {
        // AppKit view destruction is a main-thread operation. Viewer shutdown
        // normally already is there; keep exceptional teardown deterministic.
        dispatch_sync(dispatch_get_main_queue(), ^{
            [view removeFromSuperview];
        });
    }
}

std::unique_ptr<ALMetalSurface> ALMetalSurface::create(
    SDL_Window* window,
    const ALMetalDevice& device,
    const ALMetalSurfaceConfig& config,
    std::string* error)
{
    @autoreleasepool
    {
        if (!requireMainThread(error))
        {
            return nullptr;
        }
        if (!window)
        {
            setError(error, "Cannot create a Metal surface for a null SDL window");
            return nullptr;
        }
        if (!device.nativeHandle())
        {
            setError(error, "Cannot create a Metal surface without a Metal device");
            return nullptr;
        }
        if (config.maximum_drawable_count < 2 || config.maximum_drawable_count > 3)
        {
            setError(error, "CAMetalLayer maximumDrawableCount must be 2 or 3");
            return nullptr;
        }
        const MTLPixelFormat format = pixelFormat(config.format);
        if (format == MTLPixelFormatInvalid)
        {
            setError(error, "Unsupported Metal surface pixel format");
            return nullptr;
        }

        SDL_PropertiesID window_properties = SDL_GetWindowProperties(window);
        NSWindow* native_window = (__bridge NSWindow*)SDL_GetPointerProperty(
            window_properties, SDL_PROP_WINDOW_COCOA_WINDOW_POINTER, nullptr);
        NSView* container = native_window.contentView;
        if (!native_window || !container)
        {
            setError(error, "SDL window does not expose its Cocoa window and content view");
            return nullptr;
        }

        ALMetalOverlayView* view = [[ALMetalOverlayView alloc] initWithFrame:container.bounds];
        view.autoresizingMask = NSViewWidthSizable | NSViewHeightSizable;
        view.wantsLayer = YES;
        CAMetalLayer* layer = (CAMetalLayer*)view.layer;
        if (!layer)
        {
            setError(error, "Could not create the Cocoa CAMetalLayer overlay");
            return nullptr;
        }
        [container addSubview:view];

        id<MTLDevice> native_device = (__bridge id<MTLDevice>)device.nativeHandle();
        layer.device = native_device;
        layer.pixelFormat = format;
        layer.framebufferOnly = config.framebuffer_only;
        layer.maximumDrawableCount = config.maximum_drawable_count;
        layer.displaySyncEnabled = config.display_sync_enabled;
        layer.allowsNextDrawableTimeout = config.allows_next_drawable_timeout;
        layer.presentsWithTransaction = NO;
        layer.opaque = config.opaque;
        layer.wantsExtendedDynamicRangeContent = config.extended_dynamic_range;
        layer.toneMapMode = config.extended_dynamic_range
            ? CAToneMapModeNever : CAToneMapModeAutomatic;
        layer.EDRMetadata = nil;

        CGColorSpaceRef color_space = createColorSpace(config.extended_dynamic_range);
        if (!color_space)
        {
            [view removeFromSuperview];
            setError(error, "Could not create the Metal display output color space");
            return nullptr;
        }
        layer.colorspace = color_space;
        CGColorSpaceRelease(color_space);

        auto impl = std::make_unique<Impl>();
        impl->window = window;
        impl->view = view;
        impl->layer = layer;
        impl->device = native_device;

        ALMetalSurfaceInfo info;
        info.format = config.format;
        info.maximum_drawable_count = config.maximum_drawable_count;
        info.display_sync_enabled = config.display_sync_enabled;
        info.framebuffer_only = config.framebuffer_only;
        info.extended_dynamic_range = config.extended_dynamic_range;
        info.opaque = config.opaque;

        auto surface = std::unique_ptr<ALMetalSurface>(new ALMetalSurface(std::move(impl), info));
        if (!surface->resizeFromWindow(error))
        {
            return nullptr;
        }
        return surface;
    }
}

const ALMetalSurfaceInfo& ALMetalSurface::info() const noexcept
{
    return mInfo;
}

void* ALMetalSurface::nativeLayer() const noexcept
{
    return mImpl ? (__bridge void*)mImpl->layer : nullptr;
}

bool ALMetalSurface::resizeFromWindow(std::string* error)
{
    if (!requireMainThread(error))
    {
        return false;
    }
    if (!mImpl || !mImpl->window)
    {
        setError(error, "Metal surface has no SDL window");
        return false;
    }

    int width = 0;
    int height = 0;
    if (!SDL_GetWindowSizeInPixels(mImpl->window, &width, &height))
    {
        setError(error, std::string("SDL_GetWindowSizeInPixels failed: ") + SDL_GetError());
        return false;
    }
    return resize(static_cast<std::uint32_t>(std::max(width, 1)),
                  static_cast<std::uint32_t>(std::max(height, 1)), error);
}

bool ALMetalSurface::resize(std::uint32_t width, std::uint32_t height, std::string* error)
{
    if (!requireMainThread(error))
    {
        return false;
    }
    if (!mImpl || !mImpl->layer)
    {
        setError(error, "Metal surface has no CAMetalLayer");
        return false;
    }
    if (width == 0 || height == 0)
    {
        setError(error, "Metal drawable size must be non-zero");
        return false;
    }

    // NSView does not guarantee that a custom backing layer follows a window
    // across Retina/non-Retina displays. drawableSize remains explicit pixels;
    // contentsScale keeps Core Animation's logical composition in agreement.
    const CGFloat backing_scale = mImpl->view.window.backingScaleFactor;
    std::unique_lock<std::mutex> pair_lock;
    if (mImpl->paired) pair_lock = std::unique_lock(mImpl->paired->mutex);
    mImpl->layer.contentsScale = backing_scale > 0.0 ? backing_scale : 1.0;
    if (mInfo.width == width && mInfo.height == height)
    {
        return true;
    }

    mImpl->layer.drawableSize = CGSizeMake(width, height);
    mInfo.width = width;
    mInfo.height = height;
    ++mInfo.generation;
    if (mImpl->paired) mImpl->paired->invalidate(mInfo.generation, "surface was resized");
    return true;
}

bool ALMetalSurface::setDisplaySyncEnabled(bool enabled, std::string* error)
{
    if (!requireMainThread(error))
    {
        return false;
    }
    if (!mImpl || !mImpl->layer)
    {
        setError(error, "Metal surface has no CAMetalLayer");
        return false;
    }
    std::unique_lock<std::mutex> pair_lock;
    if (mImpl->paired) pair_lock = std::unique_lock(mImpl->paired->mutex);
    if (mInfo.display_sync_enabled == enabled) return true;
    mImpl->layer.displaySyncEnabled = enabled;
    mInfo.display_sync_enabled = enabled;
    if (mImpl->paired) mImpl->paired->invalidate(mInfo.generation, "display synchronization changed");
    return true;
}

bool ALMetalSurface::setOpaque(bool opaque, std::string* error)
{
    if (!requireMainThread(error))
    {
        return false;
    }
    if (!mImpl || !mImpl->layer)
    {
        setError(error, "Metal surface has no CAMetalLayer");
        return false;
    }
    if (mInfo.opaque == opaque)
    {
        return true;
    }
    std::unique_lock<std::mutex> pair_lock;
    if (mImpl->paired) pair_lock = std::unique_lock(mImpl->paired->mutex);
    mImpl->layer.opaque = opaque;
    mInfo.opaque = opaque;
    if (mImpl->paired) mImpl->paired->invalidate(mInfo.generation, "surface opacity changed");
    return true;
}

ALMetalDisplayCapabilities ALMetalSurface::displayCapabilities() const
{
    ALMetalDisplayCapabilities result;
    if (![NSThread isMainThread] || !mImpl || !mImpl->view)
    {
        return result;
    }
    NSScreen* screen = mImpl->view.window.screen;
    if (!screen)
    {
        return result;
    }
    result.display_id = screen.CGDirectDisplayID;
    const double current = screen.maximumExtendedDynamicRangeColorComponentValue;
    const double potential = screen.maximumPotentialExtendedDynamicRangeColorComponentValue;
    if (result.display_id == 0 || !std::isfinite(current) || current < 1.0 ||
        !std::isfinite(potential) || potential < 1.0 ||
        potential > std::numeric_limits<float>::max())
    {
        return result;
    }
    result.known = true;
    result.application_suppressed = NSApp.applicationShouldSuppressHighDynamicRangeContent;
    result.potential_headroom = static_cast<float>(potential);
    result.current_headroom = static_cast<float>(std::min(current, potential));
    return result;
}

ALMetalPresentationVisibility ALMetalSurface::presentationVisibility() const
{
    ALMetalPresentationVisibility result;
    result.sampled_host_time = CACurrentMediaTime();
    if (![NSThread isMainThread])
    {
        result.reason = "window visibility requires a main-thread observation";
        return result;
    }
    if (!mImpl || !mImpl->view || !mImpl->layer)
        result.reason = "surface overlay is unavailable";
    else
    {
        NSWindow* window = mImpl->view.window;
        result.layer_attached = window && mImpl->view.superview &&
            mImpl->view.layer == mImpl->layer && ![mImpl->view isHiddenOrHasHiddenAncestor];
        result.known = window != nil;
        if (window)
        {
            result.window_visible = window.visible;
            result.miniaturized = window.miniaturized;
            result.occluded = (window.occlusionState & NSWindowOcclusionStateVisible) == 0;
            result.application_hidden = NSApp.hidden;
        }
        result.visible = result.known && result.window_visible && !result.miniaturized &&
            !result.occluded && !result.application_hidden && result.layer_attached;
        if (!result.known) result.reason = "overlay has no actual Cocoa window";
        else if (!result.layer_attached) result.reason = "surface overlay is detached or hidden";
        else if (result.miniaturized) result.reason = "window is miniaturized";
        else if (result.application_hidden) result.reason = "application is hidden";
        else if (!result.window_visible) result.reason = "window is not visible";
        else if (result.occluded) result.reason = "window is occluded";
    }
    if (mImpl && mImpl->paired)
    {
        std::array<std::shared_ptr<PairedPresentationOwner>, 2> active;
        {
            std::lock_guard lock(mImpl->paired->mutex);
            mImpl->paired->visibility = result;
            for (std::size_t index = 0; index != active.size(); ++index)
                active[index] = mImpl->paired->active[index].lock();
        }
        // Never acquire a pair's event lock or invoke an observer while the
        // Surface mutation lock is held. Completion uses the opposite phase.
        for (const auto& pair : active)
            if (pair) pair->retireUnobserved(result.sampled_host_time);
    }
    return result;
}

void ALMetalSurface::cancelPendingPairs(const char* reason) noexcept
{
    if (![NSThread isMainThread] || !mImpl || !mImpl->paired) return;
    std::lock_guard lock(mImpl->paired->mutex);
    mImpl->paired->invalidate(mInfo.generation, reason);
}

double ALMetalSurface::lastPairedPresentationDeadline() const noexcept
{
    if (!mImpl || !mImpl->paired) return 0.;
    std::lock_guard lock(mImpl->paired->mutex);
    return mImpl->paired->last_issued_real_deadline;
}

double ALMetalSurface::pairedPresentationTailSeconds() const noexcept
{
    return std::max(0., lastPairedPresentationDeadline() - CACurrentMediaTime());
}

bool ALMetalSurface::setDisplayOutput(bool edr, std::string* error)
{
    if (!requireMainThread(error))
    {
        return false;
    }
    if (!mImpl || !mImpl->layer)
    {
        setError(error, "Metal surface has no CAMetalLayer");
        return false;
    }
    const auto format = edr ? ALMetalSurfaceFormat::rgba16_float
                            : ALMetalSurfaceFormat::bgra8_unorm;
    if (mInfo.format == format && mInfo.extended_dynamic_range == edr)
    {
        return true;
    }
    CGColorSpaceRef color_space = createColorSpace(edr);
    if (!color_space)
    {
        setError(error, "Could not create the Metal display output color space");
        return false;
    }

    // Caller serializes this transition against frame acquisition/submission.
    // Keep Core Animation's format and interpretation in one layer update.
    std::unique_lock<std::mutex> pair_lock;
    if (mImpl->paired) pair_lock = std::unique_lock(mImpl->paired->mutex);
    [CATransaction begin];
    [CATransaction setDisableActions:YES];
    mImpl->layer.pixelFormat = pixelFormat(format);
    mImpl->layer.colorspace = color_space;
    mImpl->layer.wantsExtendedDynamicRangeContent = edr;
    mImpl->layer.toneMapMode = edr ? CAToneMapModeNever : CAToneMapModeAutomatic;
    mImpl->layer.EDRMetadata = nil; // Values are already display-referred/mapped.
    [CATransaction commit];
    CGColorSpaceRelease(color_space);

    mInfo.format = format;
    mInfo.extended_dynamic_range = edr;
    ++mInfo.generation;
    if (mImpl->paired) mImpl->paired->invalidate(mInfo.generation, "surface display output changed");
    return true;
}

std::unique_ptr<ALMetalDrawable> ALMetalSurface::nextDrawable(std::string* error)
{
    @autoreleasepool
    {
        if (!mImpl || !mImpl->layer)
        {
            setError(error, "Metal surface has no CAMetalLayer");
            return nullptr;
        }
        id<CAMetalDrawable> drawable = [mImpl->layer nextDrawable];
        if (!drawable)
        {
            setError(error, "CAMetalLayer returned no drawable (window may be occluded or drawable-starved)");
            return nullptr;
        }
        if (!drawable.texture || drawable.texture.pixelFormat != pixelFormat(mInfo.format))
        {
            setError(error, "CAMetalLayer returned a drawable with an obsolete output format");
            return nullptr;
        }

        auto impl = std::make_unique<ALMetalDrawable::Impl>();
        impl->drawable = drawable;
        impl->texture = drawable.texture;
        impl->width = static_cast<std::uint32_t>(drawable.texture.width);
        impl->height = static_cast<std::uint32_t>(drawable.texture.height);
        impl->generation = mInfo.generation;
        return std::unique_ptr<ALMetalDrawable>(new ALMetalDrawable(std::move(impl)));
    }
}

bool ALMetalSurface::present(
    ALMetalCommandBuffer& command_buffer,
    ALMetalDrawable& drawable,
    std::string* error,
    double previous_minimum_duration,
    std::function<void(double)> presented_handler)
{
    return presentWithTiming(command_buffer, drawable, error,
        previous_minimum_duration, std::move(presented_handler), 0.);
}

bool ALMetalSurface::presentRealAfterPairs(ALMetalCommandBuffer& command_buffer,
    ALMetalDrawable& drawable, std::function<void(double)> presented_handler, std::string* error)
{
    if (!requireMainThread(error)) return false;
    if (!mImpl || !mImpl->paired)
        return present(command_buffer, drawable, error, 0., std::move(presented_handler));
    presentationVisibility(); // Only a previously enabled pair has a tail to retire.
    std::lock_guard lock(mImpl->paired->mutex);
    const double now = CACurrentMediaTime();
    const double tail = mImpl->paired->last_issued_real_deadline;
    const double deadline = tail > now ? tail + ALMetalPairedPresentationPolicy::scheduling_lead : 0.;
    if (deadline > 0. && deadline - now > ALMetalPairedPresentationPolicy::maximum_future_lead)
    {
        setError(error, "Real-only fallback would exceed the bounded paired presentation tail");
        return false;
    }
    const bool registered = presentWithTiming(command_buffer, drawable, error,
        0., std::move(presented_handler), deadline);
    if (registered && deadline > 0.) mImpl->paired->last_issued_real_deadline = deadline;
    return registered;
}

bool ALMetalSurface::presentWithTiming(ALMetalCommandBuffer& command_buffer,
    ALMetalDrawable& drawable, std::string* error, double previous_minimum_duration,
    std::function<void(double)> presented_handler, double absolute_host_time)
{
    if (!std::isfinite(previous_minimum_duration) || previous_minimum_duration < 0. ||
        previous_minimum_duration > .5 || !std::isfinite(absolute_host_time) || absolute_host_time < 0.)
    {
        setError(error, "Invalid previous-drawable minimum duration");
        return false;
    }
    if (!mImpl || !mImpl->layer || !mImpl->device)
    {
        setError(error, "Metal surface is unavailable");
        return false;
    }
    if (!drawable.mImpl || !drawable.mImpl->drawable)
    {
        setError(error, "Cannot present an empty Metal drawable");
        return false;
    }
    if (drawable.mImpl->presented)
    {
        setError(error, "Metal drawable was already presented");
        return false;
    }
    if (drawable.mImpl->generation != mInfo.generation)
    {
        setError(error, "Metal drawable belongs to an obsolete surface generation");
        return false;
    }
    if (command_buffer.isCommitted())
    {
        setError(error, "Cannot attach presentation to an already committed command buffer");
        return false;
    }
    if (command_buffer.nativeDevice() != (__bridge void*)mImpl->device)
    {
        setError(error, "Metal command buffer and drawable use different devices");
        return false;
    }

    // Older raw color-pass callers retain their explicit opaque scope. The
    // ordinary UI producer imports once before rendering and shares this
    // exact identity through the presentation read.
    if (!drawable.mImpl->resource_view && !command_buffer.registerExternalBacking(
            (__bridge void*)drawable.mImpl->texture, drawable.mImpl->resource_view, error)) return false;
    std::uint64_t resource_pass = 0;
    if (!command_buffer.beginResourcePass(ALMetalResourcePlanning::Pass::present, resource_pass, error)) return false;
    if (!command_buffer.useResource(drawable.mImpl->resource_view, ALMetalResourcePlanning::Access::read, error))
    {
        command_buffer.endResourcePass(resource_pass, nullptr);
        return false;
    }
    id<MTLCommandBuffer> native_command =
        (__bridge id<MTLCommandBuffer>)command_buffer.nativeHandleForDeclaredResources();
    if (!native_command)
    {
        command_buffer.endResourcePass(resource_pass, nullptr);
        setError(error, "Metal command buffer has no native handle");
        return false;
    }
    if (presented_handler)
    {
        [drawable.mImpl->drawable addPresentedHandler:^(id<MTLDrawable> value) {
            presented_handler(value.presentedTime);
        }];
    }
    // This duration applies to the PREVIOUS drawable. There is no
    // CAMetalDisplayLink in this existing presentation owner.
    if (absolute_host_time > 0.)
        [native_command presentDrawable:drawable.mImpl->drawable atTime:absolute_host_time];
    else if (previous_minimum_duration > 0.)
        [native_command presentDrawable:drawable.mImpl->drawable
                 afterMinimumDuration:previous_minimum_duration];
    else [native_command presentDrawable:drawable.mImpl->drawable];
    if (!command_buffer.endResourcePass(resource_pass, error)) return false;
    drawable.mImpl->presented = true;
    return true;
}

bool ALMetalSurface::presentPair(ALMetalCommandBuffer& command_buffer,
    ALMetalDrawable& generated, ALMetalDrawable& real, double half_interval,
    std::shared_ptr<const void> consumers_owner, PairObserver observer, std::string* error)
try
{
    if (!requireMainThread(error)) return false;
    if (!std::isfinite(half_interval) || half_interval <= 0. ||
        half_interval > ALMetalPairedPresentationPolicy::maximum_half_interval || !consumers_owner)
    { setError(error, "Paired presentation requires a bounded half interval and retained consumers"); return false; }
    if (!mImpl || !mImpl->layer || !mImpl->device || mInfo.maximum_drawable_count != 3)
    { setError(error, "Paired presentation requires the existing three-drawable surface"); return false; }
    if (command_buffer.isCommitted() || command_buffer.nativeDevice() != (__bridge void*)mImpl->device)
    { setError(error, "Paired presentation requires this device's uncommitted command"); return false; }
    const auto valid = [&](const ALMetalDrawable& value)
    {
        return value.mImpl && value.mImpl->drawable && !value.mImpl->presented &&
            value.mImpl->generation == mInfo.generation &&
            value.mImpl->width == mInfo.width && value.mImpl->height == mInfo.height &&
            value.mImpl->texture.device == mImpl->device &&
            value.mImpl->texture.pixelFormat == pixelFormat(mInfo.format);
    };
    if (!valid(generated) || !valid(real) || generated.nativeHandle() == real.nativeHandle())
    { setError(error, "Paired presentation requires two distinct current compatible drawables"); return false; }
    if (!mImpl->paired)
    {
        mImpl->paired = std::make_shared<PairedPresentationState>();
        mImpl->paired->generation = mInfo.generation;
    }
    const auto visibility = presentationVisibility();
    auto pair = std::make_shared<PairedPresentationOwner>();
    pair->state = mImpl->paired;
    pair->consumers = std::move(consumers_owner); pair->observer = std::move(observer);
    pair->half_interval = half_interval;
    pair->event.surface_generation = mInfo.generation;
    pair->event.generated_drawable_id = generated.mImpl->drawable.drawableID;
    pair->event.real_drawable_id = real.mImpl->drawable.drawableID;
    pair->event.visibility = visibility;
    {
        std::lock_guard lock(pair->state->mutex);
        if (!pair->state->alive || pair->state->pending.load(std::memory_order_acquire) >= 2)
        { setError(error, "Paired presentation has reached its two-pair completion/presentation bound"); return false; }
        pair->event.pair_id = pair->state->next_pair++;
        if (!pair->state->next_pair) ++pair->state->next_pair;
        pair->epoch = pair->state->epoch;
        pair->state->pending.fetch_add(1, std::memory_order_acq_rel); pair->reserved = true;
        bool retained = false;
        for (auto& weak : pair->state->active)
            if (auto active = weak.lock(); !active || active->retired.load(std::memory_order_acquire))
            { weak = pair; retained = true; break; }
        if (!retained)
        { setError(error, "Paired presentation active slots do not match its completion bound"); return false; }
    }
    for (auto* drawable : {&generated, &real})
        if (!drawable->mImpl->resource_view && !command_buffer.registerExternalBacking(
            (__bridge void*)drawable->mImpl->texture, drawable->mImpl->resource_view, error)) return false;
    std::uint64_t resource_pass = 0;
    if (!command_buffer.beginResourcePass(ALMetalResourcePlanning::Pass::present, resource_pass, error)) return false;
    const bool resources = command_buffer.useResource(generated.mImpl->resource_view,
            ALMetalResourcePlanning::Access::read, error) &&
        command_buffer.useResource(real.mImpl->resource_view,
            ALMetalResourcePlanning::Access::read, error);
    // The declared-resource native accessor is valid only inside this pass.
    // Acquiring it after endResourcePass deterministically rejects every pair
    // when the production planner is enabled (unlike disabled-mode fixtures).
    auto native = resources ? (__bridge id<MTLCommandBuffer>)
        command_buffer.nativeHandleForDeclaredResources() : nil;
    const bool ended = command_buffer.endResourcePass(resource_pass, error);
    if (!resources || !ended) return false;
    if (!native) { setError(error, "Paired presentation command has no declared native handle"); return false; }
    id<CAMetalDrawable> generated_native = generated.mImpl->drawable;
    id<CAMetalDrawable> real_native = real.mImpl->drawable;
    // The block owns the native drawables independently of their C++ wrappers;
    // it has no Surface, NSView or NSWindow pointer. On uncommitted abandonment
    // its RAII pair releases the reservation and consumer lease without waiting.
    [native addCompletedHandler:^(id<MTLCommandBuffer> completed) {
        @autoreleasepool { completePresentationPair(pair, generated_native, real_native, completed); }
    }];
    generated.mImpl->presented = true; real.mImpl->presented = true;
    return true;
}
catch (const std::bad_alloc&)
{
    setError(error, "Could not retain the bounded paired presentation transaction");
    return false;
}
