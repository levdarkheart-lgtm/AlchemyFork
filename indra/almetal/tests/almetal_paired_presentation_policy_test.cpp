/** Pure host-deadline invariants; no device, drawable or display timing claim. */
#include "../almetalpairedpresentationpolicy.h"
#include <catch2/catch_test_macros.hpp>
#include <cmath>
#include <limits>

TEST_CASE("Paired host deadlines are future ordered and do not overlap an earlier pair",
          "[paired-presentation-policy]")
{
    ALMetalPairedPresentationPolicy policy;
    ALMetalPairedPresentationPolicy::Deadlines first, second;
    REQUIRE(policy.plan(100., .02, first));
    CHECK(first.generated > 100.);
    CHECK(std::abs(first.real - first.generated - .02) < 1.e-12);
    REQUIRE(policy.plan(100.002, .02, second));
    CHECK(second.generated >= first.real + .02);
    CHECK(second.real > second.generated);
    CHECK(policy.previous_real_deadline == second.real);
}

TEST_CASE("A late producer starts a new future pair instead of issuing two expired deadlines",
          "[paired-presentation-policy]")
{
    ALMetalPairedPresentationPolicy policy;
    ALMetalPairedPresentationPolicy::Deadlines first, late;
    REQUIRE(policy.plan(100., .02679, first));
    REQUIRE(policy.plan(101., .02679, late));
    CHECK(std::abs(late.generated - 101. - policy.scheduling_lead) < 1.e-12);
    CHECK(std::abs(late.real - late.generated - .02679) < 1.e-12);
}

TEST_CASE("Invalid pair clock or half interval cannot mutate the accepted timeline",
          "[paired-presentation-policy]")
{
    ALMetalPairedPresentationPolicy policy;
    ALMetalPairedPresentationPolicy::Deadlines accepted, rejected;
    REQUIRE(policy.plan(100., .02, accepted));
    const auto previous = policy.previous_real_deadline;
    for (double interval : {0., -.02, .100001,
                            std::numeric_limits<double>::quiet_NaN(),
                            std::numeric_limits<double>::infinity()})
    {
        CAPTURE(interval);
        CHECK_FALSE(policy.plan(100.01, interval, rejected));
        CHECK(rejected.generated == 0.); CHECK(rejected.real == 0.);
        CHECK(policy.previous_real_deadline == previous);
    }
    for (double now : {0., -1., std::numeric_limits<double>::quiet_NaN(),
                       std::numeric_limits<double>::infinity()})
    {
        CAPTURE(now);
        CHECK_FALSE(policy.plan(now, .02, rejected));
        CHECK(policy.previous_real_deadline == previous);
    }
}

TEST_CASE("Pair scheduling refuses an excessive future queue and preserves an issued tail across reset",
          "[paired-presentation-policy]")
{
    ALMetalPairedPresentationPolicy policy;
    ALMetalPairedPresentationPolicy::Deadlines output;
    policy.previous_real_deadline = 101.;
    CHECK_FALSE(policy.plan(100., .02, output));
    CHECK(output.generated == 0.); CHECK(output.real == 0.);
    CHECK(policy.previous_real_deadline == 101.);
    policy.reset(); CHECK(policy.previous_real_deadline == 0.);
    REQUIRE(policy.plan(100., .02, output));
    const auto native_issued_tail = output.real;
    policy.reset();
    // Surface owns the native issued tail separately: resetting an unissued
    // transaction does not make already-issued platform requests disappear.
    policy.previous_real_deadline = native_issued_tail;
    REQUIRE(policy.plan(100.001, .02, output));
    CHECK(output.generated >= native_issued_tail + .02);
    CHECK(output.real - 100.001 <= policy.maximum_future_lead);
}

TEST_CASE("Missing presentation callbacks only retire GPU-complete leases after their bounded deadline grace",
          "[paired-presentation-policy]")
{
    using Policy = ALMetalPairedPresentationPolicy;
    CHECK_FALSE(Policy::unobservedRetirementDue(102., 101., false, false));
    CHECK_FALSE(Policy::unobservedRetirementDue(102., 101., true, true));
    CHECK_FALSE(Policy::unobservedRetirementDue(101.5, 101., true, false));
    CHECK(Policy::unobservedRetirementDue(101.500001, 101., true, false));
    CHECK_FALSE(Policy::unobservedRetirementDue(102., 0., true, false));
    CHECK_FALSE(Policy::unobservedRetirementDue(
        std::numeric_limits<double>::quiet_NaN(), 101., true, false));
    CHECK_FALSE(Policy::unobservedRetirementDue(102.,
        std::numeric_limits<double>::infinity(), true, false));
}
