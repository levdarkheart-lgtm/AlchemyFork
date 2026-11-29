// SPDX-License-Identifier: LGPL-2.1-only

#include "../cef_mac_surface_snapshot.h"

#import <CoreVideo/CVPixelBuffer.h>
#import <Foundation/Foundation.h>

#include <cstdint>
#include <cstdio>

namespace
{
constexpr int width = 7;
constexpr int height = 5;

struct OwnedSurface
{
    IOSurfaceRef value;
    ~OwnedSurface()
    {
        if (value)
        {
            CFRelease(value);
        }
    }
};

IOSurfaceRef makeSurface(OSType format)
{
    return IOSurfaceCreate((__bridge CFDictionaryRef)@{
        (__bridge NSString*)kIOSurfaceWidth: @(width),
        (__bridge NSString*)kIOSurfaceHeight: @(height),
        (__bridge NSString*)kIOSurfaceBytesPerElement: @4,
        (__bridge NSString*)kIOSurfaceBytesPerRow: @(IOSurfaceAlignProperty(kIOSurfaceBytesPerRow, width * 4)),
        (__bridge NSString*)kIOSurfacePixelFormat: @(format),
    });
}

std::uint32_t pixel(int x, int y, std::uint32_t generation)
{
    // Distinct BGRA channels, rows, and frames catch flips and swizzles.
    return 0xd0400000u | (generation << 16) | (y << 8) | x;
}

bool fill(IOSurfaceRef surface, std::uint32_t generation)
{
    if (IOSurfaceLock(surface, 0, nullptr) != kIOReturnSuccess)
    {
        return false;
    }
    auto* base = static_cast<std::uint8_t*>(IOSurfaceGetBaseAddress(surface));
    for (int y = 0; y < height; ++y)
    {
        auto* row = reinterpret_cast<std::uint32_t*>(base + y * IOSurfaceGetBytesPerRow(surface));
        for (int x = 0; x < width; ++x)
        {
            row[x] = pixel(x, y, generation);
        }
    }
    return IOSurfaceUnlock(surface, 0, nullptr) == kIOReturnSuccess;
}

bool hasContents(IOSurfaceRef surface, std::uint32_t generation)
{
    if (!surface || IOSurfaceGetWidth(surface) != width || IOSurfaceGetHeight(surface) != height ||
        IOSurfaceGetPixelFormat(surface) != kCVPixelFormatType_32BGRA ||
        IOSurfaceLock(surface, kIOSurfaceLockReadOnly, nullptr) != kIOReturnSuccess)
    {
        return false;
    }
    bool match = true;
    const auto* base = static_cast<const std::uint8_t*>(IOSurfaceGetBaseAddress(surface));
    for (int y = 0; y < height; ++y)
    {
        const auto* row = reinterpret_cast<const std::uint32_t*>(base + y * IOSurfaceGetBytesPerRow(surface));
        for (int x = 0; x < width; ++x)
        {
            match &= row[x] == pixel(x, y, generation);
        }
    }
    return IOSurfaceUnlock(surface, kIOSurfaceLockReadOnly, nullptr) == kIOReturnSuccess && match;
}
}

int main()
{
    @autoreleasepool
    {
        const OwnedSurface pooled{makeSurface(kCVPixelFormatType_32BGRA)};
        if (!pooled.value || !fill(pooled.value, 1))
        {
            std::fputs("could not initialize the simulated CEF surface\n", stderr);
            return 1;
        }

        const OwnedSurface first{copyCefMacPaintSurface(pooled.value, width, height)};
        if (!fill(pooled.value, 2))
        {
            std::fputs("could not reuse the simulated CEF surface\n", stderr);
            return 1;
        }
        const OwnedSurface second{copyCefMacPaintSurface(pooled.value, width, height)};
        if (!fill(pooled.value, 3) || !hasContents(first.value, 1) || !hasContents(second.value, 2))
        {
            std::fputs("snapshot pixels must survive immediate reuse of the pooled CEF surface\n", stderr);
            return 1;
        }
        if (IOSurfaceGetID(first.value) == IOSurfaceGetID(pooled.value) ||
            IOSurfaceGetID(second.value) == IOSurfaceGetID(pooled.value) ||
            IOSurfaceGetID(first.value) == IOSurfaceGetID(second.value))
        {
            std::fputs("retained snapshots must have independent storage\n", stderr);
            return 1;
        }

        const OwnedSurface other_format{makeSurface(kCVPixelFormatType_32RGBA)};
        const OwnedSurface wrong_format{copyCefMacPaintSurface(other_format.value, width, height)};
        const OwnedSurface wrong_size{copyCefMacPaintSurface(pooled.value, width + 1, height)};
        const OwnedSurface empty{copyCefMacPaintSurface(nullptr, width, height)};
        if (!other_format.value || wrong_format.value || wrong_size.value || empty.value)
        {
            std::fputs("unsupported CEF surface must fail before publication\n", stderr);
            return 1;
        }
        return 0;
    }
}
