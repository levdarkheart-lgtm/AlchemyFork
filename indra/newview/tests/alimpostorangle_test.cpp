/**
 * @file alimpostorangle_test.cpp
 * @brief Regression tests for impostor refresh at the signed camera seam.
 * $LicenseInfo:firstyear=2026&license=viewerlgpl$
 * Copyright (C) 2026, Alchemy Viewer Project
 * Licensed under the GNU Lesser General Public License version 2.1 only.
 * $/LicenseInfo$
 */
#include <catch2/catch_test_macros.hpp>
#include "../alimpostorangle.h"

#include <algorithm>
#include <random>

namespace
{
constexpr float pi = std::numbers::pi_v<float>;

ALImpostorAngle view(double degrees, float weight = 2.f, float pitch = 0.f)
{
    const double r = degrees * std::numbers::pi / 180.;
    return {float(std::atan2(std::sin(r), std::cos(r))), pitch * weight, weight};
}

// Lift the direction using dot and cross products of the two unit vectors.
double reference(ALImpostorAngle a, ALImpostorAngle b)
{
    const double x = a.yaw, y = b.yaw;
    const double cross = std::sin(x)*std::cos(y) - std::cos(x)*std::sin(y);
    const double dot = std::cos(x)*std::cos(y) + std::sin(x)*std::sin(y);
    return std::max({std::abs(std::atan2(cross, dot)*a.weight + y*(a.weight - b.weight)),
                     std::abs(double(a.weightedPitch) - b.weightedPitch),
                     std::abs(double(a.weight) - b.weight)});
}
}

TEST_CASE("A smooth turn across signed yaw has ordinary sensitivity", "[impostor]")
{
    for (double d : {1., 0.1, 0.001})
    for (double side : {1., -1.})
    for (float w : {0.5f, 1.f, 1.8f, 2.f})
    {
        const auto before = view(side*(180.-d), w);
        const auto after = view(-side*(180.-d), w);
        REQUIRE(std::abs(after.yaw*w - before.yaw*w) > 3.f);
        REQUIRE_FALSE(after.changedFrom(before, 0.1f));
        for (double center : {0., 45., -45., 90., -90., 135., -135.})
        for (float threshold : {0.00001f, 0.001f, 0.01f, 0.1f})
        {
            REQUIRE(view(center+side*d, w).changedFrom(view(center-side*d, w), threshold)
                    == after.changedFrom(before, threshold));
        }
    }
    const ALImpostorAngle left{-pi, 0.f, 2.f}, right{pi, 0.f, 2.f};
    REQUIRE_FALSE(left.changedFrom(right, 0.f));
    REQUIRE_FALSE(right.changedFrom(left, 0.f));
}

TEST_CASE("Each sample retains its weight and the original strict threshold", "[impostor]")
{
    const ALImpostorAngle zero{0.f, 0.f, 1.f};
    constexpr float t = 0.25f;
    for (float yaw : {std::nextafter(t, 0.f), t, std::nextafter(t, 1.f)})
    {
        const ALImpostorAngle current{yaw, 0.f, 1.f};
        REQUIRE(current.changedFrom(zero, t) == (yaw > t));
    }
    REQUIRE(view(150., 1.1f).changedFrom(view(150., 1.f), 0.2f));
    REQUIRE_FALSE(view(0., 1.1f).changedFrom(zero, 0.2f));
    REQUIRE(view(-179.9, 1.2f).changedFrom(view(179.9, 1.f), 0.3f));
    REQUIRE(view(-179.9, 1.f, 1.57f).changedFrom(view(179.9, 1.f), 0.3f));
    REQUIRE(view(0., 1.4f).changedFrom(zero, 0.3f));
    REQUIRE(view(180., 2.f).changedFrom(view(0., 2.f), 6.f));
    REQUIRE(zero.changedFrom({}, 2.f));
    for (float invalid : {std::numeric_limits<float>::quiet_NaN(), std::numeric_limits<float>::infinity(), 4.f})
    {
        const ALImpostorAngle bad{invalid, 0.f, 1.f};
        REQUIRE(bad.changedFrom(zero, 10.f));
        REQUIRE(zero.changedFrom(bad, 10.f));
    }
}

TEST_CASE("Repeated turns compare to the last publication, including after reversal", "[impostor]")
{
    auto baked = view(179.);
    REQUIRE_FALSE(view(-179.).changedFrom(baked, 0.15f));
    REQUIRE_FALSE(view(178.).changedFrom(baked, 0.15f));
    REQUIRE(view(-176.).changedFrom(baked, 0.15f));
    for (int step = 0; step < 1440; ++step)
    {
        const auto next = view(step < 720 ? step : 1440-step);
        const bool update = next.changedFrom(baked, 0.15f);
        REQUIRE(update == (reference(next, baked) > 0.15));
        if (update) baked = next;
    }
}

TEST_CASE("Weighted angular decisions agree with geometric displacement", "[impostor]")
{
    std::mt19937 rng(177);
    const auto unit = [&] { return double(rng()) / rng.max(); };
    for (int i = 0; i < 8192; ++i)
    {
        const auto a = view(720.*unit(), float(2.*unit()), float(3.*unit()-1.5));
        const auto b = view(720.*unit(), float(2.*unit()), float(3.*unit()-1.5));
        const float t = float(6.*unit());
        const double expected = reference(a, b);
        // A float decision at an adjacent threshold is tested separately.
        if (std::abs(expected-t) > 0.000004 && std::abs(std::abs(a.yaw-b.yaw)-pi) > 0.000001f)
        {
            REQUIRE(a.changedFrom(b, t) == (expected > t));
        }
    }
}
