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
}
