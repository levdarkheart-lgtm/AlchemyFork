/**
 * @file llmetaluicaptureformat.h
 * @brief Native UI capture storage keys and SDR pixel-consumer boundary.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#pragma once

#include "almetalresource.h"

#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <cstdint>

namespace LLMetalUICaptureFormat
{
inline constexpr std::uint32_t cache_size = 9;

// The first eight keys retain the existing format/storage-view meaning.
// A float allocation is a linear display target only when explicitly selected.
inline std::uint32_t cacheIndex(ALMetalPixelFormat format, bool linear_storage,
                                bool linear_display)
{
    if (linear_display)
        return format == ALMetalPixelFormat::rgba16_float && !linear_storage
            ? 8 : cache_size;
    std::uint32_t index = cache_size;
    switch (format)
    {
        case ALMetalPixelFormat::rgba8_unorm: index = 0; break;
        case ALMetalPixelFormat::rgba8_unorm_srgb: index = 1; break;
        case ALMetalPixelFormat::bgra8_unorm: index = 2; break;
        case ALMetalPixelFormat::bgra8_unorm_srgb: index = 3; break;
        default: break;
    }
    return index < 4 && linear_storage ? index + 4 : index;
}

inline float halfValue(std::uint16_t half)
{
    const std::uint32_t sign = std::uint32_t(half & 0x8000u) << 16;
    const std::uint32_t exponent = (half >> 10) & 31u;
    std::uint32_t mantissa = half & 0x3ffu;
    std::uint32_t bits = sign;
    if (exponent == 31u)
        bits |= 0x7f800000u | (mantissa << 13);
    else if (exponent != 0u)
        bits |= ((exponent + 112u) << 23) | (mantissa << 13);
    else if (mantissa != 0u)
    {
        int unbiased = -14;
        while ((mantissa & 0x400u) == 0u)
        {
            mantissa <<= 1;
            --unbiased;
        }
        bits |= (std::uint32_t(unbiased + 127) << 23) |
            ((mantissa & 0x3ffu) << 13);
    }
    return std::bit_cast<float>(bits);
}

inline std::uint8_t unitByte(float value)
{
    value = std::isfinite(value) ? std::clamp(value, 0.f, 1.f) : 0.f;
    return static_cast<std::uint8_t>(std::lround(value * 255.f));
}

// Color-picker consumers remain ordinary SDR RGBA8. Decode the completed
// ordered half sample, clip display-linear RGB to SDR, and transfer once.
// Alpha is coverage and receives no color transfer. No extra GPU pass is used.
inline std::array<std::uint8_t, 4> linearDisplayHalfToRGBA8(
    const std::array<std::uint16_t, 4>& pixel)
{
    std::array<std::uint8_t, 4> result{};
    for (unsigned channel = 0; channel < 3; ++channel)
    {
        const float decoded = halfValue(pixel[channel]);
        const float linear = std::isfinite(decoded)
            ? std::clamp(decoded, 0.f, 1.f) : 0.f;
        const float encoded = linear <= .0031308f ? linear * 12.92f
            : 1.055f * std::pow(linear, 1.f / 2.4f) - .055f;
        result[channel] = unitByte(encoded);
    }
    result[3] = unitByte(halfValue(pixel[3]));
    return result;
}
}
