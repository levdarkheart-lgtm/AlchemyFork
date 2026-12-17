/**
 * @file almetal_shadow_handoff_test.cpp
 * @brief Deferred shadow CPU retirement and owner-time attribution.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#include "../almetalshadowhandoff.h"
#include <catch2/catch_test_macros.hpp>

namespace S = ALMetalShadowCPU;

TEST_CASE("Shadow handoff keeps the record through its final settlement", "[almetal][shadow-handoff]")
{
    S::Accounting accounting;
    S::DeferredOwner deferred;
    int key = 0;
    const auto token = accounting.begin(true, &key, {7, ALMetalDiagnosticTelemetry::ViewKind::main, -1});
    REQUIRE(token);
    REQUIRE(deferred.defer(token, {100, 80, true}));
    CHECK_FALSE(deferred.defer(token + 1, {999, 999, true}));
    CHECK(deferred.token() == token);
    S::DeferredOwner::Completed result;
    CHECK_FALSE(deferred.take(false, result));
    REQUIRE(accounting.find(token));
    deferred.settled(token, deferred.measurement(), {20, 3, true}, false);
    CHECK_FALSE(deferred.take(false, result));
    // Unrelated owner work is intentionally absent: this is not elapsed wall
    // time since handoff. A different token cannot modify this invocation.
    deferred.settled(token + 1, deferred.measurement(), {8000, 7000, true}, true);
    deferred.settled(token, deferred.measurement(), {30, 2, true}, false);
    REQUIRE(deferred.take(true, result));
    CHECK(result.token == token);
    CHECK(result.owner.wall_ns == 150);
    CHECK(result.owner.cpu_ns == 85);
    CHECK(result.owner.cpu_valid);
    CHECK_FALSE(result.canceled);
    accounting.find(token)->owner = result.owner;
    REQUIRE(accounting.finish(token, result.canceled));
    S::Record record;
    REQUIRE(accounting.flush(token, record));
    CHECK(record.frame.frame_id == 7);
    CHECK(record.owner.wall_ns == 150);
    CHECK_FALSE(deferred.active());
    CHECK_FALSE(deferred.take(true, result));
    CHECK_FALSE(accounting.flush(token, record));
}

TEST_CASE("Shadow handoff cancellation retires once and permits reuse", "[almetal][shadow-handoff]")
{
    S::DeferredOwner deferred;
    S::DeferredOwner::Completed result;
    REQUIRE(deferred.defer(22, {40, 35, true}));
    deferred.settled(22, deferred.measurement(), {5, 0, false}, true);
    deferred.settled(22, deferred.measurement(), {8, 2, true}, false);
    REQUIRE(deferred.take(true, result));
    CHECK(result.canceled);
    CHECK_FALSE(result.owner.cpu_valid);
    CHECK(result.owner.wall_ns == 53);
    CHECK_FALSE(deferred.take(true, result));
    REQUIRE(deferred.defer(23, {1, 1, true}));
    deferred.settled(22, deferred.measurement(), {500, 300, true}, true); // Stale callback.
    REQUIRE(deferred.take(true, result));
    CHECK(result.token == 23);
    CHECK(result.owner.wall_ns == 1);
    CHECK_FALSE(result.canceled);
}

TEST_CASE("Shadow handoff eligibility is independent of CPU diagnostics", "[almetal][shadow-handoff]")
{
    S::DeferredOwner deferred;
    S::DeferredOwner::Completed result;
    REQUIRE(deferred.defer(0, {}));
    CHECK(deferred.active());
    deferred.settled(0, deferred.measurement(), {}, false);
    CHECK_FALSE(deferred.take(false, result));
    REQUIRE(deferred.take(true, result));
    CHECK(result.token == 0);
    CHECK(result.owner.wall_ns == 0);
    CHECK_FALSE(deferred.active());
}

TEST_CASE("Shadow handoff reentrant settlement is counted once", "[almetal][shadow-handoff]")
{
    S::DeferredOwner deferred;
    REQUIRE(deferred.defer(9, {100, 80, true}));
    const auto outer_before = deferred.measurement();
    deferred.settled(9, deferred.measurement(), {20, 10, true}, false);
    S::DeferredOwner::Completed result;
    CHECK_FALSE(deferred.take(false, result)); // Outer settlement still borrows its view.
    deferred.settled(9, outer_before, {70, 50, true}, false); // Includes the inner20/10.
    REQUIRE(deferred.take(true, result));
    CHECK(result.owner.wall_ns == 170);
    CHECK(result.owner.cpu_ns == 130);
}
