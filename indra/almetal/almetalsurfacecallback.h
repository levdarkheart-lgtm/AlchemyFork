/**
 * @file almetalsurfacecallback.h
 * @brief Owning presented-handler capture for native drawable callbacks.
 * SPDX-License-Identifier: LGPL-2.1-only
 */
#pragma once

#if !defined(__OBJC__) || !defined(__cplusplus)
#error "Native surface callback factories require Objective-C++"
#endif

#import <Metal/MTLDrawable.h>
#include "almetalpresentedfps.h"
#include <memory>

namespace ALMetalSurfaceCallbacks
{
// By VALUE is essential. An Objective-C block capturing a C++ reference keeps
// the reference itself, not an owning copy of the referenced shared_ptr.
// The returned callback must outlive the registering completion callback.
template<class Owner>
MTLDrawablePresentedHandler makePresentedHandler(std::shared_ptr<Owner> owner, bool generated)
{
    return ^(id<MTLDrawable> drawable) {
        owner->presented(generated, drawable.presentedTime);
    };
}

// Create this heap block once per statistics epoch and reuse it for ordinary drawables.
// It owns only the fixed-size sink, never a Surface or a drawable. Metal's own
// handler-registration bookkeeping is separate from this callback's storage.
inline MTLDrawablePresentedHandler makeFPSPresentedHandler(std::shared_ptr<ALMetalPresentedFPS> fps)
{
    const auto epoch = fps->epoch();
    return [^(id<MTLDrawable> drawable) {
        fps->observeInEpoch(epoch, drawable.presentedTime, false);
    } copy];
}
}
