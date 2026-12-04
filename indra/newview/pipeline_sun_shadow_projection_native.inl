/**
 * @file pipeline_sun_shadow_projection_native.inl
 * @brief Directional-shadow projection selection before changing its light view.
 * Copyright (C) 2026, Alchemy Viewer Project
 * Licensed under the GNU Lesser General Public License version 2.1 only.
 */
#pragma once

#include <cmath>

namespace ALSunShadowProjection
{
struct Fit
{
    LLMatrix4a matrix;
    bool perspective;
};

inline Fit fit(const LLVector3& min, const LLVector3& max, F32 near_z,
               F32 fovx, F32 fovz, F32 cutoff, F32 ynear, F32 yfar,
               F32 near_free, F32 minimum_depth)
{
    const auto orthographic = [&]() -> Fit
    {
        return {al_ortho(min.mV[0], max.mV[0], min.mV[1], max.mV[1],
                         -near_z, -min.mV[2]), false};
    };
    // A fitted receiver line can round acos's horizontal angle to zero even
    // after its AABB was padded. It has no finite perspective horizontal scale.
    if (!(fovx > 0.f && fovx <= cutoff)) return orthographic();

    F32 fx = 1.f/tanf(fovx);
    // Preserve the original minimum-depth floor, including llmax's treatment
    // of an undefined vertical angle: its second operand can still be finite.
    F32 fz = (1.f - 2.f * near_free) /
        tanf(llmax(fovz, atanf(minimum_depth * 0.5f / yfar)));

    LLMatrix4a projection;
    projection.mMatrix[0].set(-fx, 0.f, 0.f, 0.f);
    projection.mMatrix[1].set(0.f, (yfar + ynear) / (ynear - yfar), 0.f, -1.f);
    projection.mMatrix[2].set(0.f, 0.f, -fz, 0.f);
    projection.mMatrix[3].set(0.f, (2.f * yfar * ynear) / (ynear - yfar), 0.f, 0.f);
    // The existing reverse-Z transform also handles this perspective along y.
    if (LLRender::sReverseZ) projection = al_reverse_z_transform(projection);

    for (U32 value = 0; value < 16; ++value)
        if (!std::isfinite(projection.getF32ptr()[value])) return orthographic();
    return {projection, true};
}
}
