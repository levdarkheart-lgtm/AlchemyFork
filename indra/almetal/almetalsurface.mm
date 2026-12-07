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
#include "almetaldisplaylinkpolicy.h"
#include "almetaldiagnostictelemetry.h"

#import <AppKit/AppKit.h>
#import <Metal/Metal.h>
#import <QuartzCore/CAMetalLayer.h>
#import <QuartzCore/CATransaction.h>
#import <QuartzCore/CAMetalDisplayLink.h>

#include <SDL3/SDL.h>

#include <algorithm>
#include <cmath>
#include <limits>
#include <utility>
#include <mutex>
#include <atomic>

namespace
{
    NSString* const display_link_mode = @"AlchemyMetalPresentationDemand";

    std::uint64_t timeNs(double seconds)
    {
        const double ns = seconds * 1.e9;
        return std::isfinite(ns) && ns > 0. && ns < double(UINT64_MAX)
            ? static_cast<std::uint64_t>(ns) : 0;
    }

    struct PresentationEpoch
    {
        explicit PresentationEpoch(std::uint64_t value) : generation(value) {}
        const std::uint64_t generation;
        std::atomic<bool> active{true};
    };

    struct DrawableCompletionOwner
    {
        explicit DrawableCompletionOwner(id<CAMetalDrawable> value) : drawable(value) {}
        id<CAMetalDrawable> drawable;
    };

    struct DisplayLinkState
    {
        // Policy/drawable mutation is confined to the main thread. Presented
        // callbacks use only the separately locked, lifetime-detached census.
        ALMetalDisplayLinkPolicy policy;
        // Main replaces this immutable epoch; Metal scheduling callbacks read
        // only its atomic cancellation bit, never the main-thread policy.
        std::shared_ptr<PresentationEpoch> presentation_epoch;
        id<CAMetalDrawable> pending = nil;
        std::uint64_t next_request = 0;
        bool active = false;
        mutable std::mutex mutex;
        ALMetalDisplayLinkStats stats;
    };
}

@interface ALMetalDisplayLinkDelegate : NSObject<CAMetalDisplayLinkDelegate>
{
@public
    std::shared_ptr<DisplayLinkState> state;
    std::uint64_t generation;
}
@end

@implementation ALMetalDisplayLinkDelegate
- (void)metalDisplayLink:(CAMetalDisplayLink*)link needsUpdate:(CAMetalDisplayLinkUpdate*)update
{
    (void)link;
    if (![NSThread isMainThread] || !state || !state->active ||
        generation != state->policy.generation()) return;
    {
        std::lock_guard lock(state->mutex);
        ++state->stats.callbacks;
    }
    if (state->next_request == UINT64_MAX) return;
    ALMetalDisplayLinkPolicy::Update demand{generation, ++state->next_request,
        update.targetTimestamp, update.targetPresentationTimestamp};
    const double now = CACurrentMediaTime();
    const bool accepted = update.drawable && state->policy.offer(demand, now);
    if (accepted)
        state->pending = update.drawable; // Releases the superseded drawable now.
    if (ALMetalDiagnosticTelemetry::enabled())
        ALMetalDiagnosticTelemetry::recordMetrics({}, "display_link_callback",
            {demand.request, demand.generation, timeNs(demand.target_timestamp),
             timeNs(demand.target_presentation_timestamp), timeNs(now), accepted ? 1u : 0u,
             state->policy.stats().superseded, state->policy.stats().expired});
}
@end

// SDL keeps its native window delegate. Public notifications synchronously
// fence only this surface's callback epoch, without a transition-state latch.
@interface ALMetalSurfaceWindowObserver : NSObject
{
@public
    ALMetalSurface* surface; // Non-owning; cleared on the main thread at teardown.
    __weak NSWindow* window;
}
- (void)fullscreenBoundary:(NSNotification*)notification;
@end

@implementation ALMetalSurfaceWindowObserver
- (void)fullscreenBoundary:(NSNotification*)notification
{
    // AppKit window lifecycle belongs to the main thread. Never queue a raw
    // surface pointer for later delivery or accept another window's boundary.
    if (![NSThread isMainThread]) return;
    NSWindow* expected_window = window;
    if (surface && expected_window && notification.object == expected_window)
        surface->invalidateDisplayLinkUpdates();
}
@end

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
    std::shared_ptr<DisplayLinkState> display_link;
    ALMetalDisplayLinkPolicy::Update demand;
};

struct ALMetalSurface::Impl
{
    SDL_Window* window = nullptr;
    NSView* view = nil;
    CAMetalLayer* layer = nil;
    id<MTLDevice> device = nil;
    CAMetalDisplayLink* display_link = nil;
    ALMetalDisplayLinkDelegate* delegate = nil; // The native delegate is weak.
    ALMetalSurfaceWindowObserver* window_observer = nil;
    std::shared_ptr<DisplayLinkState> demand;
    bool link_enabled = false;
    bool link_suspended = false;
    bool servicing_link = false;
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
    if (!mImpl || !mImpl->view)
    {
        return;
    }

    // Both callback delivery and lifecycle run on the main thread. Invalidation
    // precedes layer removal; the detached presented census may outlive us.
    if ([NSThread isMainThread])
    {
        stopWindowLifecycleObservation();
        stopDisplayLink();
    }
    else dispatch_sync(dispatch_get_main_queue(), ^{
        stopWindowLifecycleObservation();
        stopDisplayLink();
    });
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
        auto observer = [ALMetalSurfaceWindowObserver new];
        if (!observer)
        {
            setError(error, "Could not observe the Cocoa window fullscreen lifecycle");
            return nullptr;
        }
        observer->surface = surface.get();
        observer->window = native_window;
        surface->mImpl->window_observer = observer;
        for (NSNotificationName name in @[
            NSWindowWillEnterFullScreenNotification, NSWindowDidEnterFullScreenNotification,
            NSWindowWillExitFullScreenNotification, NSWindowDidExitFullScreenNotification])
        {
            [[NSNotificationCenter defaultCenter] addObserver:observer
                selector:@selector(fullscreenBoundary:) name:name object:native_window];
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
    mImpl->layer.contentsScale = backing_scale > 0.0 ? backing_scale : 1.0;
    if (mInfo.width == width && mInfo.height == height)
    {
        return true;
    }

    invalidateDisplayLinkUpdates();
    mImpl->layer.drawableSize = CGSizeMake(width, height);
    mInfo.width = width;
    mInfo.height = height;
    ++mInfo.generation;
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
    mImpl->layer.displaySyncEnabled = enabled;
    mInfo.display_sync_enabled = enabled;
    return updateDisplayLink(error);
}

void ALMetalSurface::stopWindowLifecycleObservation()
{
    if (!mImpl || !mImpl->window_observer) return;
    auto observer = mImpl->window_observer;
    observer->surface = nullptr;
    observer->window = nil;
    [[NSNotificationCenter defaultCenter] removeObserver:observer];
    mImpl->window_observer = nil;
}

void ALMetalSurface::stopDisplayLink()
{
    if (!mImpl) return;
    if (!mImpl->display_link) return;
    if (mImpl->demand)
    {
        mImpl->demand->active = false;
        if (mImpl->demand->presentation_epoch)
            mImpl->demand->presentation_epoch->active.store(false, std::memory_order_release);
    }
    mImpl->display_link.delegate = nil;
    [mImpl->display_link invalidate];
    mImpl->display_link = nil;
    mImpl->delegate = nil;
    invalidateDisplayLinkUpdates();
}

bool ALMetalSurface::updateDisplayLink(std::string* error)
{
    const bool wanted = mImpl->link_enabled && !mImpl->link_suspended &&
        mInfo.display_sync_enabled;
    if (!wanted) { stopDisplayLink(); return true; }
    if (mImpl->display_link) return true;
    if (!mImpl->demand) mImpl->demand = std::make_shared<DisplayLinkState>();
    auto delegate = [ALMetalDisplayLinkDelegate new];
    delegate->state = mImpl->demand;
    delegate->generation = mImpl->demand->policy.generation();
    auto link = [[CAMetalDisplayLink alloc] initWithMetalLayer:mImpl->layer];
    if (!link)
    {
        setError(error, "CAMetalDisplayLink setup unavailable; using ordinary native presentation");
        return false;
    }
    link.preferredFrameLatency = 2.f;
    link.delegate = delegate;
    mImpl->delegate = delegate;
    mImpl->display_link = link;
    mImpl->demand->presentation_epoch = std::make_shared<PresentationEpoch>(
        mImpl->demand->policy.generation());
    mImpl->demand->active = true;
    [link addToRunLoop:[NSRunLoop mainRunLoop] forMode:display_link_mode];
    return true;
}

bool ALMetalSurface::setDisplayLinkEnabled(bool enabled, std::string* error)
{
    if (!requireMainThread(error) || !mImpl) return false;
    mImpl->link_enabled = enabled;
    return updateDisplayLink(error);
}

bool ALMetalSurface::setDisplayLinkSuspended(bool suspended, std::string* error)
{
    if (!requireMainThread(error) || !mImpl) return false;
    mImpl->link_suspended = suspended;
    return updateDisplayLink(error);
}

bool ALMetalSurface::displayLinkActive() const noexcept
{
    return mImpl && mImpl->display_link && mImpl->demand && mImpl->demand->active;
}

void ALMetalSurface::invalidateDisplayLinkUpdates()
{
    if (![NSThread isMainThread] || !mImpl || !mImpl->demand) return;
    auto& state = *mImpl->demand;
    if (state.presentation_epoch)
        state.presentation_epoch->active.store(false, std::memory_order_release);
    if (state.policy.generation() == UINT64_MAX) { state.active = false; return; }
    const bool restart = mImpl->display_link != nil;
    if (restart)
    {
        // A queued callback retains its original delegate epoch. Recreate the
        // link instead of relabeling pre-transition updates with a new epoch.
        state.active = false;
        mImpl->display_link.delegate = nil;
        [mImpl->display_link invalidate];
        mImpl->display_link = nil;
        mImpl->delegate = nil;
    }
    state.policy.invalidate(state.policy.generation() + 1);
    state.pending = nil;
    if (restart) updateDisplayLink(nullptr);
}

void ALMetalSurface::serviceDisplayLink()
{
    if (![NSThread isMainThread] || !displayLinkActive() || mImpl->servicing_link) return;
    mImpl->servicing_link = true;
    // Never block SDL/simulation on the link and never run AppKit input from
    // inside encoding. The private mode contains this link's source only.
    CFRunLoopRunInMode((__bridge CFStringRef)display_link_mode, 0., true);
    mImpl->servicing_link = false;
}

bool ALMetalSurface::hasPresentationDemand()
{
    if (!displayLinkActive()) return true;
    if (![NSThread isMainThread]) return false;
    serviceDisplayLink();
    auto& state = *mImpl->demand;
    const auto& pending = state.policy.pending();
    if (pending && state.policy.eligible(*pending, CACurrentMediaTime())) return true;
    state.policy.take(CACurrentMediaTime()); // Count expiry and release promptly.
    state.pending = nil;
    return false;
}

ALMetalDisplayLinkStats ALMetalSurface::displayLinkStats() const
{
    if (!mImpl || !mImpl->demand || ![NSThread isMainThread]) return {};
    auto& state = *mImpl->demand;
    std::lock_guard lock(state.mutex);
    auto result = state.stats;
    result.superseded = state.policy.stats().superseded;
    result.expired = state.policy.stats().expired;
    result.canceled += state.policy.stats().canceled;
    return result;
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
    mImpl->layer.opaque = opaque;
    mInfo.opaque = opaque;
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
    result.potential_headroom = static_cast<float>(potential);
    result.current_headroom = static_cast<float>(std::min(current, potential));
    return result;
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
    invalidateDisplayLinkUpdates();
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
    return true;
}

std::unique_ptr<ALMetalDrawable> ALMetalSurface::nextDrawable(
    std::string* error, bool* demand_unavailable)
{
    if (demand_unavailable) *demand_unavailable = false;
    @autoreleasepool
    {
        if (!mImpl || !mImpl->layer)
        {
            setError(error, "Metal surface has no CAMetalLayer");
            return nullptr;
        }
        id<CAMetalDrawable> drawable = nil;
        std::optional<ALMetalDisplayLinkPolicy::Update> demand;
        if (displayLinkActive())
        {
            if (!requireMainThread(error)) return nullptr;
            serviceDisplayLink();
            demand = mImpl->demand->policy.take(CACurrentMediaTime());
            if (demand) drawable = mImpl->demand->pending;
            mImpl->demand->pending = nil;
            if (!demand)
            {
                if (demand_unavailable) *demand_unavailable = true;
                setError(error, "No eligible display-link presentation demand");
                return nullptr;
            }
        }
        else drawable = [mImpl->layer nextDrawable];
        if (!drawable)
        {
            setError(error, "CAMetalLayer returned no drawable (window may be occluded or drawable-starved)");
            return nullptr;
        }
        if (!drawable.texture || drawable.texture.device != mImpl->device ||
            drawable.texture.width != mInfo.width || drawable.texture.height != mInfo.height ||
            drawable.texture.pixelFormat != pixelFormat(mInfo.format))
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
        if (demand) { impl->display_link = mImpl->demand; impl->demand = *demand; }
        return std::unique_ptr<ALMetalDrawable>(new ALMetalDrawable(std::move(impl)));
    }
}

bool ALMetalSurface::present(
    ALMetalCommandBuffer& command_buffer,
    ALMetalDrawable& drawable,
    std::string* error)
{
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
    if (!command_buffer.endResourcePass(resource_pass, error)) return false;
    if (drawable.mImpl->display_link)
    {
        auto state = drawable.mImpl->display_link;
        const auto demand = drawable.mImpl->demand;
        if (!requireMainThread(error) || !state->active ||
            demand.generation != state->policy.generation())
        {
            setError(error, "Display-link drawable belongs to an inactive callback generation");
            return false;
        }
        id<CAMetalDrawable> native_drawable = drawable.mImpl->drawable;
        const auto frame_tag = ALMetalDiagnosticTelemetry::currentFrameTag();
        const auto session = ALMetalDiagnosticTelemetry::enabled()
            ? ALMetalDiagnosticTelemetry::statistics().session_id : 0;
        const auto command_token = command_buffer.diagnosticToken();
        const auto producing_command = command_token.session_id == session
            ? command_token.command_id : 0;
        const auto surface_generation = drawable.mImpl->generation;
        const auto epoch = state->presentation_epoch;
        if (!epoch || epoch->generation != demand.generation ||
            !epoch->active.load(std::memory_order_acquire))
        {
            setError(error, "Display-link presentation epoch was canceled");
            return false;
        }
        // Even a dropped, GPU-submitted image must keep its drawable out of
        // the pool until its writes complete. Presentation and completion are
        // separate owners; abandonment releases both without submitting.
        if (!command_buffer.retainUntilCompletion(
                std::make_shared<DrawableCompletionOwner>(native_drawable), error)) return false;
        auto called_ns = std::make_shared<std::atomic<std::uint64_t>>(0);
        if (!command_buffer.setPresentationWhenScheduled([state, epoch, demand, native_drawable,
                frame_tag, session, surface_generation, producing_command, called_ns] {
            // Metal 3's scheduled boundary establishes tracked drawable writes.
            // This callback may run off-main: no policy, window or layer reads.
            auto canceled = [&] {
                return !epoch->active.load(std::memory_order_acquire);
            };
            auto before_deadline = [&](double now) {
                return std::isfinite(now) && now >= 0. && now < demand.target_timestamp;
            };
            auto missed = [&](double now) {
                std::lock_guard lock(state->mutex);
                ++state->stats.deadline_misses;
                ALMetalDiagnosticTelemetry::recordMetricsForSession(session, frame_tag, "display_link_missed",
                    {demand.request, demand.generation, timeNs(demand.target_timestamp),
                     timeNs(demand.target_presentation_timestamp), timeNs(now), 0,
                     surface_generation, producing_command});
            };
            auto cancel = [&] {
                std::lock_guard lock(state->mutex);
                ++state->stats.canceled;
            };
            double now = CACurrentMediaTime();
            if (canceled()) { cancel(); return; }
            if (!before_deadline(now)) { missed(now); return; }
            [native_drawable addPresentedHandler:^(id<MTLDrawable> displayed) {
                const auto called = called_ns->load(std::memory_order_acquire);
                if (!called) return; // No actual present followed registration.
                std::lock_guard lock(state->mutex);
                const double at = displayed.presentedTime;
                if (at > 0.) ++state->stats.presented;
                else ++state->stats.dropped;
                auto& stats = state->stats;
                stats.samples[stats.next_sample] = {demand.request,
                    demand.target_timestamp, demand.target_presentation_timestamp,
                    static_cast<double>(called) / 1.e9, at};
                stats.next_sample = (stats.next_sample + 1) % stats.samples.size();
                stats.sample_count = std::min<std::uint32_t>(stats.sample_count + 1, stats.samples.size());
                ALMetalDiagnosticTelemetry::recordMetricsForSession(session, frame_tag, "display_link_presented",
                    {demand.request, demand.generation, timeNs(demand.target_timestamp),
                     timeNs(demand.target_presentation_timestamp), called, timeNs(at),
                     surface_generation, producing_command});
            }];
            // Recheck after handler installation. An already claimed native
            // present cannot be revoked retroactively by a later lifecycle event.
            now = CACurrentMediaTime();
            if (canceled()) { cancel(); return; }
            if (!before_deadline(now)) { missed(now); return; }
            called_ns->store(timeNs(now), std::memory_order_release);
            [native_drawable present]; // Plain present, after native scheduling.
        }, error)) return false;
        std::lock_guard lock(state->mutex);
        ++state->stats.registered;
    }
    else [native_command presentDrawable:drawable.mImpl->drawable];
    drawable.mImpl->presented = true;
    return true;
}
