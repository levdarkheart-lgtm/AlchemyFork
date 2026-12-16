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

namespace
{
using Policy = ALMetalPairedPresentationPolicy;
using RealDeadlines = Policy::RealFirstDeadlines;

ALMetalRealPresentationSchedule realSchedule()
{
    return {100., 5, 9, 8, false};
}

void checkEmpty(const RealDeadlines& value)
{
    CHECK(value.requested_real == 0.);
    CHECK(value.real == 0.);
    CHECK(value.generated == 0.);
    CHECK(value.real_lateness == 0.);
    CHECK_FALSE(value.generated_selected);
}
}

TEST_CASE("Real presentation target is fixed before optional generation and copy completion",
          "[paired-presentation-policy][real-first-policy]")
{
    const auto schedule = realSchedule();
    const Policy::IssuedState issued{99.98, 5, 8};
    for (const double half : {.005, .02, .08, .1, .2,
                              std::numeric_limits<double>::quiet_NaN()})
    for (const bool copied : {false, true})
    for (const double now : {100.001, 100.01, 100.04})
    {
        CAPTURE(half, copied, now);
        RealDeadlines output;
        REQUIRE(Policy::planRealFirst(now, schedule, issued, copied, half, output));
        CHECK(std::abs(output.requested_real - 100.05) < 1.e-12);
        CHECK(output.real == output.requested_real);
        CHECK(output.real_lateness == 0.);
        if (!copied) CHECK_FALSE(output.generated_selected);
    }
    CHECK(issued.last_native_deadline == 99.98);
    CHECK(issued.source_frame == 8);
    CHECK(issued.content_epoch == 5);
}

TEST_CASE("Already copied timely generation precedes the independently targeted real frame",
          "[paired-presentation-policy][real-first-policy]")
{
    RealDeadlines output;
    const Policy::IssuedState issued{99.98, 5, 8};
    REQUIRE(Policy::planRealFirst(100.01, realSchedule(), issued, true, .01, output));
    REQUIRE(output.generated_selected);
    CHECK(std::abs(output.generated - 100.04) < 1.e-12);
    CHECK(std::abs(output.real - 100.05) < 1.e-12);
    CHECK(output.generated < output.real);
    CHECK(output.generated > issued.last_native_deadline);
    CHECK(output.real_lateness == 0.);

    const double generated_target = output.generated;
    REQUIRE(Policy::planRealFirst(generated_target - Policy::scheduling_lead - .000001,
        realSchedule(), issued, true, .01, output));
    CHECK(output.generated_selected);
    REQUIRE(Policy::planRealFirst(generated_target - Policy::scheduling_lead + .000001,
        realSchedule(), issued, true, .01, output));
    CHECK_FALSE(output.generated_selected);
    CHECK(output.generated == 0.);
    CHECK(std::abs(output.real - 100.05) < 1.e-12);
}

TEST_CASE("Late real presentation proceeds without rebasing its target or waiting for generated output",
          "[paired-presentation-policy][real-first-policy]")
{
    for (const bool copied : {false, true})
    {
        RealDeadlines output;
        REQUIRE(Policy::planRealFirst(100.12, realSchedule(), {99.98, 5, 8}, copied, .02, output));
        CHECK(std::abs(output.requested_real - 100.05) < 1.e-12);
        CHECK(std::abs(output.real - 100.121) < 1.e-12);
        CHECK(std::abs(output.real_lateness - .071) < 1.e-12);
        CHECK_FALSE(output.generated_selected);
        CHECK(output.generated == 0.);
    }
}

TEST_CASE("An irreversible native tail orders real output without moving its requested target",
          "[paired-presentation-policy][real-first-policy]")
{
    Policy policy;
    policy.previous_real_deadline = 102.; // Legacy reference state is independent.
    const Policy::IssuedState issued{100.075, 5, 8};
    RealDeadlines output;
    REQUIRE(policy.planRealFirst(100.01, realSchedule(), issued, true, .01, output));
    CHECK(std::abs(output.requested_real - 100.05) < 1.e-12);
    CHECK(std::abs(output.real - 100.076) < 1.e-12);
    CHECK(std::abs(output.real_lateness - .026) < 1.e-12);
    CHECK_FALSE(output.generated_selected);
    CHECK(issued.last_native_deadline == 100.075);
    CHECK(issued.source_frame == 8);
    CHECK(policy.previous_real_deadline == 102.);

    auto touching = issued;
    touching.last_native_deadline = realSchedule().ready_host_time + Policy::real_latency_budget - .02;
    REQUIRE(Policy::planRealFirst(100.01, realSchedule(), touching, true, .02, output));
    CHECK_FALSE(output.generated_selected); // G cannot issue before or at an earlier native tail.
    touching.last_native_deadline -= .000001;
    REQUIRE(Policy::planRealFirst(100.01, realSchedule(), touching, true, .02, output));
    CHECK(output.generated_selected);
}

TEST_CASE("A real frame issued between FX endpoints withholds their midpoint while preserving real progress",
          "[paired-presentation-policy][real-first-policy]")
{
    auto schedule = realSchedule();
    schedule.current_source_frame = 10;
    const Policy::IssuedState displayed_b{99.98, 5, 9};
    RealDeadlines output;
    REQUIRE(Policy::planRealFirst(100.01, schedule, displayed_b, true, .01, output));
    CHECK_FALSE(output.generated_selected); // FX's previous encoded A is still 8, but real B=9 issued.
    CHECK(std::abs(output.real - 100.05) < 1.e-12);
    schedule.previous_encoded_source_frame = 9; // A later coherent encoded pair can become eligible.
    REQUIRE(Policy::planRealFirst(100.01, schedule, displayed_b, true, .01, output));
    CHECK(output.generated_selected);
}

TEST_CASE("Content ordering survives generation reseeds and permits equal-source UI redraws",
          "[paired-presentation-policy][real-first-policy]")
{
    const Policy::IssuedState issued{99.98, 5, 8};
    auto schedule = realSchedule();
    RealDeadlines output;
    for (const std::uint64_t epoch : {5u, 6u, 0u})
    {
        schedule.content_epoch = epoch;
        schedule.current_source_frame = 7;
        CHECK_FALSE(Policy::planRealFirst(100.01, schedule, issued, true, .01, output));
        checkEmpty(output);
    }
    for (const bool retained : {false, true})
    {
        schedule = realSchedule();
        schedule.current_source_frame = 8; // This is the background's world source, not a later UI serial.
        schedule.retained_ui_redraw = retained;
        REQUIRE(Policy::planRealFirst(100.01, schedule, issued, true, .01, output));
        CHECK_FALSE(output.generated_selected);
        schedule.ready_host_time = 100.02;
        REQUIRE(Policy::planRealFirst(100.03, schedule, issued, true, .01, output));
        CHECK_FALSE(output.generated_selected);
        CHECK(std::abs(output.requested_real - 100.07) < 1.e-12);
    }
    schedule = realSchedule();
    schedule.retained_ui_redraw = true;
    REQUIRE(Policy::planRealFirst(100.01, schedule, issued, true, .01, output));
    CHECK_FALSE(output.generated_selected);
}

TEST_CASE("Unknown or mismatched content keys preserve real output and cannot grant generation",
          "[paired-presentation-policy][real-first-policy]")
{
    for (unsigned missing = 0; missing < 5; ++missing)
    {
        auto schedule = realSchedule();
        Policy::IssuedState issued{99.98, 5, 8};
        if (missing == 0) schedule.content_epoch = 0;
        if (missing == 1) schedule.current_source_frame = 0;
        if (missing == 2) schedule.previous_encoded_source_frame = 0;
        if (missing == 3) issued.content_epoch = 0;
        if (missing == 4) issued.source_frame = 0;
        RealDeadlines output;
        REQUIRE(Policy::planRealFirst(100.01, schedule, issued, true, .01, output));
        CHECK_FALSE(output.generated_selected);
        CHECK(std::abs(output.real - 100.05) < 1.e-12);
    }
    auto schedule = realSchedule();
    schedule.content_epoch = 6;
    RealDeadlines output;
    REQUIRE(Policy::planRealFirst(100.01, schedule, {99.98, 5, 8}, true, .01, output));
    CHECK_FALSE(output.generated_selected);
    schedule.current_source_frame = 1;
    schedule.previous_encoded_source_frame = 0;
    // A hard Surface/context reset explicitly clears the issued state; a mere
    // FX history reseed above did not grant permission to display older content.
    REQUIRE(Policy::planRealFirst(100.01, schedule, {}, true, .01, output));
    CHECK_FALSE(output.generated_selected);
}

TEST_CASE("Invalid generated intervals do not deny required real presentation",
          "[paired-presentation-policy][real-first-policy]")
{
    for (const double half : {0., -.01, .100001,
                              std::numeric_limits<double>::quiet_NaN(),
                              std::numeric_limits<double>::infinity()})
    {
        RealDeadlines output;
        REQUIRE(Policy::planRealFirst(100.01, realSchedule(), {99.98, 5, 8}, true, half, output));
        CHECK_FALSE(output.generated_selected);
        CHECK(output.generated == 0.);
        CHECK(std::abs(output.real - 100.05) < 1.e-12);
    }
}

TEST_CASE("Invalid host clocks and excessive irreversible tails fail without mutating issued state",
          "[paired-presentation-policy][real-first-policy]")
{
    const double nan = std::numeric_limits<double>::quiet_NaN();
    const double infinity = std::numeric_limits<double>::infinity();
    const Policy::IssuedState issued{99.98, 5, 8};
    RealDeadlines output;
    REQUIRE(Policy::planRealFirst(100.01, realSchedule(), issued, true, .01, output));
    REQUIRE(output.generated_selected);
    for (const double now : {0., -1., nan, infinity})
    {
        CHECK_FALSE(Policy::planRealFirst(now, realSchedule(), issued, true, .01, output));
        checkEmpty(output);
    }
    for (const double ready : {0., -1., 100.02, nan, infinity})
    {
        auto schedule = realSchedule();
        schedule.ready_host_time = ready;
        CHECK_FALSE(Policy::planRealFirst(100.01, schedule, issued, true, .01, output));
        checkEmpty(output);
    }
    for (const double tail : {-1., 101., nan, infinity})
    {
        const Policy::IssuedState invalid{tail, 5, 8};
        CHECK_FALSE(Policy::planRealFirst(100.01, realSchedule(), invalid, true, .01, output));
        checkEmpty(output);
        CHECK(invalid.source_frame == 8);
        CHECK(invalid.content_epoch == 5);
    }
    CHECK(issued.last_native_deadline == 99.98);
    CHECK(issued.source_frame == 8);
}

TEST_CASE("Generated decision stays inside the unchanged required-real budget",
          "[paired-presentation-policy]")
{
    using Policy = ALMetalPairedPresentationPolicy;
    auto schedule = realSchedule();
    const double decision = Policy::generatedDecisionTime(schedule, .02);
    CHECK(std::abs(decision - (schedule.ready_host_time + .05 - .02 - .001)) < 1.e-12);
    Policy::IssuedState issued{99.98, 5, 8};
    Policy::RealFirstDeadlines early, closed;
    REQUIRE(Policy::planRealFirst(decision - .001, schedule, issued, true, .02, early));
    CHECK(early.generated_selected);
    REQUIRE(Policy::planRealFirst(decision, schedule, issued, false, .02, closed));
    CHECK_FALSE(closed.generated_selected);
    CHECK(closed.requested_real == early.requested_real);
    CHECK(closed.real == early.real);
    CHECK(decision < closed.requested_real);
}

TEST_CASE("Generated decision rejects malformed timing without inventing a later real target",
          "[paired-presentation-policy]")
{
    using Policy = ALMetalPairedPresentationPolicy;
    for (double interval : {0., -1., .101, std::numeric_limits<double>::quiet_NaN()})
        CHECK(Policy::generatedDecisionTime(realSchedule(), interval) == 0.);
    auto schedule = realSchedule(); schedule.ready_host_time = 0.;
    CHECK(Policy::generatedDecisionTime(schedule, .02) == 0.);
}

TEST_CASE("Late-copy opportunity starts at actual R readiness and bounds only added owner hold",
          "[paired-presentation-policy][copy-ready]")
{
    using Policy = ALMetalPairedPresentationPolicy;
    ALMetalRealPresentationSchedule schedule{1., 7, 11, 10, false};
    Policy::IssuedState issued{9.99, 7, 10};
    Policy::RealFirstDeadlines result;
    REQUIRE(Policy::planCopyReady(10., 10., schedule, issued, true, .02, result));
    CHECK(result.generated_selected);
    CHECK(std::abs(result.generated - 10.001) < 1.e-12);
    CHECK(std::abs(result.real - 10.021) < 1.e-12);
    CHECK(std::abs(result.requested_real - 10.05) < 1.e-12);
    CHECK(result.real_lateness == 0.);
    CHECK(std::abs(Policy::copyReadyDecisionTime(10., .02) - 10.029) < 1.e-12);
    // UI's much older CPU stamp cannot expire or extend this opportunity.
    schedule.ready_host_time = 0.;
    REQUIRE(Policy::planCopyReady(10., 10., schedule, issued, true, .02, result));
    CHECK(result.generated_selected);
    REQUIRE(Policy::planCopyReady(10.03, 10., schedule, issued, true, .02, result));
    CHECK_FALSE(result.generated_selected);
    CHECK(std::abs(result.real - 10.031) < 1.e-12); // R-only is immediate; it does not wait out the cap.
    REQUIRE(Policy::planCopyReady(10.1, 10., schedule, issued, false, .02, result));
    CHECK_FALSE(result.generated_selected);
    CHECK(result.real_lateness > .05); // Truthful main-service delay, never a forged ready stamp.
}

TEST_CASE("Late-copy generated selection preserves content order and irreversible native tail",
          "[paired-presentation-policy][copy-ready]")
{
    using Policy = ALMetalPairedPresentationPolicy;
    ALMetalRealPresentationSchedule schedule{1., 7, 11, 10, false};
    Policy::IssuedState issued{10.04, 7, 10};
    Policy::RealFirstDeadlines result;
    REQUIRE(Policy::planCopyReady(10., 10., schedule, issued, true, .02, result));
    CHECK_FALSE(result.generated_selected); // Native tail would exceed the 50ms hold cap.
    CHECK(result.real > issued.last_native_deadline);
    issued.last_native_deadline = 9.99;
    for (unsigned control = 0; control != 5; ++control)
    {
        auto input = schedule;
        if (control == 0) input.content_epoch = 8;
        if (control == 1) input.previous_encoded_source_frame = 9;
        if (control == 2) input.current_source_frame = 10;
        if (control == 3) input.retained_ui_redraw = true;
        if (control == 4) input.current_source_frame = 0;
        REQUIRE(Policy::planCopyReady(10., 10., input, issued, true, .02, result));
        CHECK_FALSE(result.generated_selected);
    }
    schedule.current_source_frame = 9; schedule.content_epoch = 8;
    CHECK_FALSE(Policy::planCopyReady(10., 10., schedule, issued, true, .02, result));
    CHECK_FALSE(Policy::planCopyReady(10., 10.01, schedule, issued, false, .02, result));
    schedule.current_source_frame = 11;
    CHECK_FALSE(Policy::planCopyReady(10., std::numeric_limits<double>::quiet_NaN(), schedule, issued, false, .02, result));
    CHECK_FALSE(Policy::planCopyReady(1.e20, 1.e20, schedule, issued, false, .02, result));
}
