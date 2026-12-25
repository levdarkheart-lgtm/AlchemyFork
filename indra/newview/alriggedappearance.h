/**
 * @file alriggedappearance.h
 * Conditions for refreshing attributes in an existing rigged face range.
 */
#pragma once

#include <cstdint>

namespace ALRiggedAppearance
{
// Zero is a pass and layout boundary. Positive intensities share the
// emissive plane, including values quantized to the same byte.
inline bool intensityOnly(float before, float after)
{
    return before > 0.f && before <= 1.f && after > 0.f && after <= 1.f;
}

struct Range
{
    std::uint32_t first;
    std::uint32_t count;
    std::uint32_t capacity;

    bool fits(std::uint32_t required) const
    {
        return required && count == required && first <= capacity && count <= capacity - first;
    }
};

inline bool fitsFace(int vertices, int indices, Range positions, Range elements)
{
    // Match LLFace::setSize(..., true), including the colour store padding.
    return vertices > 0 && indices > 0 && positions.first % 4 == 0 &&
           positions.fits((static_cast<std::uint32_t>(vertices) + 3u) & ~3u) &&
           elements.fits(static_cast<std::uint32_t>(indices));
}
}
