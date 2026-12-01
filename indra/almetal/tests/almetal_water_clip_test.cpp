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
