/**
 * @file almetalprobecandidates.cpp
 * @brief Conservative CPU producer for per-view probe candidate bounds.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#include "almetalprobecandidates.h"
#include "almetalworld.h"

#include <algorithm>
#include <cmath>
#include <limits>

namespace
{
constexpr double float_margin = 64.0 * std::numeric_limits<float>::epsilon();

ALMetalProbeCandidateRect fullView(const ALMetalProbeCandidateView& view) noexcept
{
    return {0, 0, view.width, view.height};
}

bool finiteProjection(const ALMetalProbeCandidateView& view) noexcept
{
    return std::all_of(std::begin(view.projection), std::end(view.projection),
        [](float value) { return std::isfinite(value); });
}

ALMetalProbeCandidateRect sphereBounds(const ALMetalProbeCandidateSphere& probe,
    const ALMetalProbeCandidateView& view) noexcept
{
    const auto full = fullView(view);
    if (probe.priority != 0) return full;
    for (float value : probe.center_radius)
        if (!std::isfinite(value)) return full;
    const double radius = probe.center_radius[3];
    // A negative radius still participates through radius*radius in the
    // original shader. Never convert it to an empty influence volume.
    if (radius < 0.0 || radius > std::sqrt(std::numeric_limits<float>::max()) / 8.0)
        return full;

    double lower[3], upper[3];
    const double underflow_guard = 8.0 * std::sqrt(std::numeric_limits<float>::min());
    for (unsigned axis = 0; axis < 3; ++axis)
    {
        const double center = probe.center_radius[axis];
        // Shader subtraction/dot/radius-square use f32 (possibly FMA/FTZ).
        // Inflate in eye space BEFORE projection, including the zero-radius
        // subnormal-square case, rather than relying on screen padding alone.
        const double extent = radius + float_margin * (std::abs(center) + radius)
            + underflow_guard;
        lower[axis] = center - extent;
        upper[axis] = center + extent;
        if (!std::isfinite(lower[axis]) || !std::isfinite(upper[axis]) ||
            std::max(std::abs(lower[axis]), std::abs(upper[axis])) >
                std::numeric_limits<float>::max() / 8.0)
            return full;
    }

    double minimum[2] = {std::numeric_limits<double>::infinity(),
                          std::numeric_limits<double>::infinity()};
    double maximum[2] = {-std::numeric_limits<double>::infinity(),
                         -std::numeric_limits<double>::infinity()};
    // A linear-fractional coordinate over a convex box with strictly positive
    // W attains its extrema at vertices. If W crosses/approaches zero, retain
    // the full view instead of attempting near-plane clipping or false cull.
    for (unsigned corner = 0; corner < 8; ++corner)
    {
        const double point[4] = {
            (corner & 1) ? upper[0] : lower[0],
            (corner & 2) ? upper[1] : lower[1],
            (corner & 4) ? upper[2] : lower[2], 1.0};
        double clip[3]{}, errors[3]{};
        constexpr unsigned rows[3] = {0, 1, 3};
        for (unsigned output = 0; output < 3; ++output)
        {
            double magnitude = 0.0;
            for (unsigned column = 0; column < 4; ++column)
            {
                const double term = double(view.projection[column * 4 + rows[output]])
                    * point[column];
                clip[output] += term;
                magnitude += std::abs(term);
            }
            if (!std::isfinite(clip[output]) || !std::isfinite(magnitude) ||
                magnitude > std::numeric_limits<float>::max() / 8.0)
                return full;
            errors[output] = float_margin * magnitude +
                32.0 * std::numeric_limits<float>::min();
        }
        const double w_low = clip[2] - errors[2];
        const double w_high = clip[2] + errors[2];
        if (!(w_low > errors[2]) || !std::isfinite(w_high)) return full;
        for (unsigned axis = 0; axis < 2; ++axis)
        {
            const double a = clip[axis] - errors[axis];
            const double b = clip[axis] + errors[axis];
            const double values[] = {a / w_low, a / w_high, b / w_low, b / w_high};
            for (double value : values)
            {
                if (!std::isfinite(value)) return full;
                const double division_guard = float_margin * std::abs(value);
                minimum[axis] = std::min(minimum[axis], value - division_guard);
                maximum[axis] = std::max(maximum[axis], value + division_guard);
            }
        }
    }
    const auto boundary = [](double ndc, std::uint32_t extent, double guard,
                              bool upper_bound) noexcept
    {
        double pixel = (ndc + 1.0) * (double(extent) * 0.5);
        pixel += upper_bound ? guard : -guard;
        pixel = std::nextafter(pixel, upper_bound
            ? std::numeric_limits<double>::infinity()
            : -std::numeric_limits<double>::infinity());
        pixel = std::clamp(upper_bound ? std::ceil(pixel) : std::floor(pixel),
            0.0, double(extent));
        return static_cast<std::uint32_t>(pixel);
    };
    return {boundary(minimum[0], view.width, view.pixel_guard, false),
            boundary(minimum[1], view.height, view.pixel_guard, false),
            boundary(maximum[0], view.width, view.pixel_guard, true),
            boundary(maximum[1], view.height, view.pixel_guard, true)};
}
}

ALMetalProbeCandidatePacket alMetalBuildProbeCandidates(
    std::span<const ALMetalProbeCandidateSphere> probes,
    float published_count, const ALMetalProbeCandidateView& view) noexcept
{
    ALMetalProbeCandidatePacket packet;
    packet.config[1] = view.width;
    packet.config[2] = view.height;
    // Validate before any float-to-integer conversion or source indexing.
    if (!std::isfinite(published_count) || published_count < 0.f ||
        published_count > float(packet.capacity) ||
        std::floor(published_count) != published_count ||
        !view.width || !view.height || !view.raster_mapping_certified ||
        !std::isfinite(view.pixel_guard) || view.pixel_guard < 2.0)
        return packet;
    const auto count = std::max(std::uint32_t(1), static_cast<std::uint32_t>(published_count));
    if (probes.size() < count) return packet;
    packet.config[0] = count;
    packet.config[3] = 1;
    packet.bounds[0] = fullView(view); // Default is a fallback, not a local sphere.
    const bool projection_finite = finiteProjection(view);
    for (std::uint32_t index = 1; index < count; ++index)
        packet.bounds[index] = projection_finite ? sphereBounds(probes[index], view) : fullView(view);
    return packet;
}

ALMetalProbeCandidatePacket alMetalBuildProbeEyeCandidates(
    std::span<const ALMetalProbeCandidateSphere> probes,
    float published_count, std::span<const float,16> projection,
    std::uint32_t width, std::uint32_t height) noexcept
{
    ALMetalProbeCandidateView view;
    std::copy_n(projection.data(),16,view.projection);
    view.width=width; view.height=height;
    view.raster_mapping_certified=width && height && width<=16384u && height<=16384u &&
        std::all_of(projection.begin(),projection.end(),[](float value) {
            return std::isfinite(value) && std::abs(value)<=65536.f;
        });
    return alMetalBuildProbeCandidates(probes,published_count,view);
}

ALMetalProbeBaseMappingCertificate alMetalCertifyBaseProbeMapping(
    std::span<const float, 16> projection,
    std::span<const float, 16> inverse_projection,
    bool reverse_z, std::uint32_t width, std::uint32_t height) noexcept
{
    ALMetalProbeBaseMappingCertificate result;
    if (!width || !height || projection[12] != 0.f ||
        projection[13] != 0.f || projection[15] != 0.f)
        return result;
    for (unsigned i = 0; i < 16; ++i)
        if (!std::isfinite(projection[i]) || !std::isfinite(inverse_projection[i]))
            return result;

    // The source forms q.xy=2*uv-1 and q.z=reverse?depth:2*depth-1.
    // Include its f32 endpoint rounding in the interval, independently of the
    // two-pixel fullscreen interpolation/raster budget below.
    constexpr double input_guard = 8.0 * std::numeric_limits<float>::epsilon();
    const double q_low[4] = {-1.0 - input_guard, -1.0 - input_guard,
        (reverse_z ? 0.0 : -1.0) - input_guard, 1.0};
    const double q_high[4] = {1.0 + input_guard, 1.0 + input_guard,
        1.0 + input_guard, 1.0};
    double q_magnitude[4], inverse_magnitude[4]{}, inverse_error[4]{};
    for (unsigned column = 0; column < 4; ++column)
        q_magnitude[column] = std::max(std::abs(q_low[column]), std::abs(q_high[column]));
    constexpr double ftz_guard = 32.0 * std::numeric_limits<float>::min();
    constexpr double finite_limit = double(std::numeric_limits<float>::max()) / 128.0;
    for (unsigned row = 0; row < 4; ++row)
    {
        for (unsigned column = 0; column < 4; ++column)
            inverse_magnitude[row] += std::abs(double(inverse_projection[column * 4 + row]))
                * q_magnitude[column];
        inverse_error[row] = float_margin * inverse_magnitude[row] + ftz_guard;
        if (!std::isfinite(inverse_magnitude[row]) ||
            inverse_magnitude[row] + inverse_error[row] > finite_limit)
            return result;
    }

    // BASE clamps inverse W then divides XYZ by the SAME positive k. With
    // P_X/Y/W fourth column zero, k cancels algebraically, including at the
    // infinite far plane. Do not require inverseW>0 or silently ignore clamp.
    const double k_min = double(0.000001f);
    const double k_max = std::max(k_min, inverse_magnitude[3] + inverse_error[3]);
    // MSL fast division accuracy is specified for normal denominators through
    // 2^126. Keep a factor-two endpoint margin for reciprocal lowering/FTZ;
    // finite_limit is stricter still. Reject possible division overflow too.
    if (!(k_min >= std::numeric_limits<float>::min()) ||
        !(k_max <= std::ldexp(1.0, 125)))
        return result;
    double homogeneous_error[3]{};
    for (unsigned axis = 0; axis < 3; ++axis)
    {
        const double magnitude = inverse_magnitude[axis] + inverse_error[axis];
        if (magnitude / k_min > finite_limit) return result;
        // Let u=fl(I*q), e=fl(u.xyz/k), h=e*k. Then h-I*q is bounded
        // without a 1/inverseW amplification. MSL Table8.2 permits <=2.5ULP
        // division in the admitted domain; 64*EPS includes reciprocal/FMA
        // lowering, either supported rounding mode, and normal-result error.
        // The absolute term covers permitted input/output subnormal FTZ.
        homogeneous_error[axis] = inverse_error[axis] + float_margin * magnitude
            + ftz_guard * k_max;
        if (!std::isfinite(homogeneous_error[axis])) return result;
    }

    double product[4][4]{}; // P*I, in ordinary row/column notation
    for (unsigned row = 0; row < 4; ++row)
        for (unsigned column = 0; column < 4; ++column)
            for (unsigned inner = 0; inner < 4; ++inner)
                product[row][column] += double(projection[inner * 4 + row])
                    * double(inverse_projection[column * 4 + inner]);
    const double scale = product[3][3];
    if (!std::isfinite(scale) || !(scale > ftz_guard)) return result;
    // A strict induced-norm residual below one proves the paired product (and
    // hence both square matrices) nonsingular. Use 1/16 as a fail-open
    // applicability bound; a valid ordinary inverse is much closer to I.
    double residual_norm = 0.0;
    for (unsigned row = 0; row < 4; ++row)
    {
        double row_sum = 0.0;
        for (unsigned column = 0; column < 4; ++column)
            row_sum += std::abs(product[row][column] / scale - (row == column ? 1.0 : 0.0));
        if (!std::isfinite(row_sum)) return result;
        residual_norm = std::max(residual_norm, row_sum);
    }
    if (!(residual_norm < 1.0 / 16.0)) return result;

    double projected_error[3]{};
    constexpr unsigned rows[3] = {0, 1, 3};
    for (unsigned axis = 0; axis < 3; ++axis)
    {
        const unsigned row = rows[axis];
        for (unsigned column = 0; column < 4; ++column)
            projected_error[axis] += std::abs(product[row][column] -
                (column == row ? scale : 0.0)) * q_magnitude[column];
        for (unsigned inner = 0; inner < 3; ++inner)
            projected_error[axis] += std::abs(double(projection[inner * 4 + row]))
                * homogeneous_error[inner];
        if (!std::isfinite(projected_error[axis])) return result;
    }
    const double denominator = scale - projected_error[2];
    if (!(denominator > scale * 0.5)) return result;
    for (unsigned axis = 0; axis < 2; ++axis)
        result.ndc_error[axis] = (projected_error[axis] +
            q_magnitude[axis] * projected_error[2]) / denominator + input_guard;
    const double guard = 2.0 + std::max(result.ndc_error[0] * double(width) * 0.5,
                                       result.ndc_error[1] * double(height) * 0.5);
    if (!std::isfinite(guard) || guard > 16.0) return ALMetalProbeBaseMappingCertificate{};
    result.pixel_guard = std::nextafter(guard, std::numeric_limits<double>::infinity());
    result.minimum_projected_denominator = denominator;
    result.certified = true;
    return result;
}

namespace
{
constexpr double direct_double_margin = 128.0 * std::numeric_limits<double>::epsilon();
constexpr double direct_ftz_guard = 32.0 * std::numeric_limits<float>::min();

float outwardFloat(double value) noexcept
{
    return std::nextafter(static_cast<float>(value), std::numeric_limits<float>::infinity());
}

// Bound every reconstructed coordinate, including the consumer's positive W
// clamp. This bounds intermediates only: the much tighter self-consistent box
// bound below supplies the influence envelope. No GPU dot may overflow to NaN
// (NaN comparisons would otherwise make the box containment test fail open).
bool directPositionBounds(std::span<const float,16> inverse, double (&bound)[3]) noexcept
{
    for (unsigned row = 0; row < 3; ++row)
    {
        const double magnitude = std::abs(double(inverse[row])) +
            std::abs(double(inverse[4 + row])) + std::abs(double(inverse[12 + row]));
        bound[row] = ((1.0 + float_margin) * magnitude + direct_ftz_guard) /
            double(0.000001f) * (1.0 + float_margin) + direct_ftz_guard;
        if (!std::isfinite(bound[row]) || bound[row] > std::numeric_limits<float>::max() / 128.0)
            return false;
    }
    return true;
}

bool directBoxRadius(const float* matrix, const float* sphere,
                     const double (&position_bound)[3], double& radius) noexcept
{
    for (unsigned i = 0; i < 16; ++i)
        if (!std::isfinite(matrix[i]) || (matrix[i] != 0.f &&
            std::abs(matrix[i]) < std::numeric_limits<float>::min())) return false;
    double m[3][3]{}, t[3]{}, g[3]{}, g_error[3]{};
    for (unsigned row = 0; row < 3; ++row)
    {
        t[row] = matrix[12 + row];
        double global_magnitude = std::abs(t[row]), center_magnitude = std::abs(t[row]);
        g[row] = t[row];
        for (unsigned column = 0; column < 3; ++column)
        {
            m[row][column] = matrix[4 * column + row];
            global_magnitude += std::abs(m[row][column]) * position_bound[column];
            center_magnitude += std::abs(m[row][column] * sphere[column]);
            g[row] += m[row][column] * sphere[column];
        }
        if (!std::isfinite(global_magnitude) ||
            global_magnitude > std::numeric_limits<float>::max() / 128.0) return false;
        g_error[row] = direct_double_margin * (1.0 + center_magnitude);
    }
    const double a=m[0][0], b=m[0][1], c=m[0][2], d=m[1][0], e=m[1][1], f=m[1][2],
                 h=m[2][0], j=m[2][1], k=m[2][2];
    const double determinant = a*(e*k-f*j)-b*(d*k-f*h)+c*(d*j-e*h);
    if (!std::isfinite(determinant) || determinant == 0.0) return false;
    const double inverse[3][3] = {
        {(e*k-f*j)/determinant,(c*j-b*k)/determinant,(b*f-c*e)/determinant},
        {(f*h-d*k)/determinant,(a*k-c*h)/determinant,(c*d-a*f)/determinant},
        {(d*j-e*h)/determinant,(b*h-a*j)/determinant,(a*e-b*d)/determinant}};
    for (const auto& row : inverse)
        for (double value : row) if (!std::isfinite(value)) return false;

    // Let delta = eye - sphere.center, A approximate inverse(M), E=I-A*M.
    // A held f32 box satisfies |delta| <= d + B|delta|, where
    // B=|E|+gamma|A||M|. A strict row-norm bound proves a finite envelope;
    // poorly conditioned boxes decline instead of assuming a TRS transform.
    double residual[3][3]{}, row_b[3]{}, row_d[3]{};
    double norm_b = 0.0, norm_d = 0.0;
    for (unsigned row = 0; row < 3; ++row)
    {
        for (unsigned column = 0; column < 3; ++column)
        {
            double product = 0.0, magnitude = 0.0;
            for (unsigned inner = 0; inner < 3; ++inner)
            {
                product += inverse[row][inner] * m[inner][column];
                magnitude += std::abs(inverse[row][inner] * m[inner][column]);
            }
            residual[row][column] = std::abs((row == column ? 1.0 : 0.0) - product) +
                direct_double_margin * (1.0 + magnitude);
            row_b[row] += residual[row][column] + float_margin * magnitude;
        }
        for (unsigned inner = 0; inner < 3; ++inner)
        {
            double magnitude = std::abs(t[inner]), coefficients = 1.0;
            for (unsigned column = 0; column < 3; ++column)
            {
                magnitude += std::abs(m[inner][column] * sphere[column]);
                coefficients += std::abs(m[inner][column]);
            }
            row_d[row] += std::abs(inverse[row][inner]) *
                (1.0 + std::abs(g[inner]) + g_error[inner] + float_margin*magnitude + direct_ftz_guard*coefficients);
        }
        if (!std::isfinite(row_b[row]) || !std::isfinite(row_d[row])) return false;
        norm_b = std::max(norm_b, row_b[row]);
        norm_d = std::max(norm_d, row_d[row]);
    }
    if (!std::isfinite(norm_b) || !std::isfinite(norm_d) || norm_b >= 0.125) return false;
    const double delta_bound = norm_d / (1.0 - norm_b);
    if (!std::isfinite(delta_bound) || delta_bound > 4.0e6) return false;

    double geometric_radius = 0.0;
    for (unsigned corner = 0; corner < 8; ++corner)
    {
        double square = 0.0;
        for (unsigned row = 0; row < 3; ++row)
        {
            double delta = 0.0;
            for (unsigned column = 0; column < 3; ++column)
                delta += inverse[row][column] * (((corner & (1u << column)) ? 1.0 : -1.0) - g[column]);
            square += delta * delta;
        }
        geometric_radius = std::max(geometric_radius, std::sqrt(square));
    }
    if (!std::isfinite(geometric_radius) ||
        geometric_radius > double(sphere[3]) * 1.0001 + 0.001) return false;
    double error_square = 0.0;
    for (unsigned row = 0; row < 3; ++row)
    {
        double error = 0.0;
        for (unsigned inner = 0; inner < 3; ++inner)
        {
            double magnitude = std::abs(t[inner]), coefficients = 1.0;
            for (unsigned column = 0; column < 3; ++column)
            {
                magnitude += std::abs(m[inner][column]) * (std::abs(double(sphere[column])) + delta_bound);
                coefficients += std::abs(m[inner][column]);
            }
            error += std::abs(inverse[row][inner]) *
                (float_margin * magnitude + direct_ftz_guard*coefficients + g_error[inner]);
            error += residual[row][inner] * delta_bound;
        }
        error_square += error * error;
    }
    radius = geometric_radius + std::sqrt(error_square) +
        float_margin * (1.0 + geometric_radius) + direct_ftz_guard;
    return std::isfinite(radius) && radius <= 4.0e6;
}
}

ALMetalProbeDirectWalkReason alMetalBuildProbeCandidateTight(
    const ALMetalWorldReflectionProbeConstants& probes,
    std::span<const float,16> inverse_projection, double pixel_guard,
    ALMetalProbeCandidateTight& tight) noexcept
{
    using Reason = ALMetalProbeDirectWalkReason;
    tight = {};
    const float published = probes.config[0];
    if (!std::isfinite(published) || published < 1.f || published > 256.f ||
        std::floor(published) != published) return Reason::count;
    const auto count = static_cast<std::uint32_t>(published);
    // Function constant9 changes containment/tap math for EVERY entry,
    // including default0. Its source certificate must describe this exact
    // pack; otherwise a box envelope would not match the selected sphere PSO.
    if (probes.config[2] == 1.f)
        for (std::uint32_t index = 0; index < count; ++index)
            if (probes.ref_index[index][3] != 0) return Reason::sphere;
    if (!std::isfinite(pixel_guard) || pixel_guard < 2.0 || pixel_guard > 16.0)
        return Reason::projection;
    for (float value : inverse_projection)
        if (!std::isfinite(value) || (value != 0.f &&
            std::abs(value) < std::numeric_limits<float>::min())) return Reason::projection;
    if (inverse_projection[8] != 0.f || inverse_projection[9] != 0.f || inverse_projection[10] != 0.f ||
        inverse_projection[2] != 0.f || inverse_projection[6] != 0.f || !(inverse_projection[14] < 0.f))
        return Reason::projection;
    double position_bound[3]{};
    if (!directPositionBounds(inverse_projection, position_bound)) return Reason::projection;
    ALMetalProbeCandidateTight result;
    std::copy(inverse_projection.begin(), inverse_projection.end(), result.inverse_projection);
    result.config[0] = outwardFloat(pixel_guard); result.config[1] = published;
    std::array<std::uint32_t,256> first_cover;
    first_cover.fill(count);
    double depth_guard = 0.0, maximum_depth = 0.0;
    for (std::uint32_t index = 0; index < count; ++index)
    {
        if (probes.ref_index[index][3] != 0) result.manual[index >> 5u] |= 1u << (index & 31u);
        std::copy_n(probes.ref_sphere[index], 4, result.sphere[index]);
        if (!index) continue; // Reserved default is always evaluated separately.
        const float* sphere = probes.ref_sphere[index];
        for (unsigned axis = 0; axis < 4; ++axis)
            if (!std::isfinite(sphere[axis]) || std::abs(sphere[axis]) > 1.0e6f) return Reason::sphere;
        if (sphere[3] < 0.f) return Reason::sphere;
        double radius = sphere[3], error_square = 0.0;
        if (probes.ref_index[index][3] < 0)
        {
            if (!directBoxRadius(probes.ref_box[index], sphere, position_bound, radius)) return Reason::box_bounds;
        }
        else
        {
            for (unsigned axis = 0; axis < 3; ++axis)
            {
                const double error = float_margin * (std::abs(double(sphere[axis])) + radius) +
                    8.0 * std::sqrt(std::numeric_limits<float>::min());
                error_square += error * error;
            }
            radius += std::sqrt(error_square);
        }
        result.sphere[index][3] = outwardFloat(radius);
        radius = result.sphere[index][3]; // All proofs use the actual published envelope.
        const float key = probes.ref_params[index][3];
        const float raw_near = -sphere[2] - sphere[3];
        if (!std::isfinite(key) || key > raw_near) return Reason::depth_key;
        if (index > 1 && key < probes.ref_params[index - 1][3]) return Reason::depth_order;
        const double near_depth = -double(sphere[2]) - radius, far_depth = -double(sphere[2]) + radius;
        depth_guard = std::max(depth_guard, double(key) - near_depth);
        maximum_depth = std::max(maximum_depth, std::abs(double(sphere[2])) + radius);
        const auto first = static_cast<unsigned>(std::clamp(std::floor(near_depth), 0.0, 255.0));
        const auto last = static_cast<unsigned>(std::clamp(std::floor(far_depth), 0.0, 255.0));
        for (unsigned bucket = first; bucket <= last; ++bucket)
            first_cover[bucket] = std::min(first_cover[bucket], index);
    }
    for (unsigned bucket = 0; bucket < 256; ++bucket)
        if (first_cover[bucket] < count &&
            std::clamp(probes.ref_bucket[bucket][0], 1, static_cast<int>(count + 1u)) >
                static_cast<int>(first_cover[bucket])) return Reason::bucket;
    unsigned crowded = 0;
    for (std::uint32_t index = 1; index < count; ++index)
    {
        std::array<std::uint32_t,8> listed{};
        const auto base = probes.ref_index[index][1], entries = probes.ref_index[index][2];
        if (base != -1)
        {
            if (base < 0 || base > 1023 || entries < 1 || entries > 64 || base * 4 + entries > 4096)
                return Reason::neighbor_entry;
            for (int entry = 0; entry < entries; ++entry)
            {
                const auto other = probes.ref_neighbor[base * 4 + entry];
                if (other < 1 || other >= static_cast<int>(count) || other == static_cast<int>(index))
                    return Reason::neighbor_entry;
                const auto bit = 1u << (other & 31);
                if (listed[other >> 5] & bit) return Reason::neighbor_entry;
                listed[other >> 5] |= bit;
            }
        }
        unsigned touching = 0;
        for (std::uint32_t other = 1; other < count; ++other)
        {
            if (other == index) continue;
            double square = 0.0;
            for (unsigned axis = 0; axis < 3; ++axis)
            {
                const double delta = double(result.sphere[index][axis]) - result.sphere[other][axis];
                square += delta * delta;
            }
            const double reach = (double(result.sphere[index][3]) + result.sphere[other][3]) *
                (1.0 + float_margin) + direct_ftz_guard;
            if (square > reach * reach) continue;
            ++touching;
            if (!(listed[other >> 5u] & (1u << (other & 31u)))) return Reason::neighbor_missing;
        }
        crowded += touching >= 31;
    }
    if (crowded >= 32) return Reason::overlap_limit;
    // Outward storage plus addition budget: fl(depth+guard) must not put a
    // held probe's finite key on the rejected side of the suffix cutoff.
    depth_guard += float_margin * (1.0 + maximum_depth + depth_guard);
    result.config[2] = outwardFloat(depth_guard);
    tight = result;
    return Reason::admitted;
}
