// SPDX-License-Identifier: LGPL-2.1-only

#include "cef_mac_surface_snapshot.h"

#import <CoreVideo/CVPixelBuffer.h>
#import <Foundation/Foundation.h>
#import <Metal/Metal.h>

namespace
{
struct PaintDevice
{
    // This helper runs on the same Apple Silicon GPU as the viewer. IOSurface
    // import also verifies that the device can directly access CEF's storage.
    id<MTLDevice> device = MTLCreateSystemDefaultDevice();
    id<MTLCommandQueue> queue = [device newCommandQueue];
};
}

IOSurfaceRef copyCefMacPaintSurface(IOSurfaceRef source, int width, int height)
{
    // The native Apple GPU's 2D texture size limit also bounds allocations
    // before Metal sees the descriptor. The CEF callback has declared BGRA.
    constexpr int max_extent = 16384;
    if (!source || width <= 0 || height <= 0 || width > max_extent || height > max_extent ||
        IOSurfaceGetWidth(source) != static_cast<size_t>(width) ||
        IOSurfaceGetHeight(source) != static_cast<size_t>(height) ||
        IOSurfaceGetPlaneCount(source) != 0 || IOSurfaceGetBytesPerElement(source) != 4 ||
        IOSurfaceGetBytesPerRow(source) < static_cast<size_t>(width) * 4)
    {
        return nullptr;
    }
    const OSType pixel_format = IOSurfaceGetPixelFormat(source);
    // A zero tag means the IOSurface has no independent pixel format metadata.
    if (pixel_format != 0 && pixel_format != kCVPixelFormatType_32BGRA)
    {
        return nullptr;
    }

    @autoreleasepool
    {
        static const PaintDevice gpu;
        if (!gpu.queue)
        {
            return nullptr;
        }

        MTLTextureDescriptor* desc =
            [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatBGRA8Unorm
                                                              width:static_cast<NSUInteger>(width)
                                                             height:static_cast<NSUInteger>(height)
                                                          mipmapped:NO];
        desc.storageMode = MTLStorageModeShared;
        id<MTLTexture> input = [gpu.device newTextureWithDescriptor:desc iosurface:source plane:0];
        if (!input)
        {
            return nullptr;
        }

        // Each delivered frame owns distinct storage. Neither CEF's reuse nor
        // the next callback can overwrite pixels still held by the viewer.
        const size_t row_bytes = IOSurfaceAlignProperty(kIOSurfaceBytesPerRow, static_cast<size_t>(width) * 4);
        IOSurfaceRef snapshot = IOSurfaceCreate((__bridge CFDictionaryRef)@{
            (__bridge NSString*)kIOSurfaceWidth: @(width),
            (__bridge NSString*)kIOSurfaceHeight: @(height),
            (__bridge NSString*)kIOSurfaceBytesPerElement: @4,
            (__bridge NSString*)kIOSurfaceBytesPerRow: @(row_bytes),
            (__bridge NSString*)kIOSurfacePixelFormat: @(kCVPixelFormatType_32BGRA),
        });
        if (!snapshot)
        {
            return nullptr;
        }

        id<MTLTexture> output = [gpu.device newTextureWithDescriptor:desc iosurface:snapshot plane:0];
        if (!output)
        {
            CFRelease(snapshot);
            return nullptr;
        }
        id<MTLCommandBuffer> command = [gpu.queue commandBuffer];
        id<MTLBlitCommandEncoder> blit = [command blitCommandEncoder];
        if (!blit)
        {
            CFRelease(snapshot);
            return nullptr;
        }

        [blit copyFromTexture:input toTexture:output];
        [blit endEncoding];
        [command commit];
        // Access to the CEF pixels expires on callback return. The wait is
        // confined to the CEF helper and only covers this one frame copy.
        [command waitUntilCompleted];
        if (command.status != MTLCommandBufferStatusCompleted)
        {
            CFRelease(snapshot);
            return nullptr;
        }
        return snapshot;
    }
}
