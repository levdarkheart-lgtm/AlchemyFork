/**
 * @file llcefaccelinterop.cpp
 * @brief Viewer-side consumer of the CEF accelerated-paint shared texture.
 *
 * $LicenseInfo:firstyear=2026&license=viewerlgpl$
 * Alchemy Viewer Source Code
 * Copyright (C) 2026, Alchemy Viewer Project.
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation;
 * version 2.1 of the License only.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA  02110-1301  USA
 * $/LicenseInfo$
 */

#include "llviewerprecompiledheaders.h"

#include "llcefaccelinterop.h"
#include "llviewerwindow.h"

#include "almetalresource.h"
#include "almetaltextureops.h"
#include "llimagegl.h"
#include <IOSurface/IOSurface.h>
#include <type_traits>

namespace
{
    using SurfaceOwner =
        std::unique_ptr<std::remove_pointer_t<IOSurfaceRef>, decltype(&CFRelease)>;

    struct MacAccel
    {
        const ALMetalDevice* metal_device = nullptr;
        std::unique_ptr<ALMetalTextureResampler> metal_resampler;
    };
}

struct LLCEFAccelInterop::Frame
{
    SurfaceOwner surface;
    std::unique_ptr<ALMetalTexture> texture;
};

LLCEFAccelInterop::~LLCEFAccelInterop()
{
    shutdown();
}

bool LLCEFAccelInterop::init()
{
    MacAccel* m = new MacAccel();
    m->metal_device = getViewerMetalDevice();
    if (!m->metal_device)
    {
        LL_WARNS("Media")
            << "accelerated paint: no published Metal device; using CPU paint"
            << LL_ENDL;
        delete m;
        return false;
    }
    std::string error;
    m->metal_resampler = ALMetalTextureResampler::create(
        *m->metal_device, &error);
    if (!m->metal_resampler)
    {
        LL_WARNS("Media")
            << "accelerated paint: native Metal media copier is unavailable; "
               "using CPU paint: " << error << LL_ENDL;
        delete m;
        return false;
    }
    mImpl = m;
    mValid = true;
    return true;
}

void LLCEFAccelInterop::shutdown()
{
    if (!mImpl)
    {
        return;
    }
    MacAccel* m = (MacAccel*)mImpl;
    delete m;
    mImpl = nullptr;
    mValid = false;
}

std::shared_ptr<const LLCEFAccelInterop::Frame>
LLCEFAccelInterop::importFrame(void* handle, int width, int height)
{
    SurfaceOwner surface(static_cast<IOSurfaceRef>(handle), &CFRelease);
    if (!mValid || !surface || width <= 0 || height <= 0 ||
        IOSurfaceGetWidth(surface.get()) != static_cast<std::size_t>(width) ||
        IOSurfaceGetHeight(surface.get()) != static_cast<std::size_t>(height))
    {
        return {};
    }

    MacAccel* m = static_cast<MacAccel*>(mImpl);
    ALMetalTextureDescriptor descriptor;
    descriptor.format = ALMetalPixelFormat::bgra8_unorm;
    descriptor.width = static_cast<U32>(width);
    descriptor.height = static_cast<U32>(height);
    descriptor.storage = ALMetalStorageMode::shared;
    descriptor.usage = ALMetalTextureUsage::shader_read;
    descriptor.label = "Alchemy accelerated CEF IOSurface";
    std::string error;
    std::unique_ptr<ALMetalTexture> metal_source =
        ALMetalTexture::createFromIOSurface(
            *m->metal_device, surface.get(), 0, descriptor, &error);
    if (!metal_source)
    {
        LL_WARNS("Media")
            << "accelerated paint: IOSurface Metal import failed; "
               "exact native frames will fail closed: "
            << error << LL_ENDL;
        return {};
    }

    return std::make_shared<Frame>(Frame{std::move(surface), std::move(metal_source)});
}

bool LLCEFAccelInterop::blitToMetal(std::shared_ptr<const Frame> frame,
                                    ALMetalTexture& destination,
                                    const ALMetalClearColor& padding,
                                    std::string* error)
{
    if (!mValid || !mImpl)
    {
        if (error)
        {
            *error = "Accelerated media interop is unavailable";
        }
        return false;
    }
    MacAccel* m = static_cast<MacAccel*>(mImpl);
    if (!frame)
    {
        if (error)
        {
            *error = "Accelerated media IOSurface has no Metal import";
        }
        return false;
    }
    const ALMetalTextureDescriptor& source = frame->texture->descriptor();
    const ALMetalTextureDescriptor& output = destination.descriptor();
    if (source.width > output.width || source.height > output.height ||
        source.format != output.format ||
        !alMetalHasUsage(output.usage, ALMetalTextureUsage::shader_read) ||
        !alMetalHasUsage(output.usage, ALMetalTextureUsage::render_target))
    {
        if (error)
        {
            *error = "Accelerated media Metal source and destination are incompatible";
        }
        return false;
    }

    auto command = m->metal_device->makeCommandBuffer(
        "Alchemy accelerated CEF Metal media copy", error);
    return command &&
           m->metal_resampler->encodeFlippedInto(
               *command, *frame->texture, destination, padding, error) &&
           command->retainUntilCompletion(std::move(frame), error) &&
           command->commit(error);
}

// Static capability preflight. Probe once so callers request accelerated
// paint only when the native IOSurface consumer is ready.
bool LLCEFAccelInterop::isSupported()
{
    static bool s_probed = false;
    static bool s_supported = false;
    if (!s_probed)
    {
        LLCEFAccelInterop probe;
        s_supported = probe.init();
        probe.shutdown();
        s_probed = true;
    }
    return s_supported;
}
