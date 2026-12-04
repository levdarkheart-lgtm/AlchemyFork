/**
 * @file alpipeline_sun_shadow_projection_test.cpp
 * @brief Actual directional-shadow projection math and degenerate-fit fallback.
 * Copyright (C) 2026, Alchemy Viewer Project
 * Licensed under the GNU Lesser General Public License version 2.1 only.
 */
#include "linden_common.h"
#include "../llgl.h"
#include "llmatrix4a.h"
#include "v3math.h"
#include "../../newview/pipeline_sun_shadow_projection_native.inl"

#include <catch2/catch_test_macros.hpp>
#include <array>
#include <cmath>
#include <cstring>
#include <limits>

namespace
{
struct DepthConvention
{
    bool previous = LLRender::sReverseZ;
    explicit DepthConvention(bool reverse) { LLRender::sReverseZ = reverse; }
    ~DepthConvention() { LLRender::sReverseZ = previous; }
};

struct Inputs
{
    // Rounded first-nonfinite live witness: Shared probe, map1, inverse valid.
    // These describe its padded light-space AABB, not reconstructed raw points.
    LLVector3 min{-2.5f, -28.6747f, -7.85869f};
    LLVector3 max{-1.5f, -0.613701f, 27.6361f};
    F32 near_z = 28.6586f;
    F32 fovx = 0.f, fovz = .8f, cutoff = .8f;
    F32 ynear = 11.7011f, yfar = 39.7622f;
    F32 near_free = .028f, minimum_depth = 1.f;

    ALSunShadowProjection::Fit fit() const
    {
        return ALSunShadowProjection::fit(min, max, near_z, fovx, fovz, cutoff,
            ynear, yfar, near_free, minimum_depth);
    }
};

void finite(const LLMatrix4a& matrix)
{
    for (unsigned value = 0; value < 16; ++value)
    {
        CAPTURE(value);
        REQUIRE(std::isfinite(matrix.getF32ptr()[value]));
    }
}

// Independently apply the returned matrix in double precision. This is a
// consumer/containment oracle; it does not rebuild the producer's projection.
std::array<double, 3> ndc(const LLMatrix4a& matrix, std::array<double, 3> point)
{
    const std::array<double, 4> homogeneous{point[0], point[1], point[2], 1.};
    std::array<double, 4> clip{};
    for (unsigned column = 0; column < 4; ++column)
        for (unsigned row = 0; row < 4; ++row)
            clip[column] += homogeneous[row] * matrix.getF32ptr()[row * 4 + column];
    REQUIRE(std::isfinite(clip[3]));
    REQUIRE(std::abs(clip[3]) > 1e-12);
    std::array<double, 3> result{};
    for (unsigned axis = 0; axis < 3; ++axis)
    {
        result[axis] = clip[axis] / clip[3];
        REQUIRE(std::isfinite(result[axis]));
    }
    return result;
}

void contained(const LLMatrix4a& matrix, const Inputs& input, bool reverse)
{
    for (unsigned corner = 0; corner < 8; ++corner)
    {
        CAPTURE(corner);
        const auto position = std::array<double, 3>{
            (corner & 1) ? input.max.mV[0] : input.min.mV[0],
            (corner & 2) ? input.max.mV[1] : input.min.mV[1],
            (corner & 4) ? input.max.mV[2] : input.min.mV[2]};
        const auto projected = ndc(matrix, position);
        for (unsigned axis = 0; axis < 2; ++axis)
        {
            CHECK(projected[axis] >= -1.00001);
            CHECK(projected[axis] <= 1.00001);
            const double expected = (corner & (1u << axis)) ? 1. : -1.;
            CHECK(std::abs(projected[axis] - expected) < 1e-5);
        }
        CHECK(projected[2] >= (reverse ? -1e-5 : -1.00001));
        CHECK(projected[2] <= 1.00001);
    }
    const auto near = ndc(matrix, {input.min.mV[0], input.min.mV[1], input.near_z});
    const auto far = ndc(matrix, {input.min.mV[0], input.min.mV[1], input.min.mV[2]});
    CHECK(std::abs(near[2] - (reverse ? 1. : -1.)) < 1e-5);
    CHECK(std::abs(far[2] - (reverse ? 0. : 1.)) < 1e-5);
    const double midpoint = (static_cast<double>(input.near_z) + input.min.mV[2]) * .5;
    const auto middle = ndc(matrix, {input.min.mV[0], input.min.mV[1], midpoint});
    CHECK(std::abs(middle[2] - (reverse ? .5 : 0.)) < 1e-5);
}
}

TEST_CASE("Sun shadow projection contains the actual zero-angle receiver bounds",
          "[llrender][sun-shadow-projection][shadow-fit]")
{
    for (bool reverse : {false, true})
    {
        CAPTURE(reverse);
        DepthConvention convention(reverse);
        const Inputs input;
        const auto result = input.fit();
        REQUIRE_FALSE(result.perspective);
        finite(result.matrix);
        contained(result.matrix, input, reverse);
    }
}

TEST_CASE("Sun shadow perspective preserves ordinary projection bits and finite volume",
          "[llrender][sun-shadow-projection][shadow-fit]")
{
    for (bool reverse : {false, true})
    {
        CAPTURE(reverse);
        DepthConvention convention(reverse);
        Inputs input;
        input.fovx = input.fovz = std::atan(1.f);
        input.cutoff = 1.4f;
        input.ynear = 1.f; input.yfar = 9.f; input.near_free = .125f;
        const auto result = input.fit();
        REQUIRE(result.perspective);
        finite(result.matrix);
        // Exact representable result of the original projection at tan(FOV)=1,
        // ynear=1/yfar=9, leaving a quarter of its range free. The reverse row
        // values express z'=(w-z)/2, independently of the helper's transform.
        const std::array<F32, 16> expected = reverse
            ? std::array<F32, 16>{-1,0,0,0, 0,-1.25f,-.5f,-1, 0,0,.375f,0, 0,-2.25f,0,0}
            : std::array<F32, 16>{-1,0,0,0, 0,-1.25f,0,-1, 0,0,-.75f,0, 0,-2.25f,0,0};
        CHECK(std::memcmp(result.matrix.getF32ptr(), expected.data(), sizeof(expected)) == 0);
        for (double distance : {1., 3., 9.})
            for (double side : {-1., 1.})
            {
                const auto point = ndc(result.matrix, {side * distance * .5, -distance, side * distance * .5});
                CHECK(std::abs(point[0]) <= 1.);
                CHECK(std::abs(point[1]) <= 1.00001);
                CHECK(point[2] >= (reverse ? 0. : -1.));
                CHECK(point[2] <= 1.);
                const double expected_depth = reverse ? .5 + side * .1875 : -side * .375;
                CHECK(std::abs(point[2] - expected_depth) < 1e-7);
            }
    }
}

TEST_CASE("Sun shadow projection rejects unusable perspective coefficients before the view changes",
          "[llrender][sun-shadow-projection][shadow-fit]")
{
    const F32 infinity = std::numeric_limits<F32>::infinity();
    const F32 nan = std::numeric_limits<F32>::quiet_NaN();
    for (bool reverse : {false, true})
    {
        CAPTURE(reverse);
        DepthConvention convention(reverse);
        std::array<Inputs, 9> cases{};
        for (auto& input : cases) input.fovx = .4f;
        cases[0].fovx = -.1f;
        cases[1].fovx = infinity;
        cases[2].fovx = nan;
        cases[3].fovx = .9f; // Existing cutoff fallback.
        cases[4].yfar = cases[4].ynear;
        cases[5].ynear = infinity;
        cases[6].near_free = infinity;
        cases[7].fovz = infinity;
        cases[8].fovx = std::numeric_limits<F32>::denorm_min(); // Reciprocal overflow.
        for (std::size_t case_index = 0; case_index < cases.size(); ++case_index)
        {
            CAPTURE(case_index);
            const auto result = cases[case_index].fit();
            REQUIRE_FALSE(result.perspective);
            finite(result.matrix);
            contained(result.matrix, cases[case_index], reverse);
        }
    }
}

TEST_CASE("Sun shadow perspective retains the original undefined vertical-angle floor",
          "[llrender][sun-shadow-projection][shadow-fit]")
{
    for (bool reverse : {false, true})
    {
        CAPTURE(reverse);
        DepthConvention convention(reverse);
        Inputs input; input.fovx = .4f; input.fovz = 0.f;
        const auto defined = input.fit();
        input.fovz = std::numeric_limits<F32>::quiet_NaN();
        const auto undefined = input.fit();
        REQUIRE(defined.perspective); REQUIRE(undefined.perspective);
        finite(undefined.matrix);
        CHECK(std::memcmp(defined.matrix.getF32ptr(), undefined.matrix.getF32ptr(), sizeof(LLMatrix4a)) == 0);
        const auto receiver = ndc(undefined.matrix, {0., -input.ynear, 0.});
        CHECK(std::abs(receiver[0]) < 1e-7);
        CHECK(receiver[2] >= (reverse ? 0. : -1.));
        CHECK(receiver[2] <= 1.);
    }
}
