/**
 * @file almetalfinite.h
 * @brief Binary32 validation for native rendering inputs.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#pragma once

#include <bit>
#include <cstddef>
#include <cstdint>
#include <limits>

namespace ALMetalValidation
{
// Callers validate storage and extent first. Integer exponent tests survive
// fast-math and permit a SIMD reduction over the common all-finite input.
// Both signs of zero and subnormal values are valid here.
inline bool finiteValues(const float* values, std::size_t count) noexcept
{
    static_assert(std::numeric_limits<float>::is_iec559 && sizeof(float) == 4);
    constexpr std::uint32_t exponent = 0x7f800000u;
    std::uint32_t invalid = 0;
    for (std::size_t i = 0; i < count; ++i)
    {
        const auto bits = std::bit_cast<std::uint32_t>(values[i]);
        invalid |= static_cast<std::uint32_t>((bits & exponent) == exponent);
    }
    return invalid == 0;
}

template<std::size_t N>
inline bool finiteValues(const float (&values)[N]) noexcept
{
    return finiteValues(values, N);
}
}
