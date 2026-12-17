/**
 * @file almetallampdepth.h
 * @brief Conservative reverse-Z far-side bound for the existing lamp shaders.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>

namespace ALMetalLampDepth
{
// Only the perspective shape actually reconstructed by the lamp fragments is
// admitted. In particular oblique Z, orthographic, forward-Z and a screen-varying
// W are not approximated. Values are the exact float constants bound to a draw.
struct Certificate
{
    double negative_z = 0.0, depth_w = 0.0, constant_w = 0.0;
    bool valid = false;
};

inline Certificate certify(const float* inverse, bool reverse_z) noexcept
{
    Certificate result;
    if (!reverse_z || !inverse) return result;
    for (unsigned i = 0; i < 16; ++i)
        if (!std::isfinite(inverse[i])) return result;
    if (inverse[2] != 0.f || inverse[6] != 0.f || inverse[10] != 0.f ||
        inverse[3] != 0.f || inverse[7] != 0.f || inverse[14] >= 0.f ||
        inverse[11] <= 0.f || inverse[15] < 0.f) return result;
    const double c = -double(inverse[14]);
    const double a = inverse[11], b = inverse[15];
    // Do not extend the experiment into underflow/overflow-sensitive inverse
    // projections. Ordinary viewer perspective inverses are well inside these
    // limits. Uncertain inputs retain the original compare-always route.
    if (c < 1.e-4 || c > 1.e4 || a < 1.e-8 || a > 1.e8 || b > 1.e8)
        return result;
    result.negative_z = c;
    result.depth_w = a;
    result.constant_w = b;
    result.valid = true;
    return result;
}

// False means reference behavior, never a skipped draw. D is rounded toward
// smaller reversed depths so the test retains the entire sphere boundary and
// its float arithmetic band. The geometric guard covers length/division
// rounding in the existing float shader rather than tightening its radius.
inline bool farDepth(const Certificate& certificate, const float* position_radius,
                     double& depth) noexcept
{
    if (!certificate.valid || !position_radius) return false;
    double scale = 1.0;
    for (unsigned i = 0; i < 4; ++i)
    {
        if (!std::isfinite(position_radius[i])) return false;
        scale += std::abs(double(position_radius[i]));
    }
    if (!(position_radius[3] > 0.f) || !std::isfinite(scale)) return false;
    const double far_z = double(position_radius[2]) - position_radius[3] - 1.e-4 * scale;
    if (!(far_z < 0.0) || !std::isfinite(far_z)) return false;
    const double far_w = certificate.negative_z / -far_z;
    // The shaders clamp reconstructed homogeneous W to 1e-6. A sphere reaching
    // that slab may light depths below its geometric projection; do not reject
    // any fragments in this case. This derives from the actual inverse, not a
    // hard-coded camera-space distance such as one million metres.
    if (!(far_w > 1.e-6 * (1.0 + 1.e-4)) || !std::isfinite(far_w)) return false;
    constexpr double round_band = 64.0 * std::numeric_limits<float>::epsilon();
    const double numerator = far_w * (1.0 - round_band) -
        certificate.constant_w * (1.0 + round_band);
    const double d = numerator / (certificate.depth_w * (1.0 + round_band));
    if (!(d > 0.0) || !std::isfinite(d)) return false;
    float rounded = static_cast<float>(std::min(d, 1.0));
    for (unsigned i = 0; i < 4; ++i) rounded = std::nextafter(rounded, 0.f);
    if (!(rounded > 0.f) || !std::isfinite(rounded)) return false;
    depth = rounded;
    return true;
}
}
