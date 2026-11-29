// SPDX-License-Identifier: LGPL-2.1-only

#ifndef LL_CEF_MAC_SURFACE_SNAPSHOT_H
#define LL_CEF_MAC_SURFACE_SNAPSHOT_H

#include <IOSurface/IOSurface.h>

// Copy a callback-scoped 32-bit BGRA frame. Returns a retained, immutable
// snapshot whose contents are ready for another process, or nullptr.
IOSurfaceRef copyCefMacPaintSurface(IOSurfaceRef source, int width, int height) CF_RETURNS_RETAINED;

#endif
