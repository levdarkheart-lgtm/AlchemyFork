/**
 * @file almetal_shadow_cpu_test.cpp
 * @brief Shadow invocation attribution, bounded slots and one-shot emission.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#include "../almetalshadowcpu.h"
#include <catch2/catch_test_macros.hpp>

namespace S = ALMetalShadowCPU;
namespace D = ALMetalDiagnosticTelemetry;

TEST_CASE("Shadow CPU accounting off preserves existing records and declines no work",
          "[almetal][shadow-cpu]")
{
    S::Accounting accounting;
    int key = 0;
    CHECK(accounting.begin(false, &key, {10,D::ViewKind::main,-1}) == 0);
    CHECK(accounting.stats().begun == 0);
    const auto token = accounting.begin(true, &key, {11,D::ViewKind::main,-1});
    REQUIRE(token);
    auto* record = accounting.find(token); REQUIRE(record);
    record->views[0].logical_batches = 73;
    CHECK(accounting.begin(false, &key, {12,D::ViewKind::ordinary_probe,3}) == 0);
    CHECK(accounting.token(&key) == token);
    REQUIRE(accounting.find(&key, token));
    CHECK(accounting.find(token)->frame.frame_id == 11);
    CHECK(accounting.find(token)->views[0].logical_batches == 73);
    CHECK(accounting.stats().begun == 1);
    CHECK(accounting.stats().duplicate_declines == 0);
    CHECK(accounting.stats().capacity_declines == 0);
}

TEST_CASE("Shadow CPU nested invocations finish independently and bound diagnostic storage",
          "[almetal][shadow-cpu]")
{
    S::Accounting accounting;
    std::array<int,5> keys{};
    std::array<S::Token,4> tokens{};
    for (unsigned index = 0; index < tokens.size(); ++index)
    {
        tokens[index] = accounting.begin(true, &keys[index],
            {100 + index,D::ViewKind::shadow,static_cast<int>(index)});
        REQUIRE(tokens[index]);
        accounting.find(tokens[index])->views[index].native_batches = 50 + index;
    }
    CHECK(accounting.begin(true, &keys[4], {}) == 0);
    CHECK(accounting.stats().capacity_declines == 1);
    CHECK(accounting.begin(true, &keys[1], {}) == 0);
    CHECK(accounting.stats().duplicate_declines == 1);
    CHECK(accounting.begin(true, nullptr, {}) == 0);
    CHECK(accounting.stats().invalid_key_declines == 1);
    S::Record output;
    output.frame.frame_id = 999;
    CHECK_FALSE(accounting.flush(tokens[0], output));
    CHECK(output.frame.frame_id == 999); // An early flush changes neither owner.
    S::Token replacement = 0;
    for (unsigned index : {2u,0u,3u,1u})
    {
        REQUIRE(accounting.finish(tokens[index]));
        CHECK_FALSE(accounting.find(tokens[index]));
        REQUIRE(accounting.flush(tokens[index], output));
        CHECK(output.frame.frame_id == 100 + index);
        CHECK(output.frame.view_index == static_cast<int>(index));
        CHECK(output.views[index].native_batches == 50 + index);
        CHECK_FALSE(accounting.flush(tokens[index], output));
        if (index == 2)
        {
            replacement = accounting.begin(true, &keys[4], {200,D::ViewKind::main,-1});
            REQUIRE(replacement); CHECK(replacement != tokens[2]);
            REQUIRE(accounting.find(tokens[0]));
            CHECK(accounting.find(tokens[0])->views[0].native_batches == 50);
        }
    }
    REQUIRE(accounting.find(replacement));
    CHECK(accounting.find(replacement)->frame.frame_id == 200);
    REQUIRE(accounting.finish(replacement)); REQUIRE(accounting.flush(replacement, output));
    CHECK(accounting.stats().begun == 5);
    CHECK(accounting.stats().finished == 5);
    CHECK(accounting.stats().flushed == 5);
}

TEST_CASE("Shadow CPU slot and same-key reuse reject old invocation tokens",
          "[almetal][shadow-cpu]")
{
    S::Accounting accounting;
    int key = 0, wrong_key = 0;
    const auto old = accounting.begin(true, &key, {1,D::ViewKind::main,-1});
    REQUIRE(old);
    accounting.find(old)->overlap_requested = true;
    accounting.find(old)->views[5].worker_encode = {77,41,true};
    CHECK_FALSE(accounting.find(&wrong_key, old));
    REQUIRE(accounting.finish(old));
    CHECK(accounting.token(&key) == 0);
    CHECK(accounting.begin(true, &key, {}) == 0); // Keep the unflushed record.
    CHECK_FALSE(accounting.finish(old, true)); // A second finish cannot relabel it.
    S::Record output;
    REQUIRE(accounting.flush(old, output));
    CHECK_FALSE(output.canceled);
    CHECK(output.overlap_requested);
    const auto current = accounting.begin(true, &key, {2,D::ViewKind::main,-1});
    REQUIRE(current); CHECK(current != old);
    CHECK_FALSE(accounting.find(old)); CHECK_FALSE(accounting.find(&key, old));
    CHECK_FALSE(accounting.finish(old)); CHECK_FALSE(accounting.flush(old, output));
    REQUIRE(accounting.find(current));
    CHECK(accounting.find(current)->frame.frame_id == 2);
    CHECK_FALSE(accounting.find(current)->overlap_requested);
    CHECK(accounting.find(current)->views[5].worker_encode.wall_ns == 0);
    CHECK_FALSE(accounting.find(current)->views[5].worker_encode.cpu_valid);
    CHECK_FALSE(accounting.find(S::Token{0}));
    CHECK_FALSE(accounting.finish(0)); CHECK_FALSE(accounting.flush(0, output));
}

TEST_CASE("Shadow CPU deferred work retains its original view and frame attribution",
          "[almetal][shadow-cpu]")
{
    S::Accounting accounting;
    int outer_key = 0, nested_key = 0;
    const auto outer = accounting.begin(true, &outer_key, {40,D::ViewKind::main,-1});
    const auto nested = accounting.begin(true, &nested_key, {41,D::ViewKind::ordinary_probe,2});
    REQUIRE(outer); REQUIRE(nested);
    auto* owner = accounting.find(outer); REQUIRE(owner);
    owner->views[0].flags = S::observed | S::worker;
    owner->views[0].logical_batches = 1300; owner->views[0].native_batches = 1100;
    owner->views[1].cull = {70,60,true}; // The owner has advanced to the next view.
    // The join uses the pending view's token/index, never the active view/frame.
    auto* previous = accounting.find(&outer_key, outer); REQUIRE(previous);
    previous->views[0].worker_encode = {900,800,true};
    previous->views[0].join_wait = {200,20,true};
    previous->views[0].owner_finalize = {40,30,true};
    previous->views[0].flags |= S::encoded | S::submitted;
    CHECK(owner->views[1].worker_encode.wall_ns == 0);
    CHECK_FALSE(owner->views[1].worker_encode.cpu_valid);
    CHECK(accounting.find(nested)->views[0].worker_encode.wall_ns == 0);
    owner->union_cull = {150,120,true}; owner->owner = {1200,700,true};
    accounting.find(nested)->canceled = true;
    REQUIRE(accounting.finish(outer));
    S::Record output;
    REQUIRE(accounting.flush(outer, output));
    CHECK(output.frame.frame_id == 40); CHECK(output.frame.view_kind == D::ViewKind::main);
    CHECK(output.views[0].worker_encode.wall_ns == 900);
    CHECK(output.views[0].worker_encode.cpu_ns == 800);
    CHECK(output.views[0].join_wait.cpu_ns == 20);
    CHECK(output.views[1].cull.wall_ns == 70);
    CHECK(output.union_cull.cpu_ns == 120); CHECK(output.owner.cpu_ns == 700);
    REQUIRE(accounting.find(nested));
    CHECK(accounting.find(nested)->frame.frame_id == 41);
    REQUIRE(accounting.finish(nested));
    REQUIRE(accounting.flush(nested, output));
    CHECK(output.canceled); // Finishing cannot erase an earlier cancellation.
}

TEST_CASE("Shadow CPU accounting preserves retained clear serial and canceled outcomes",
          "[almetal][shadow-cpu]")
{
    S::Accounting accounting;
    int key = 0;
    const auto token = accounting.begin(true, &key, {50,D::ViewKind::main,-1}); REQUIRE(token);
    auto* record = accounting.find(token); REQUIRE(record);
    record->views[0].flags = S::observed | S::retained;
    record->views[1].flags = S::observed | S::clear_only | S::serial | S::encoded | S::submitted;
    record->views[1].serial_encode = {21,0,false}; // Unknown CPU is not measured zero.
    record->views[2].flags = S::observed | S::serial | S::encoded;
    record->views[2].serial_encode = {30,0,true}; // Valid measured zero is distinct.
    record->views[2].overlap_denial = 6;
    record->views[3].flags = S::observed | S::worker | S::failed | S::canceled;
    REQUIRE(accounting.finish(token, true));
    S::Record output; REQUIRE(accounting.flush(token, output));
    CHECK(output.canceled);
    CHECK(output.views[0].flags == (S::observed | S::retained));
    CHECK(output.views[1].native_batches == 0); CHECK(output.views[1].logical_batches == 0);
    CHECK_FALSE(output.views[1].serial_encode.cpu_valid);
    CHECK(output.views[2].serial_encode.cpu_valid);
    CHECK(output.views[2].overlap_denial == 6);
    CHECK(output.views[3].flags == (S::observed | S::worker | S::failed | S::canceled));
    CHECK(output.views[4].flags == 0); CHECK(output.views[5].flags == 0);
    CHECK_FALSE(accounting.finish(token)); CHECK_FALSE(accounting.flush(token, output));
}

TEST_CASE("Shadow CPU view indices have exactly four sun and two projector slots",
          "[almetal][shadow-cpu]")
{
    for (std::uint32_t map = 0; map < 4; ++map)
        CHECK(S::viewIndex(true, map) == map);
    for (std::uint32_t map = 0; map < 2; ++map)
        CHECK(S::viewIndex(false, map) == 4 + map);
    CHECK_FALSE(S::viewIndex(true, 4)); CHECK_FALSE(S::viewIndex(false, 2));
    CHECK_FALSE(S::viewIndex(true, std::numeric_limits<std::uint32_t>::max()));
    CHECK_FALSE(S::viewIndex(false, std::numeric_limits<std::uint32_t>::max()));
}


TEST_CASE("Shadow CPU admission evidence retains per-view decision operands through deferred flush",
          "[almetal][shadow-cpu]")
{
    S::Accounting accounting;
    int key = 0;
    const auto token = accounting.begin(true, &key, {80, D::ViewKind::main, -1});
    REQUIRE(token);
    auto* record = accounting.find(token); REQUIRE(record);
    // A small view with both slots occupied declines before a task attempt.
    auto& small = record->views[3];
    small.flags = S::observed | S::serial;
    small.native_batches = 127; small.overlap_denial = 5;
    small.pending_at_admission = 2; small.free_slots_at_admission = 0;
    // A later attempted worker can instead decline after packet creation.
    auto& budget = record->views[4];
    budget.flags = S::observed | S::serial;
    budget.native_batches = 1300; budget.overlap_denial = 7;
    budget.pending_at_admission = 1; budget.free_slots_at_admission = 1;
    budget.task_decline = 2; budget.packet_bytes = 32u * 1024u * 1024u;
    // Recording more views never replaces the earlier view's operands.
    S::Record output;
    CHECK_FALSE(accounting.flush(token, output));
    REQUIRE(accounting.finish(token)); REQUIRE(accounting.flush(token, output));
    CHECK(output.frame.frame_id == 80);
    CHECK(output.views[3].native_batches == 127);
    CHECK(output.views[3].pending_at_admission == 2);
    CHECK(output.views[3].free_slots_at_admission == 0);
    CHECK(output.views[3].task_decline == std::numeric_limits<std::uint32_t>::max());
    CHECK(output.views[3].packet_bytes == 0);
    CHECK(output.views[4].overlap_denial == 7);
    CHECK(output.views[4].pending_at_admission == 1);
    CHECK(output.views[4].free_slots_at_admission == 1);
    CHECK(output.views[4].task_decline == 2);
    CHECK(output.views[4].packet_bytes == 32u * 1024u * 1024u);
    const auto next = accounting.begin(true, &key, {81, D::ViewKind::main, -1}); REQUIRE(next);
    auto* replacement = accounting.find(next); REQUIRE(replacement);
    CHECK(replacement->views[4].pending_at_admission == 0);
    CHECK(replacement->views[4].free_slots_at_admission == 0);
    CHECK(replacement->views[4].task_decline == std::numeric_limits<std::uint32_t>::max());
    CHECK(replacement->views[4].packet_bytes == 0);
}
