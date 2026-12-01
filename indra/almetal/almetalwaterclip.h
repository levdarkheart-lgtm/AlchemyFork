/**
 * @file almetalwaterclip.h
 * @brief Camera-independent pullback of the authoritative agent water plane.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#pragma once

#include <cmath>
#include <limits>

// Column-major model maps source positions to agent space. A null model is
// identity. Pull back the plane covector with transpose(model), never an
// inverse view transform. Double accumulation preserves source-local offsets
// before the final float payload is published. Failure leaves output untouched.
inline bool alMetalSourceWaterClipPlane(const float* model_or_null,
                                       const float* agent_plane,
                                       float* output) noexcept
{
    if (!agent_plane || !output)
    {
        return false;
    }
    for (unsigned component = 0; component < 4; ++component)
    {
        if (!std::isfinite(agent_plane[component]))
        {
            return false;
        }
    }
    if (agent_plane[0] == 0.f && agent_plane[1] == 0.f &&
        agent_plane[2] == 0.f)
    {
        return false;
    }
    if (model_or_null)
    {
        for (unsigned component = 0; component < 16; ++component)
        {
            if (!std::isfinite(model_or_null[component]))
            {
                return false;
            }
        }
    }

    float source_plane[4]{};
    constexpr double maximum = std::numeric_limits<float>::max();
    for (unsigned column = 0; column < 4; ++column)
    {
        double coefficient = agent_plane[column];
        if (model_or_null)
        {
            coefficient = 0.0;
            for (unsigned row = 0; row < 4; ++row)
            {
                coefficient += static_cast<double>(model_or_null[column * 4 + row]) *
                               static_cast<double>(agent_plane[row]);
            }
        }
        if (!std::isfinite(coefficient) || coefficient < -maximum ||
            coefficient > maximum)
        {
            return false;
        }
        source_plane[column] = static_cast<float>(coefficient);
        if (!std::isfinite(source_plane[column]))
        {
            return false;
        }
    }
    if (source_plane[0] == 0.f && source_plane[1] == 0.f &&
        source_plane[2] == 0.f)
    {
        return false;
    }
    for (unsigned component = 0; component < 4; ++component)
    {
        output[component] = source_plane[component];
    }
    return true;
}
