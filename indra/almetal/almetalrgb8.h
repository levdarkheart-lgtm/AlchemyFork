/**
 * @file almetalrgb8.h
 * @brief Opaque RGB8 expansion shared by CPU conversion and Metal upload staging.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#pragma once

#include <arm_neon.h>
#include <cstddef>
#include <cstdint>

namespace ALMetalRGB8
{
template <std::size_t SourceComponents>
inline void expandRow(const std::uint8_t* source, std::uint8_t* target, std::uint32_t width) noexcept
{
    static_assert(SourceComponents == 3 || SourceComponents == 4);
    const uint8x16_t opaque = vdupq_n_u8(0xff);
    std::uint32_t column = 0;
    // LD3/LD4 read exactly sixteen complete source pixels. Never borrow
    // padding or the next row to complete a vector at the right edge.
    for (; width - column >= 16; column += 16)
    {
        uint8x16x4_t expanded;
        if constexpr (SourceComponents == 3)
        {
            const uint8x16x3_t colors = vld3q_u8(source);
            expanded.val[0] = colors.val[0];
            expanded.val[1] = colors.val[1];
            expanded.val[2] = colors.val[2];
        }
        else
        {
            expanded = vld4q_u8(source);
        }
        // Preserve source RGB or BGR channel order; RGB8 storage discards
        // any supplied fourth component and always publishes opaque alpha.
        expanded.val[3] = opaque;
        vst4q_u8(target, expanded);
        source += 16 * SourceComponents;
        target += 16 * 4;
    }
    for (; column < width; ++column)
    {
        target[0] = source[0];
        target[1] = source[1];
        target[2] = source[2];
        target[3] = 0xff;
        source += SourceComponents;
        target += 4;
    }
}
}
