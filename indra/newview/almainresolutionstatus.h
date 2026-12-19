/**
 * @file almainresolutionstatus.h
 * @brief Main-view reconstruction status and graphics control availability.
 * Licensed under the GNU Lesser General Public License version 2.1 only.
 */
#pragma once

#include "alrenderresourceinputs.h"

#include <optional>

struct ALMainResolutionControls
{
    using Method = ALRenderResourceInputs::MainResolutionMethod;

    // Empty while awaiting a committed view for the currently requested inputs.
    std::optional<Method> effective;

    bool allowsPostAA() const
    {
        return effective != Method::Temporal && effective != Method::Aurora;
    }

    bool allowsCAS() const
    {
        return allowsPostAA() && effective != Method::MetalFX;
    }

    bool allowsAuroraSharpening() const
    {
        return effective == Method::Aurora;
    }

    bool allowsMetalFXTemporalSharpening() const
    {
        return effective == Method::Temporal;
    }

    bool allowsFrameInterpolation(ALRenderResourceInputs::MainResolutionMode selected) const
    {
        using Mode = ALRenderResourceInputs::MainResolutionMode;
        const auto policy = ALRenderResourceInputs::mainResolutionPolicy(selected);
        return (selected == Mode::MetalFX75 && effective == Method::MetalFX) ||
            (policy.usesTemporal() && effective == policy.method);
    }
};

struct ALMainResolutionStatus
{
    enum class Fallback
    {
        Unavailable,
        SpatialAARequired,
        TemporalHDRRequired,
        RestrictedVision,
        Wireframe,
        LegacyOrNoPost
    };

    S32 requested = 0;
    S32 effective = 0;
    bool known = false;
    U32 scene_width = 0, scene_height = 0, output_width = 0, output_height = 0;
    F32 material_mip_bias = 0.f;
    Fallback fallback = Fallback::Unavailable;

    ALMainResolutionControls controlsFor(ALRenderResourceInputs::MainResolutionMode selected,
                                        bool inputs_pending) const
    {
        using Method = ALMainResolutionControls::Method;
        if (inputs_pending || !known || requested != static_cast<S32>(selected) ||
            effective < static_cast<S32>(Method::Native) || effective > static_cast<S32>(Method::Aurora))
        {
            return {};
        }
        return {static_cast<Method>(effective)};
    }
};
