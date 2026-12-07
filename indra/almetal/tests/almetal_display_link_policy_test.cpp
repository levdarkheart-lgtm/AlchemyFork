/**
 * @file almetal_display_link_policy_test.cpp
 * @brief Display callback identity, bounded demand and fake-clock expiry.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#include "almetaldisplaylinkpolicy.h"
#include <catch2/catch_test_macros.hpp>
#include <limits>

namespace
{
using Policy = ALMetalDisplayLinkPolicy;
Policy::Update demand(std::uint64_t request, double deadline = 12.,
                      std::uint64_t generation = 1)
{
    return {generation, request, deadline, deadline + .01};
}
}

TEST_CASE("Display demand retains only the latest eligible callback", "[display-link-policy]")
{
    Policy policy;
    for (std::uint64_t request = 1; request <= 10000; ++request)
    {
        REQUIRE(policy.offer(demand(request), 10.));
        REQUIRE(policy.pending());
        REQUIRE(policy.pending()->request == request);
    }
    CHECK(policy.stats().accepted == 10000);
    CHECK(policy.stats().superseded == 9999);
    const auto update = policy.take(11.);
    REQUIRE(update);
    CHECK(update->request == 10000);
    CHECK_FALSE(policy.pending());
    CHECK_FALSE(policy.take(11.));
    CHECK(policy.stats().taken == 1);
}

TEST_CASE("Duplicate and reordered callbacks cannot replace pending demand", "[display-link-policy]")
{
    Policy policy;
    REQUIRE(policy.offer(demand(5), 10.));
    CHECK_FALSE(policy.offer(demand(5, 14.), 10.));
    CHECK_FALSE(policy.offer(demand(4, 15.), 10.));
    CHECK_FALSE(policy.offer(demand(6, 15., 2), 10.));
    CHECK_FALSE(policy.offer(demand(6, 15., 0), 10.));
    REQUIRE(policy.pending());
    CHECK(policy.pending()->request == 5);
    CHECK(policy.pending()->target_timestamp == 12.);
    CHECK(policy.stats().stale == 3);
    CHECK(policy.stats().malformed == 1);
    REQUIRE(policy.take(11.));
    CHECK_FALSE(policy.offer(demand(5, 15.), 11.));
    CHECK_FALSE(policy.pending());
}

TEST_CASE("Display deadlines expire at equality before and after frame production", "[display-link-policy]")
{
    Policy policy;
    REQUIRE(policy.offer(demand(1), 10.));
    CHECK_FALSE(policy.take(12.));
    CHECK_FALSE(policy.pending());
    CHECK(policy.stats().expired == 1);
    CHECK_FALSE(policy.offer(demand(2, 12.), 12.));
    // The immutable expired callback cannot be replayed with a later deadline.
    CHECK_FALSE(policy.offer(demand(2, 15.), 12.));
    REQUIRE(policy.offer(demand(3, 14.), 12.));
    const auto taken = policy.take(13.);
    REQUIRE(taken);
    CHECK(policy.eligible(*taken, 13.));
    CHECK_FALSE(policy.eligible(*taken, 14.));
    CHECK_FALSE(policy.eligible(*taken, 15.));
    CHECK_FALSE(policy.take(13.));
    CHECK(policy.stats().expired == 2);
}

TEST_CASE("Superseding pending demand cannot exchange an already taken drawable", "[display-link-policy]")
{
    Policy policy;
    REQUIRE(policy.offer(demand(1, 14.), 10.));
    const auto frame = policy.take(11.);
    REQUIRE(frame);
    REQUIRE(policy.offer(demand(2, 15.), 11.));
    REQUIRE(policy.offer(demand(3, 16.), 11.));
    CHECK(frame->request == 1);
    CHECK(frame->target_timestamp == 14.);
    CHECK(policy.eligible(*frame, 12.));
    CHECK(policy.pending()->request == 3);
    CHECK(policy.stats().superseded == 1);
    CHECK_FALSE(policy.eligible(demand(4), 11.));
}

TEST_CASE("Surface generation invalidates pending and already taken display demand", "[display-link-policy]")
{
    Policy policy(7);
    REQUIRE(policy.offer(demand(9, 14., 7), 10.));
    const auto frame = policy.take(10.);
    REQUIRE(frame);
    REQUIRE(policy.offer(demand(10, 14., 7), 10.));
    REQUIRE(policy.invalidate(8));
    CHECK_FALSE(policy.pending());
    CHECK_FALSE(policy.eligible(*frame, 11.));
    CHECK(policy.stats().canceled == 1);
    CHECK_FALSE(policy.offer(demand(11, 14., 7), 11.));
    REQUIRE(policy.offer(demand(1, 14., 8), 11.));
    CHECK_FALSE(policy.invalidate(7));
    CHECK_FALSE(policy.invalidate(8));
    CHECK_FALSE(policy.invalidate(0));
    REQUIRE(policy.pending());
    CHECK(policy.pending()->generation == 8);
    CHECK(policy.pending()->request == 1);
}

TEST_CASE("Malformed clocks and timestamps cannot poison valid pending demand", "[display-link-policy]")
{
    Policy policy;
    REQUIRE(policy.offer(demand(1), 10.));
    const double nan = std::numeric_limits<double>::quiet_NaN();
    const double infinity = std::numeric_limits<double>::infinity();
    for (const double clock : {nan, infinity, -infinity, -1.})
    {
        CHECK_FALSE(policy.offer(demand(2), clock));
        CHECK_FALSE(policy.take(clock));
        CHECK_FALSE(policy.eligible(demand(1), clock));
    }
    for (const double deadline : {nan, infinity, -infinity, 0., -1.})
    {
        auto invalid = demand(2);
        invalid.target_timestamp = deadline;
        CHECK_FALSE(policy.offer(invalid, 10.));
    }
    for (const double target : {nan, infinity, -infinity, 11.})
    {
        auto invalid = demand(2);
        invalid.target_presentation_timestamp = target;
        CHECK_FALSE(policy.offer(invalid, 10.));
    }
    CHECK_FALSE(policy.offer(demand(0), 10.));
    REQUIRE(policy.pending());
    CHECK(policy.pending()->request == 1);
    // Rejected malformed input did not consume the next valid identity.
    REQUIRE(policy.offer(demand(2), 10.));
    CHECK(policy.pending()->request == 2);
    CHECK(policy.stats().accepted == 2);
}

TEST_CASE("Expired pending demand is discarded instead of counted as superseded", "[display-link-policy]")
{
    Policy policy;
    REQUIRE(policy.offer(demand(1, 11.), 10.));
    REQUIRE(policy.offer(demand(2, 13.), 12.));
    CHECK(policy.stats().expired == 1);
    CHECK(policy.stats().superseded == 0);
    REQUIRE(policy.pending());
    CHECK(policy.pending()->request == 2);
}

TEST_CASE("Callback identity exhaustion fails closed without sequence wrap", "[display-link-policy]")
{
    constexpr auto maximum = std::numeric_limits<std::uint64_t>::max();
    Policy policy;
    REQUIRE(policy.offer(demand(maximum), 10.));
    REQUIRE(policy.take(11.));
    CHECK_FALSE(policy.offer(demand(1), 11.));
    CHECK_FALSE(policy.offer(demand(maximum), 11.));
    REQUIRE(policy.invalidate(maximum));
    REQUIRE(policy.offer(demand(1, 14., maximum), 11.));
    CHECK_FALSE(policy.invalidate(1));
    CHECK_FALSE(policy.invalidate(maximum));
    CHECK(policy.generation() == maximum);
    REQUIRE(policy.pending());
    CHECK(policy.pending()->generation == maximum);
}
