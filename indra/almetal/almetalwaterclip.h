/**
 * @file almetalwaterclip.h
 * @brief Camera-independent pullback of the authoritative agent water plane.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#pragma once

#include <cmath>
#include <cstdint>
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

// Publish one common depth equation for the agent-space plane z = water_height.
// The column-major MVP is the viewer's pre-Y-flip matrix, with this frame's
// jitter already applied. Native fragment position is measured in pixel centers:
// depth = (position.x * output[0] + position.y * output[1]) + output[2],
// with reassociation and contraction disabled in the shared shader helper.
// output[3] is one only after successful publication. The caller owns disabled
// initialization; null, singular, edge-on or unrepresentable inputs leave all
// four output components untouched. No tolerance changes plane eligibility.
inline bool alMetalWaterContactDepthPlane(const float* modelview_projection,
                                         float water_height,
                                         bool reverse_z,
                                         std::uint32_t width,
                                         std::uint32_t height,
                                         float* output) noexcept
{
    if (!modelview_projection || !output || !width || !height ||
        !std::isfinite(water_height))
    {
        return false;
    }
    for (unsigned component = 0; component < 16; ++component)
    {
        if (!std::isfinite(modelview_projection[component]))
        {
            return false;
        }
    }

    // Form the actual device-clip transform in double. Metal's viewport maps
    // +Y to the top, after the world vertex stage negates the viewer's clip Y.
    // Forward clip Z also needs the existing [-w,+w] to [0,+w] conversion.
    double inverse[4][8]{};
    for (unsigned row = 0; row < 4; ++row)
    {
        for (unsigned column = 0; column < 4; ++column)
        {
            double value = modelview_projection[column * 4 + row];
            if (row == 1)
            {
                value = -value;
            }
            else if (row == 2 && !reverse_z)
            {
                value = 0.5 * (value +
                    static_cast<double>(modelview_projection[column * 4 + 3]));
            }
            inverse[row][column] = value;
        }
        inverse[row][row + 4] = 1.0;
    }

    for (unsigned column = 0; column < 4; ++column)
    {
        unsigned pivot = column;
        for (unsigned row = column + 1; row < 4; ++row)
        {
            if (std::abs(inverse[row][column]) >
                std::abs(inverse[pivot][column]))
            {
                pivot = row;
            }
        }
        if (inverse[pivot][column] == 0.0)
        {
            return false;
        }
        if (pivot != column)
        {
            for (unsigned component = 0; component < 8; ++component)
            {
                const double previous = inverse[column][component];
                inverse[column][component] = inverse[pivot][component];
                inverse[pivot][component] = previous;
            }
        }
        const double divisor = inverse[column][column];
        for (double& value : inverse[column])
        {
            value /= divisor;
            if (!std::isfinite(value))
            {
                return false;
            }
        }
        for (unsigned row = 0; row < 4; ++row)
        {
            if (row == column)
            {
                continue;
            }
            const double amount = inverse[row][column];
            for (unsigned component = 0; component < 8; ++component)
            {
                inverse[row][component] -= amount * inverse[column][component];
                if (!std::isfinite(inverse[row][component]))
                {
                    return false;
                }
            }
        }
    }

    // Pull (0,0,1,-H) through inverse(transpose(device_clip)). Substituting
    // native NDC (2*x/width-1, 1-2*y/height) gives the pixel-center equation.
    double clip_plane[4]{};
    for (unsigned component = 0; component < 4; ++component)
    {
        clip_plane[component] = inverse[2][component + 4] -
            static_cast<double>(water_height) * inverse[3][component + 4];
        if (!std::isfinite(clip_plane[component]))
        {
            return false;
        }
    }
    if (clip_plane[2] == 0.0)
    {
        return false;
    }
    const double x = clip_plane[0] / clip_plane[2];
    const double y = clip_plane[1] / clip_plane[2];
    const double w = clip_plane[3] / clip_plane[2];
    const double coefficients[3]{
        -2.0 * x / static_cast<double>(width),
         2.0 * y / static_cast<double>(height),
         x - y - w};
    float published[4]{0.f, 0.f, 0.f, 1.f};
    constexpr double maximum = std::numeric_limits<float>::max();
    for (unsigned component = 0; component < 3; ++component)
    {
        const double value = coefficients[component];
        if (!std::isfinite(value) || value < -maximum || value > maximum)
        {
            return false;
        }
        published[component] = static_cast<float>(value);
        if (!std::isfinite(published[component]))
        {
            return false;
        }
    }
    for (unsigned component = 0; component < 4; ++component)
    {
        output[component] = published[component];
    }
    return true;
}
