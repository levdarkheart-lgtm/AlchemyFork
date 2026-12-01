/**
 * @file almetal_water_clip_test.cpp
 * @brief Source-space water clipping without camera-dependent cancellation.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#include "almetalwaterclip.h"
#include <catch2/catch_test_macros.hpp>
#include <array>
#include <cmath>
#include <limits>

namespace
{
using Plane = std::array<float, 4>;
using Matrix = std::array<float, 16>;

Matrix identity()
{
    Matrix result{};
    result[0] = result[5] = result[10] = result[15] = 1.f;
    return result;
}

float side(const Plane& plane, float x, float y, float z)
{
    return plane[0] * x + plane[1] * y + plane[2] * z + plane[3];
}

void checkStrictSides(float value, bool positive, bool negative)
{
    // Both existing strict fragment predicates retain exact zero.
    CHECK(!(value < 0.f) == positive);
    CHECK(!(value > 0.f) == negative);
}
}

static_assert(noexcept(alMetalSourceWaterClipPlane(nullptr, nullptr, nullptr)));
static_assert(noexcept(alMetalWaterContactDepthPlane(nullptr, 0.f, true, 0, 0, nullptr)));

TEST_CASE("Water plane pullback treats a null model as identity", "[water-clip]")
{
    const Plane agent{0.f, 0.f, 1.f, -20.f};
    const auto model = identity();
    Plane implicit{}, explicit_model{};
    REQUIRE(alMetalSourceWaterClipPlane(nullptr, agent.data(), implicit.data()));
    REQUIRE(alMetalSourceWaterClipPlane(model.data(), agent.data(), explicit_model.data()));
    CHECK(implicit == agent);
    CHECK(explicit_model == agent);

    const float above = std::nextafter(20.f, std::numeric_limits<float>::infinity());
    const float below = std::nextafter(20.f, -std::numeric_limits<float>::infinity());
    CHECK(side(implicit, 41.f, 136.f, 20.f) == 0.f);
    CHECK(side(implicit, 41.f, 136.f, above) == above - 20.f);
    CHECK(side(implicit, 41.f, 136.f, below) == below - 20.f);
    checkStrictSides(side(implicit, 41.f, 136.f, 20.f), true, true);
    checkStrictSides(side(implicit, 41.f, 136.f, above), true, false);
    checkStrictSides(side(implicit, 41.f, 136.f, below), false, true);
}

TEST_CASE("Water plane pullback follows rotated scaled and translated source coordinates", "[water-clip]")
{
    // A quarter-turn about Y, unequal source scales, and agent translation.
    Matrix model{0.f, 0.f, -2.f, 0.f,
                 0.f, 3.f, 0.f, 0.f,
                 4.f, 0.f, 0.f, 0.f,
                 7.f, -11.f, 23.f, 1.f};
    Plane agent{0.f, 0.f, 1.f, -20.f};
    Plane source{};
    REQUIRE(alMetalSourceWaterClipPlane(model.data(), agent.data(), source.data()));
    CHECK(source == Plane{-2.f, 0.f, 0.f, 3.f});
    CHECK(side(source, 1.5f, 9.f, -7.f) == 0.f);
    checkStrictSides(side(source, std::nextafter(1.5f, 0.f), 9.f, -7.f), true, false);
    checkStrictSides(side(source, std::nextafter(1.5f, 2.f), 9.f, -7.f), false, true);

    // A general plane also verifies all four covector coefficients. Source
    // (.25,-2,7) maps to agent (35,-17,22.5), whose plane value is 49.75.
    agent = {.5f, -.25f, 2.f, -17.f};
    REQUIRE(alMetalSourceWaterClipPlane(model.data(), agent.data(), source.data()));
    CHECK(source == Plane{-4.f, -.75f, 2.f, 35.25f});
    CHECK(side(source, .25f, -2.f, 7.f) == 49.75f);
    const Plane captured = source;
    model.fill(0.f);
    agent.fill(0.f);
    CHECK(source == captured);
}

TEST_CASE("Water plane pullback preserves local height at a large agent origin", "[water-clip]")
{
    auto model = identity();
    constexpr float height = 16777216.f;
    model[14] = height;
    const Plane agent{0.f, 0.f, 1.f, -height};
    Plane source{};
    REQUIRE(alMetalSourceWaterClipPlane(model.data(), agent.data(), source.data()));
    CHECK(source == Plane{0.f, 0.f, 1.f, 0.f});
    checkStrictSides(side(source, 0.f, 0.f, 0.f), true, true);
    checkStrictSides(side(source, 0.f, 0.f, 1.f), true, false);
    checkStrictSides(side(source, 0.f, 0.f, -1.f), false, true);
}

TEST_CASE("Water plane pullback accumulates before narrowing to its float payload", "[water-clip]")
{
    auto model = identity();
    model[0] = 16777216.f;
    model[1] = 1.f;
    model[2] = -16777216.f;
    const Plane agent{1.f, 1.f, 1.f, -20.f};
    Plane source{};
    REQUIRE(alMetalSourceWaterClipPlane(model.data(), agent.data(), source.data()));
    // 2^24 + 1 - 2^24 is exactly one in double. Accumulating float
    // intermediates first would erase this source-axis contribution.
    const double expected = 16777216.0 + 1.0 - 16777216.0;
    CHECK(expected == 1.0);
    CHECK(source == Plane{static_cast<float>(expected), 1.f, 1.f, -20.f});
}

TEST_CASE("Water plane pullback rejects invalid inputs without partial publication", "[water-clip]")
{
    const Plane agent{0.f, 0.f, 1.f, -20.f};
    const Plane untouched{5.f, 6.f, 7.f, 8.f};
    Plane output = untouched;
    CHECK_FALSE(alMetalSourceWaterClipPlane(nullptr, nullptr, output.data()));
    CHECK(output == untouched);
    CHECK_FALSE(alMetalSourceWaterClipPlane(nullptr, agent.data(), nullptr));

    const Plane zero_normal{0.f, -0.f, 0.f, 1.f};
    CHECK_FALSE(alMetalSourceWaterClipPlane(nullptr, zero_normal.data(), output.data()));
    CHECK(output == untouched);
    for (float invalid : {std::numeric_limits<float>::infinity(),
                          -std::numeric_limits<float>::infinity(),
                          std::numeric_limits<float>::quiet_NaN()})
    {
        for (unsigned component = 0; component < 4; ++component)
        {
            auto broken = agent;
            broken[component] = invalid;
            CHECK_FALSE(alMetalSourceWaterClipPlane(nullptr, broken.data(), output.data()));
            CHECK(output == untouched);
        }
        for (unsigned component = 0; component < 16; ++component)
        {
            auto model = identity();
            model[component] = invalid;
            CHECK_FALSE(alMetalSourceWaterClipPlane(model.data(), agent.data(), output.data()));
            CHECK(output == untouched);
        }
    }

    auto model = identity();
    model[10] = 0.f;
    CHECK_FALSE(alMetalSourceWaterClipPlane(model.data(), agent.data(), output.data()));
    CHECK(output == untouched);
    model[10] = std::numeric_limits<float>::max();
    const Plane overflow{0.f, 0.f, 2.f, -20.f};
    CHECK_FALSE(alMetalSourceWaterClipPlane(model.data(), overflow.data(), output.data()));
    CHECK(output == untouched);
    model[10] = std::numeric_limits<float>::denorm_min();
    const Plane tiny{0.f, 0.f, std::numeric_limits<float>::denorm_min(), -20.f};
    CHECK_FALSE(alMetalSourceWaterClipPlane(model.data(), tiny.data(), output.data()));
    CHECK(output == untouched);
    REQUIRE(alMetalSourceWaterClipPlane(nullptr, tiny.data(), output.data()));
    CHECK(output == tiny); // Every representable nonzero normal is accepted.
}

namespace
{
using Point = std::array<double, 4>;

Matrix multiply(const Matrix& a, const Matrix& b)
{
    Matrix product{};
    for (unsigned column = 0; column < 4; ++column)
    {
        for (unsigned row = 0; row < 4; ++row)
        {
            double value = 0.0;
            for (unsigned inner = 0; inner < 4; ++inner)
            {
                value += static_cast<double>(a[inner * 4 + row]) *
                         static_cast<double>(b[column * 4 + inner]);
            }
            product[column * 4 + row] = static_cast<float>(value);
        }
    }
    return product;
}

// Independently project known agent-space points; no inverse or plane algebra
// is shared with the helper under test. Returned XY are native pixel positions.
std::array<double, 3> project(const Matrix& mvp, Point agent, bool reverse,
                              std::uint32_t width, std::uint32_t height)
{
    Point clip{};
    for (unsigned row = 0; row < 4; ++row)
    {
        for (unsigned column = 0; column < 4; ++column)
        {
            clip[row] += static_cast<double>(mvp[column * 4 + row]) * agent[column];
        }
    }
    REQUIRE(clip[3] > 0.0);
    return {(clip[0] / clip[3] + 1.0) * 0.5 * width,
            (clip[1] / clip[3] + 1.0) * 0.5 * height,
            reverse ? clip[2] / clip[3] : 0.5 * (clip[2] / clip[3] + 1.0)};
}

float contactDepth(const Plane& plane, float x, float y)
{
#if defined(__clang__)
#pragma clang fp contract(off) reassociate(off)
#endif
    return (x * plane[0] + y * plane[1]) + plane[2];
}

Matrix slopedProjection()
{
    auto matrix = identity();
    // At agent Z20, viewer clip Z = .25*X - .5*Y + .125.
    matrix[2] = .25f;
    matrix[6] = -.5f;
    matrix[10] = 2.f;
    matrix[14] = -39.875f;
    return matrix;
}

Matrix perspectiveView(bool reverse)
{
    Matrix rx = identity(), ry = identity(), rz = identity(), translation = identity();
    const double pitch = 2.91, yaw = .21, roll = .31;
    rx[5] = rx[10] = static_cast<float>(std::cos(pitch));
    rx[6] = static_cast<float>(std::sin(pitch)); rx[9] = -rx[6];
    ry[0] = ry[10] = static_cast<float>(std::cos(yaw));
    ry[8] = static_cast<float>(std::sin(yaw)); ry[2] = -ry[8];
    rz[0] = rz[5] = static_cast<float>(std::cos(roll));
    rz[1] = static_cast<float>(std::sin(roll)); rz[4] = -rz[1];
    translation[12] = -17.f; translation[13] = 29.f; translation[14] = -18.f;
    const auto view = multiply(multiply(rz, multiply(ry, rx)), translation);
    Matrix projection{};
    constexpr float near = .17f, far = 73.f;
    projection[0] = 1.3f; projection[5] = 1.6f; projection[11] = -1.f;
    projection[10] = reverse ? near / (far - near) : -(far + near) / (far - near);
    projection[14] = reverse ? near * far / (far - near) : -2.f * near * far / (far - near);
    return multiply(projection, view);
}
}

TEST_CASE("Water contact depth uses native pixel Y and the correct clip-depth convention", "[water-clip][water-contact-depth]")
{
    auto matrix = slopedProjection();
    Plane reverse{}, forward{};
    REQUIRE(alMetalWaterContactDepthPlane(matrix.data(), 20.f, true, 128, 64, reverse.data()));
    REQUIRE(alMetalWaterContactDepthPlane(matrix.data(), 20.f, false, 128, 64, forward.data()));
    CHECK(reverse == Plane{.5f / 128.f, -1.f / 64.f, .375f, 1.f});
    CHECK(forward == Plane{.25f / 128.f, -.5f / 64.f, .6875f, 1.f});
    // Native fragment positions are half-centered. Positive viewer clip Y
    // increases stored row index after the vertex stage's explicit Y flip.
    for (const auto& xy : {std::array<float, 2>{40.5f, 16.5f},
                           std::array<float, 2>{80.5f, 30.5f}})
    {
        CHECK(contactDepth(reverse, xy[0], xy[1]) == .5f * xy[0] / 128.f - xy[1] / 64.f + .375f);
        CHECK(contactDepth(forward, xy[0], xy[1]) == .5f * contactDepth(reverse, xy[0], xy[1]) + .5f);
    }
    const auto published = reverse;
    matrix.fill(0.f);
    CHECK(reverse == published);
}

TEST_CASE("Water contact depth incorporates effective jitter and input extent once", "[water-clip][water-contact-depth]")
{
    auto matrix = slopedProjection();
    // Jitter is already in the input MVP. These translations are exactly a
    // quarter native pixel in X and minus three eighths of a pixel in Y.
    matrix[12] += 2.f * .25f / 128.f;
    matrix[13] += 2.f * -.375f / 64.f;
    Plane jittered{}, doubled_extent{};
    REQUIRE(alMetalWaterContactDepthPlane(matrix.data(), 20.f, true, 128, 64, jittered.data()));
    REQUIRE(alMetalWaterContactDepthPlane(matrix.data(), 20.f, true, 256, 128, doubled_extent.data()));
    const Plane expected{.5f / 128.f, -1.f / 64.f,
        .375f - (.5f / 128.f) * .25f - (-1.f / 64.f) * -.375f, 1.f};
    CHECK(jittered == expected);
    CHECK(doubled_extent == Plane{expected[0] * .5f, expected[1] * .5f, expected[2], 1.f});
    CHECK(contactDepth(jittered, 80.5f, 30.5f) == contactDepth(doubled_extent, 161.f, 61.f));
}

TEST_CASE("Water contact depth agrees with independent perspective projection through a transformed camera", "[water-clip][water-contact-depth]")
{
    constexpr std::array<Point, 4> points{{
        {16.8, -29.2, 20.0, 1.0}, {17.2, -29.2, 20.0, 1.0},
        {16.8, -28.8, 20.0, 1.0}, {17.2, -28.8, 20.0, 1.0}}};
    for (bool reverse : {false, true})
    {
        for (const auto& extent : {std::array<std::uint32_t, 2>{512, 288},
                                   std::array<std::uint32_t, 2>{3456, 2168}})
        {
            for (const auto& jitter : {std::array<float, 2>{0.f, 0.f},
                                       std::array<float, 2>{.3125f, -.4375f}})
            {
                auto matrix = perspectiveView(reverse);
                for (unsigned column = 0; column < 4; ++column)
                {
                    matrix[column * 4] += (2.f * jitter[0] / extent[0]) * matrix[column * 4 + 3];
                    matrix[column * 4 + 1] += (2.f * jitter[1] / extent[1]) * matrix[column * 4 + 3];
                }
                Plane plane{};
                REQUIRE(alMetalWaterContactDepthPlane(matrix.data(), 20.f, reverse, extent[0], extent[1], plane.data()));
                CHECK(plane[3] == 1.f);
                CHECK(plane[0] != 0.f);
                CHECK(plane[1] != 0.f);
                for (const auto& point : points)
                {
                    const auto projected = project(matrix, point, reverse, extent[0], extent[1]);
                    const float depth = contactDepth(plane, static_cast<float>(projected[0]), static_cast<float>(projected[1]));
                    CAPTURE(reverse, extent[0], extent[1], jitter[0], jitter[1], projected[0], projected[1], depth, projected[2]);
                    CHECK(projected[0] > 0.0); CHECK(projected[0] < extent[0]);
                    CHECK(projected[1] > 0.0); CHECK(projected[1] < extent[1]);
                    CHECK(projected[2] > 0.0); CHECK(projected[2] < 1.0);
                    CHECK(std::abs(static_cast<double>(depth) - projected[2]) < 0.0000005);
                }
            }
        }
    }
}

TEST_CASE("Water contact depth leaves representable noncontact source offsets distinct", "[water-clip][water-contact-depth]")
{
    auto model = identity(); model[10] = 2.f; model[14] = 17.f;
    const Plane agent{0.f, 0.f, 1.f, -20.f};
    Plane source{}, depth_plane{};
    const auto mvp = slopedProjection();
    REQUIRE(alMetalSourceWaterClipPlane(model.data(), agent.data(), source.data()));
    REQUIRE(alMetalWaterContactDepthPlane(mvp.data(), 20.f, true, 128, 64, depth_plane.data()));
    CHECK(side(source, .25f, .125f, 1.5f) == 0.f);
    const auto contact = project(mvp, {.25, .125, 20.0, 1.0}, true, 128, 64);
    CHECK(contactDepth(depth_plane, static_cast<float>(contact[0]), static_cast<float>(contact[1])) == contact[2]);
    for (float direction : {0.f, 2.f})
    {
        const float local = std::nextafter(1.5f, direction);
        const float source_side = side(source, .25f, .125f, local);
        CHECK(source_side != 0.f); // Caller must retain ordinary raster depth.
        CHECK((source_side > 0.f) == (direction > 1.5f));
        const auto displaced = project(mvp, {.25, .125, 2.0 * local + 17.0, 1.0}, true, 128, 64);
        CHECK(displaced[2] != contact[2]);
        CHECK((displaced[2] > contact[2]) == (source_side > 0.f));
    }
}

TEST_CASE("Water contact depth rejects invalid planes atomically without an edge-angle tolerance", "[water-clip][water-contact-depth]")
{
    const Plane sentinel{5.f, 6.f, 7.f, 8.f};
    Plane output = sentinel;
    auto matrix = identity();
    CHECK_FALSE(alMetalWaterContactDepthPlane(nullptr, 20.f, true, 128, 64, output.data()));
    CHECK_FALSE(alMetalWaterContactDepthPlane(matrix.data(), 20.f, true, 128, 64, nullptr));
    CHECK_FALSE(alMetalWaterContactDepthPlane(matrix.data(), 20.f, true, 0, 64, output.data()));
    CHECK_FALSE(alMetalWaterContactDepthPlane(matrix.data(), 20.f, true, 128, 0, output.data()));
    CHECK(output == sentinel);
    for (float invalid : {std::numeric_limits<float>::infinity(),
                          -std::numeric_limits<float>::infinity(),
                          std::numeric_limits<float>::quiet_NaN()})
    {
        CHECK_FALSE(alMetalWaterContactDepthPlane(matrix.data(), invalid, true, 128, 64, output.data()));
        CHECK(output == sentinel);
        for (unsigned component = 0; component < 16; ++component)
        {
            auto broken = matrix; broken[component] = invalid;
            CHECK_FALSE(alMetalWaterContactDepthPlane(broken.data(), 20.f, true, 128, 64, output.data()));
            CHECK(output == sentinel);
        }
    }
    Matrix zero{};
    CHECK_FALSE(alMetalWaterContactDepthPlane(zero.data(), 0.f, true, 128, 64, output.data()));
    CHECK(output == sentinel);
    matrix[10] = 0.f; // Singular matrix.
    CHECK_FALSE(alMetalWaterContactDepthPlane(matrix.data(), 20.f, true, 128, 64, output.data()));
    CHECK(output == sentinel);
    matrix[0] = 0.f;
    matrix[2] = matrix[8] = 1.f; // Invertible but water projects edge-on.
    CHECK_FALSE(alMetalWaterContactDepthPlane(matrix.data(), 20.f, true, 128, 64, output.data()));
    CHECK(output == sentinel);
    matrix[0] = std::numeric_limits<float>::denorm_min();
    CHECK_FALSE(alMetalWaterContactDepthPlane(matrix.data(), 0.f, true, 1, 1, output.data()));
    CHECK(output == sentinel); // A finite inverse whose published coefficients overflow.
    matrix[0] = std::numeric_limits<float>::min();
    REQUIRE(alMetalWaterContactDepthPlane(matrix.data(), 0.f, true, 128, 64, output.data()));
    CHECK(output[3] == 1.f); // Nonzero near-edge-on planes are not rejected by epsilon.
    CHECK(std::isfinite(output[0])); CHECK(std::isfinite(output[1])); CHECK(std::isfinite(output[2]));
}
