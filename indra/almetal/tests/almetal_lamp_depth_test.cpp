/** SPDX-License-Identifier: LGPL-2.1-or-later */
#include "../almetallampdepth.h"
#include <catch2/catch_test_macros.hpp>
#include <array>
#include <random>

namespace
{
std::array<float, 16> perspective(float a = 1.f, float b = 0.f, float c = -1.f)
{
    std::array<float, 16> m{};
    m[0] = m[5] = 1.f; m[11] = a; m[14] = c; m[15] = b;
    return m;
}
}
TEST_CASE("almetal: lamp depth certificate declines unsupported reconstruction", "[almetal][lamp-depth]")
{
    const auto m = perspective();
    CHECK(ALMetalLampDepth::certify(m.data(), true).valid);
    CHECK_FALSE(ALMetalLampDepth::certify(m.data(), false).valid);
    CHECK_FALSE(ALMetalLampDepth::certify(nullptr, true).valid);
    for (unsigned index : {2u, 3u, 6u, 7u, 10u})
    {
        auto invalid = m; invalid[index] = .00001f;
        CHECK_FALSE(ALMetalLampDepth::certify(invalid.data(), true).valid);
    }
    for (unsigned index = 0; index < 16; ++index)
    {
        auto invalid = m; invalid[index] = NAN;
        CHECK_FALSE(ALMetalLampDepth::certify(invalid.data(), true).valid);
    }
    for (float a : {-1.f, 0.f, 1.e-10f, 1.e10f})
    { const auto invalid = perspective(a); CHECK_FALSE(ALMetalLampDepth::certify(invalid.data(), true).valid); }
    for (float c : {0.f, 1.f, -1.e-6f, -1.e6f})
    { const auto invalid = perspective(1.f, 0.f, c); CHECK_FALSE(ALMetalLampDepth::certify(invalid.data(), true).valid); }
}

TEST_CASE("almetal: lamp depth bound accounts for clamped W and exact per-draw inverse", "[almetal][lamp-depth]")
{
    double depth = 0.;
    const auto m = perspective(); const auto c = ALMetalLampDepth::certify(m.data(), true);
    float light[4]{0.f, 0.f, -2.f, 1.f};
    REQUIRE(ALMetalLampDepth::farDepth(c, light, depth));
    CHECK(depth > .3); CHECK(depth < 1./3.);
    // Sky depth0 and clearly farther receivers fail; radius boundary retained.
    CHECK(0.f < depth); CHECK(.25f < depth); CHECK(float(1./3.) >= depth);
    light[2] = -999999.f; light[3] = 4.f;
    CHECK_FALSE(ALMetalLampDepth::farDepth(c, light, depth));
    const auto scaled = perspective(1.f, 0.f, -2.f);
    CHECK(ALMetalLampDepth::farDepth(ALMetalLampDepth::certify(scaled.data(), true), light, depth));
    light[2] = 2.f; light[3] = .5f;
    CHECK_FALSE(ALMetalLampDepth::farDepth(c, light, depth));
    light[2] = 0.f; light[3] = 2.f;
    CHECK(ALMetalLampDepth::farDepth(c, light, depth));
    light[3] = -1.f; CHECK_FALSE(ALMetalLampDepth::farDepth(c, light, depth));
    light[3] = INFINITY; CHECK_FALSE(ALMetalLampDepth::farDepth(c, light, depth));
}

TEST_CASE("almetal: rejected depths are beyond sphere for float shader reconstruction", "[almetal][lamp-depth]")
{
    std::mt19937 random(0x141856u);
    std::uniform_real_distribution<float> unit(0.f, 1.f);
    std::size_t admissions = 0, rejected = 0, potential = 0;
    for (unsigned sample = 0; sample < 20000; ++sample)
    {
        const float a = std::exp2(-8.f + unit(random) * 16.f);
        const float b = unit(random) < .5f ? 0.f : std::exp2(-24.f + unit(random) * 20.f);
        const float c = -std::exp2(-8.f + unit(random) * 16.f);
        const auto m = perspective(a, b, c);
        const auto certificate = ALMetalLampDepth::certify(m.data(), true);
        const float z = -std::exp2(-5.f + unit(random) * 20.f);
        float light[4]{unit(random) * 3.f, -unit(random), z, std::abs(z) * (.01f + unit(random))};
        double bound = 0.;
        if (!ALMetalLampDepth::farDepth(certificate, light, bound)) continue;
        ++admissions;
        const float exact_far_depth = (c / (light[2] - light[3]) - b) / a;
        for (float d : {0.f, unit(random), std::nextafter(float(bound), 0.f), float(bound),
                        std::nextafter(float(bound), 1.f), exact_far_depth})
        {
            if (!(d >= 0.f && d <= 1.f)) continue;
            const float receiver_z = c / std::max(std::fma(a, d, b), 1.e-6f);
            const bool can_contribute = std::abs(receiver_z - light[2]) <= light[3];
            if (can_contribute) ++potential;
            if (double(d) < bound)
            {
                ++rejected;
                REQUIRE_FALSE(can_contribute);
            }
        }
    }
    CHECK(admissions > 10000); CHECK(rejected > 10000); CHECK(potential > 1000);
}
