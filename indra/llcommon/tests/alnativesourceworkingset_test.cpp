/**
 * @file alnativesourceworkingset_test.cpp
 * Copyright (C) 2026, Alchemy Viewer Project
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#include "linden_common.h"
#include "alnativesourceworkingset.h"

#include <catch2/catch_test_macros.hpp>
#include <array>
#include <exception>
#include <functional>
#include <limits>
#include <vector>

namespace
{
struct Source
{
    std::shared_ptr<const void> geometry;
    std::shared_ptr<const void> image;
};
using State = ALNativePublication::State;
using Resource = ALNativeSourceWorkingSet::Resource;
using Charge = Resource::Charge;
struct OnWithdrawal final : ALNativePublication::Observer
{
    std::function<void()> action;
    std::exception_ptr error;
    bool called = false;
    void nativePublicationChanged(ALNativePublication::Phase phase) noexcept override
    {
        if (phase != ALNativePublication::Phase::withdrawn || called) return;
        called = true;
        try { action(); }
        catch (...) { error = std::current_exception(); }
    }
};
std::shared_ptr<const Source> publish(const std::shared_ptr<State>& state,
    const std::shared_ptr<const void>& geometry, const std::shared_ptr<const void>& image = {})
{
    auto source = std::make_shared<const Source>(Source{geometry, image});
    REQUIRE(state->publish(state->revision(), source));
    return source;
}

TEST_CASE("Authoritative image accounting keeps full capacity and independent packet lifetime",
          "[native-source-working-set][authoritative-image-accounting][publication-lifetime]")
{
    ALNativeSourceWorkingSet cache(4, 32, 2);
    ALNativePublication::Signal image_signal;
    auto a = std::make_shared<State>(), b = std::make_shared<State>();
    image_signal.observe(a); image_signal.observe(b);
    auto buffer = std::make_shared<int>(17), image = std::make_shared<int>(29);
    auto packet_a = publish(a, buffer, image), packet_b = publish(b, image);
    std::array<Resource, 2> mixed{{{buffer, 32}, {image, 200, Charge::authoritative_image}}};
    std::array<Resource, 1> images{{{image, 200, Charge::authoritative_image}}};
    REQUIRE(cache.retain(a, 1, a->publication(), mixed, 1));
    REQUIRE(cache.retain(b, 2, b->publication(), images, 1));
    CHECK(cache.entryCount() == 2);
    CHECK(cache.estimatedRetainedBytes() == 32);
    CHECK(cache.stats().referenced_estimated_bytes == 232);
    CHECK(cache.stats().unique_resources == 2);
    image_signal.willWrite();
    CHECK_FALSE(a->publication()); CHECK_FALSE(b->publication());
    CHECK_FALSE(cache.touch(a->identity(), 1, 1));
    CHECK_FALSE(cache.touch(b->identity(), 2, 1));
    CHECK(cache.estimatedRetainedBytes() == 0);
    CHECK(cache.stats().referenced_estimated_bytes == 0);
    std::weak_ptr<const void> weak_image = image, weak_buffer = buffer;
    mixed = {}; images = {};
    image.reset(); buffer.reset();
    CHECK(*static_cast<const int*>(packet_a->image.get()) == 29);
    CHECK(*static_cast<const int*>(packet_a->geometry.get()) == 17);
    packet_a.reset();
    CHECK(weak_buffer.expired()); CHECK_FALSE(weak_image.expired());
    packet_b.reset(); CHECK(weak_image.expired());
}

TEST_CASE("Full resource references win mixed duplicates and promotion demotes only after the last full lease",
          "[native-source-working-set][authoritative-image-accounting][residency-budget]")
{
    for (bool full_first : {false, true})
    {
        CAPTURE(full_first);
        ALNativeSourceWorkingSet cache(8, 100, 100);
        auto image = std::make_shared<int>(7);
        auto co = std::make_shared<State>(), full = std::make_shared<State>(), other_full = std::make_shared<State>();
        auto co_packet = publish(co, image), full_packet = publish(full, image);
        auto other_packet = publish(other_full, image);
        const Resource co_resource{image, 80, Charge::authoritative_image}, full_resource{image, 80};
        const std::array<Resource, 1> co_resources{{co_resource}}, full_resources{{full_resource}};
        const std::array<Resource, 3> duplicates{{full_first ? full_resource : co_resource,
            full_first ? co_resource : full_resource, full_resource}};
        REQUIRE(cache.retain(co, 1, co->publication(), co_resources, 1));
        CHECK(cache.estimatedRetainedBytes() == 0);
        CHECK(cache.stats().referenced_estimated_bytes == 80);
        REQUIRE(cache.retain(full, 2, full->publication(), duplicates, 1));
        REQUIRE(cache.retain(other_full, 3, other_full->publication(), full_resources, 1));
        CHECK(cache.estimatedRetainedBytes() == 80);
        REQUIRE(cache.erase(full->identity(), 2));
        CHECK(cache.estimatedRetainedBytes() == 80);
        REQUIRE(cache.erase(other_full->identity(), 3));
        CHECK(cache.estimatedRetainedBytes() == 0);
        CHECK(cache.stats().referenced_estimated_bytes == 80);
        CHECK(co->publication() == co_packet);
        cache.setByteBudget(64);
        REQUIRE(full->publish(full->revision(), full_packet));
        CHECK_FALSE(cache.retain(full, 4, full->publication(), duplicates, 1));
        CHECK(cache.entryCount() == 1); CHECK(co->publication() == co_packet);
        CHECK(cache.stats().referenced_estimated_bytes == 80);
        cache.setByteBudget(0); // Co-resident references do not require byte eviction.
        CHECK(cache.entryCount() == 1);
        REQUIRE(cache.erase(co->identity(), 1));
        CHECK(cache.stats().referenced_estimated_bytes == 0);
        CHECK(*static_cast<const int*>(other_packet->geometry.get()) == 7);
    }
}

TEST_CASE("Authoritative images retain count and age limits and reject capacity conflicts and unknown charges",
          "[native-source-working-set][authoritative-image-accounting][residency-budget]")
{
    ALNativeSourceWorkingSet cache(1, 0, 2);
    auto image = std::make_shared<int>(1);
    auto a = std::make_shared<State>(), b = std::make_shared<State>();
    auto pa = publish(a, image), pb = publish(b, image);
    const std::array<Resource, 1> resources{{{image, 200, Charge::authoritative_image}}};
    REQUIRE(cache.retain(a, 1, a->publication(), resources, 1));
    CHECK_FALSE(cache.retain(b, 2, b->publication(), resources, 1));
    CHECK(a->publication() == pa); CHECK(cache.stats().capacity_rejections[1] == 1);
    REQUIRE(b->publish(b->revision(), pb));
    REQUIRE(cache.retain(b, 3, b->publication(), resources, 2));
    CHECK_FALSE(a->publication()); CHECK(cache.stats().capacity_evictions == 1);
    cache.trim(5);
    CHECK_FALSE(b->publication()); CHECK(cache.stats().age_evictions == 1);
    CHECK(cache.stats().referenced_estimated_bytes == 0);

    ALNativeSourceWorkingSet conflicts(8, 1000, 100);
    auto resident = std::make_shared<State>(), incoming = std::make_shared<State>();
    auto resident_packet = publish(resident, image), packet = publish(incoming, image);
    REQUIRE(conflicts.retain(resident, 1, resident->publication(), resources, 1));
    const std::array<Resource, 2> duplicates{{{image, 200, Charge::authoritative_image}, {image, 201}}};
    CHECK_FALSE(conflicts.retain(incoming, 2, incoming->publication(), duplicates, 1));
    REQUIRE(incoming->publish(incoming->revision(), packet));
    const std::array<Resource, 1> mismatch{{{image, 201, Charge::authoritative_image}}};
    CHECK_FALSE(conflicts.retain(incoming, 3, incoming->publication(), mismatch, 1));
    REQUIRE(incoming->publish(incoming->revision(), packet));
    const std::array<Resource, 1> unknown{{{image, 200, static_cast<Charge>(255)}}};
    CHECK_FALSE(conflicts.retain(incoming, 4, incoming->publication(), unknown, 1));
    CHECK(conflicts.stats().resource_size_conflicts == 2);
    CHECK(conflicts.stats().invalid_resources == 1);
    CHECK(conflicts.stats().referenced_estimated_bytes == 200);
    CHECK(conflicts.estimatedRetainedBytes() == 0);
    CHECK(resident->publication() == resident_packet);
}

TEST_CASE("Uncharged native capacity overflow rejects before changing the retained union",
          "[native-source-working-set][authoritative-image-accounting][publication-edge]")
{
    constexpr auto maximum = std::numeric_limits<std::uint64_t>::max();
    for (bool split_across_entries : {false, true})
    {
        CAPTURE(split_across_entries);
        ALNativeSourceWorkingSet cache(8, 0, 100);
        auto a = std::make_shared<int>(1), b = std::make_shared<int>(2);
        auto resident = std::make_shared<State>(), incoming = std::make_shared<State>();
        auto first = publish(resident, a), reader = publish(incoming, b);
        const std::array<Resource, 1> large{{{a, maximum, Charge::authoritative_image}}};
        const std::array<Resource, 1> small{{{b, 1, Charge::authoritative_image}}};
        const std::array<Resource, 2> combined{{large[0], small[0]}};
        if (split_across_entries)
            REQUIRE(cache.retain(resident, 1, resident->publication(), large, 1));
        CHECK_FALSE(cache.retain(incoming, 2, incoming->publication(),
            split_across_entries ? std::span<const Resource>(small) : std::span<const Resource>(combined), 1));
        CHECK_FALSE(incoming->publication());
        CHECK(cache.entryCount() == (split_across_entries ? 1u : 0u));
        CHECK(cache.stats().referenced_estimated_bytes == (split_across_entries ? maximum : 0));
        CHECK(cache.estimatedRetainedBytes() == 0);
        CHECK(cache.stats().invalid_resources == 1); CHECK(cache.stats().capacity_evictions == 0);
        CHECK(*static_cast<const int*>(reader->geometry.get()) == 2);
        cache.clear(); CHECK(cache.stats().referenced_estimated_bytes == 0);
    }
}

TEST_CASE("Eviction callbacks can promote an already referenced image before outer admission",
          "[native-source-working-set][authoritative-image-accounting][publication-reentrancy]")
{
    ALNativeSourceWorkingSet cache(8, 100, 100);
    auto victim = std::make_shared<State>(), co = std::make_shared<State>();
    auto nested = std::make_shared<State>(), incoming = std::make_shared<State>();
    auto old = std::make_shared<int>(17), image = std::make_shared<int>(29);
    auto old_packet = publish(victim, old), co_packet = publish(co, image);
    auto nested_packet = publish(nested, image), incoming_packet = publish(incoming, image);
    const std::array<Resource, 1> old_resources{{{old, 50}}};
    const std::array<Resource, 1> co_resources{{{image, 80, Charge::authoritative_image}}};
    const std::array<Resource, 1> full_resources{{{image, 80}}};
    REQUIRE(cache.retain(victim, 1, victim->publication(), old_resources, 1));
    REQUIRE(cache.retain(co, 2, co->publication(), co_resources, 2));
    auto observer = std::make_shared<OnWithdrawal>();
    observer->action = [&] { REQUIRE(cache.retain(nested, 3, nested->publication(), full_resources, 2)); };
    victim->observe(observer);
    REQUIRE(cache.retain(incoming, 4, incoming->publication(), full_resources, 2));
    REQUIRE(observer->called); REQUIRE_FALSE(observer->error);
    CHECK(cache.estimatedRetainedBytes() == 80);
    CHECK(cache.stats().referenced_estimated_bytes == 80);
    CHECK(cache.entryCount() == 3); CHECK(cache.stats().capacity_evictions == 1);
    REQUIRE(cache.erase(nested->identity(), 3)); CHECK(cache.estimatedRetainedBytes() == 80);
    REQUIRE(cache.erase(incoming->identity(), 4)); CHECK(cache.estimatedRetainedBytes() == 0);
    CHECK(cache.stats().referenced_estimated_bytes == 80); CHECK(co->publication() == co_packet);
    CHECK(*static_cast<const int*>(old_packet->geometry.get()) == 17);
    CHECK(*static_cast<const int*>(incoming_packet->geometry.get()) == 29);
}

TEST_CASE("Reentrant image capacity growth cannot overflow the outer retained union",
          "[native-source-working-set][authoritative-image-accounting][publication-reentrancy]")
{
    constexpr auto maximum = std::numeric_limits<std::uint64_t>::max();
    ALNativeSourceWorkingSet cache(8, 2, 100);
    auto victim = std::make_shared<State>(), resident = std::make_shared<State>();
    auto nested = std::make_shared<State>(), incoming = std::make_shared<State>();
    auto a = std::make_shared<int>(1), b = std::make_shared<int>(2);
    auto c = std::make_shared<int>(3), d = std::make_shared<int>(4), e = std::make_shared<int>(5);
    auto pa = publish(victim, a), pb = publish(resident, b);
    auto pc = publish(nested, c), pd = publish(incoming, d, e);
    const std::array<Resource, 1> ra{{{a, 2}}}, rb{{{b, maximum - 10, Charge::authoritative_image}}};
    const std::array<Resource, 1> rc{{{c, 8, Charge::authoritative_image}}};
    const std::array<Resource, 2> rd{{{d, 2}, {e, 4, Charge::authoritative_image}}};
    REQUIRE(cache.retain(victim, 1, victim->publication(), ra, 1));
    REQUIRE(cache.retain(resident, 2, resident->publication(), rb, 2));
    auto observer = std::make_shared<OnWithdrawal>();
    observer->action = [&] { REQUIRE(cache.retain(nested, 3, nested->publication(), rc, 2)); };
    victim->observe(observer);
    CHECK_FALSE(cache.retain(incoming, 4, incoming->publication(), rd, 2));
    REQUIRE(observer->called); REQUIRE_FALSE(observer->error);
    CHECK_FALSE(victim->publication()); CHECK_FALSE(incoming->publication());
    CHECK(resident->publication() == pb); CHECK(nested->publication() == pc);
    CHECK(cache.entryCount() == 2); CHECK(cache.estimatedRetainedBytes() == 0);
    CHECK(cache.stats().referenced_estimated_bytes == maximum - 2);
    CHECK(cache.stats().invalid_resources == 1);
    CHECK(cache.stats().capacity_evictions_on_false == 1);
    CHECK(*static_cast<const int*>(pd->geometry.get()) == 4);
    CHECK(*static_cast<const int*>(pd->image.get()) == 5);
}
}

TEST_CASE("Native source residency releases producer leases before writes but preserves packets",
          "[native-source-working-set][publication-lifetime]")
{
    ALNativeSourceWorkingSet cache(8, 1024, 2);
    ALNativePublication::Signal geometry_signal;
    auto state = std::make_shared<State>();
    geometry_signal.observe(state);
    auto geometry = std::make_shared<int>(7);
    auto source = publish(state, geometry);
    const std::array<ALNativeSourceWorkingSet::Resource, 1> resources{{{geometry, 128}}};
    REQUIRE(cache.retain(state, 1, state->publication(), resources, 10));
    std::weak_ptr<const Source> weak_source(source);
    source.reset();
    REQUIRE_FALSE(weak_source.expired());
    auto packet = state->publication();
    geometry_signal.willWrite();
    CHECK(state->dirty());
    CHECK_FALSE(state->publication());
    CHECK_FALSE(weak_source.expired());
    CHECK(std::static_pointer_cast<const Source>(packet)->geometry.get() == geometry.get());
    packet.reset();
    // Residency metadata is weak: a stale entry never keeps a native source
    // alive and never creates a false reader in the backing-store COW test.
    CHECK(weak_source.expired());
    CHECK_FALSE(cache.touch(state->identity(), 1, 10));
    CHECK(cache.entryCount() == 0);
    CHECK(cache.estimatedRetainedBytes() == 0);
}

TEST_CASE("Native source residency counts shared allocations once and protects current-frame subsets",
          "[native-source-working-set][residency-budget]")
{
    ALNativeSourceWorkingSet cache(2, 200, 2);
    auto geometry = std::make_shared<int>(1);
    auto image = std::make_shared<int>(2);
    const std::array<ALNativeSourceWorkingSet::Resource, 3> resources{{
        {geometry, 100}, {image, 80}, {geometry, 100}}};
    auto a = std::make_shared<State>(), b = std::make_shared<State>(), c = std::make_shared<State>();
    auto packet_a = publish(a, geometry, image);
    auto packet_b = publish(b, geometry, image);
    REQUIRE(cache.retain(a, 1, a->publication(), resources, 10));
    REQUIRE(cache.retain(b, 2, b->publication(), resources, 10));
    CHECK(cache.estimatedRetainedBytes() == 180);
    auto packet_c = publish(c, geometry, image);
    CHECK_FALSE(cache.retain(c, 3, c->publication(), resources, 10));
    CHECK_FALSE(c->publication());
    CHECK(a->publication());
    CHECK(b->publication());
    CHECK(packet_c->geometry.get() == geometry.get());
    CHECK(cache.entryCount() == 2);
    // Next frame can evict a cold entry; there is still only one shared native
    // allocation estimate and the old packet remains independently valid.
    publish(c, geometry, image);
    REQUIRE(cache.retain(c, 4, c->publication(), resources, 11));
    CHECK_FALSE(a->publication());
    CHECK(packet_a->image.get() == image.get());
    CHECK(cache.estimatedRetainedBytes() == 180);
    CHECK(cache.entryCount() == 2);
}

TEST_CASE("Late old native packet retirement cannot evict its replacement source",
          "[native-source-working-set][publication-generation]")
{
    ALNativeSourceWorkingSet cache(8, 1024, 2);
    auto state = std::make_shared<State>();
    auto old_geometry = std::make_shared<int>(1);
    auto old_packet = publish(state, old_geometry);
    const std::array<ALNativeSourceWorkingSet::Resource, 1> old_resources{{{old_geometry, 100}}};
    REQUIRE(cache.retain(state, 100, state->publication(), old_resources, 1));
    state->invalidate();
    auto new_geometry = std::make_shared<int>(2);
    auto new_packet = publish(state, new_geometry);
    const std::array<ALNativeSourceWorkingSet::Resource, 1> new_resources{{{new_geometry, 200}}};
    REQUIRE(cache.retain(state, 101, state->publication(), new_resources, 2));
    CHECK_FALSE(cache.erase(state->identity(), 100));
    CHECK(state->publication().get() == new_packet.get());
    CHECK(cache.estimatedRetainedBytes() == 200);
    old_packet.reset();
    CHECK(cache.touch(state->identity(), 101, 2));
    CHECK(cache.erase(state->identity(), 101));
    CHECK_FALSE(state->publication());
    CHECK(new_packet->geometry.get() == new_geometry.get());
}

TEST_CASE("Native source byte-budget shrink and age eviction release only publisher ownership",
          "[native-source-working-set][residency-retirement]")
{
    ALNativeSourceWorkingSet cache(8, 1024, 2);
    auto a = std::make_shared<State>(), b = std::make_shared<State>();
    auto first = std::make_shared<int>(1), second = std::make_shared<int>(2);
    auto packet_a = publish(a, first), packet_b = publish(b, second);
    const std::array<ALNativeSourceWorkingSet::Resource, 1> ra{{{first, 100}}}, rb{{{second, 200}}};
    REQUIRE(cache.retain(a, 1, a->publication(), ra, 8));
    REQUIRE(cache.retain(b, 2, b->publication(), rb, 9));
    cache.setByteBudget(200);
    CHECK_FALSE(a->publication());
    CHECK(b->publication());
    CHECK(cache.estimatedRetainedBytes() == 200);
    cache.trim(12);
    CHECK_FALSE(b->publication());
    CHECK(cache.entryCount() == 0);
    CHECK(cache.estimatedRetainedBytes() == 0);
    CHECK(packet_a->geometry.get() == first.get());
    CHECK(packet_b->geometry.get() == second.get());
}

TEST_CASE("Native source identity follows allocation control blocks instead of reused addresses",
          "[native-source-working-set][publication-identity]")
{
    ALNativeSourceWorkingSet cache(8, 1024, 2);
    int reused_address = 0;
    auto allocation_a = std::shared_ptr<const void>(&reused_address, [](const void*) {});
    auto allocation_b = std::shared_ptr<const void>(&reused_address, [](const void*) {});
    REQUIRE(allocation_a.get() == allocation_b.get());
    auto a = std::make_shared<State>(), b = std::make_shared<State>();
    publish(a, allocation_a); publish(b, allocation_b);
    const std::array<ALNativeSourceWorkingSet::Resource, 1> ra{{{allocation_a, 100}}}, rb{{{allocation_b, 200}}};
    REQUIRE(cache.retain(a, 1, a->publication(), ra, 1));
    REQUIRE(cache.retain(b, 2, b->publication(), rb, 1));
    CHECK(cache.estimatedRetainedBytes() == 300);
    cache.clear();
    CHECK_FALSE(a->publication());
    CHECK_FALSE(b->publication());
    CHECK(cache.entryCount() == 0);
}

TEST_CASE("Stale native source admission cannot withdraw an already newer publisher",
          "[native-source-working-set][publication-edge]")
{
    ALNativeSourceWorkingSet cache;
    auto state = std::make_shared<State>();
    auto old_geometry = std::make_shared<int>(1), new_geometry = std::make_shared<int>(2);
    auto old_packet = publish(state, old_geometry);
    state->invalidate();
    auto current = publish(state, new_geometry);
    const std::array<ALNativeSourceWorkingSet::Resource, 1> current_resources{{{new_geometry, 200}}};
    const std::array<ALNativeSourceWorkingSet::Resource, 1> stale_resources{{{old_geometry, 100}}};
    REQUIRE(cache.retain(state, 101, state->publication(), current_resources, 2));
    CHECK_FALSE(cache.retain(state, 100, old_packet, stale_resources, 2));
    CHECK_FALSE(cache.retain(state, 100, current, current_resources, 2));
    CHECK_FALSE(cache.retain(state, 102, current, current_resources, 2));
    CHECK(state->publication().get() == current.get());
    CHECK_FALSE(state->dirty());
    CHECK(cache.estimatedRetainedBytes() == 200);
    REQUIRE(cache.erase(state->identity(), 101));
    auto uncached_current = publish(state, new_geometry);
    CHECK_FALSE(cache.retain(state, 100, old_packet, stale_resources, 2));
    CHECK(state->publication().get() == uncached_current.get());
    CHECK_FALSE(state->dirty());
    CHECK(cache.entryCount() == 0);
}

TEST_CASE("Conflicting duplicate native capacity is rejected before resource deduplication",
          "[native-source-working-set][publication-edge]")
{
    ALNativeSourceWorkingSet cache;
    auto state = std::make_shared<State>();
    auto geometry = std::make_shared<int>(1);
    auto packet = publish(state, geometry);
    const std::array<ALNativeSourceWorkingSet::Resource, 2> resources{{{geometry, 100}, {geometry, 200}}};
    CHECK_FALSE(cache.retain(state, 1, state->publication(), resources, 1));
    CHECK_FALSE(state->publication());
    CHECK(cache.entryCount() == 0);
    CHECK(cache.estimatedRetainedBytes() == 0);
    CHECK(packet->geometry.get() == geometry.get());
}

TEST_CASE("Native source admission cannot relabel a callback replacement during trim or pressure",
          "[native-source-working-set][publication-reentrancy]")
{
    for (bool age_trim : {false, true})
    {
        CAPTURE(age_trim);
        ALNativeSourceWorkingSet cache(2, 1024, age_trim ? 2 : 100);
        auto victim = std::make_shared<State>(), other = std::make_shared<State>(), incoming = std::make_shared<State>();
        auto a = std::make_shared<int>(1), b = std::make_shared<int>(2);
        auto old_geometry = std::make_shared<int>(3), new_geometry = std::make_shared<int>(4);
        auto victim_packet = publish(victim, a), other_packet = publish(other, b);
        const std::array<ALNativeSourceWorkingSet::Resource, 1> ra{{{a, 100}}}, rb{{{b, 120}}};
        const std::array<ALNativeSourceWorkingSet::Resource, 1> old_resources{{{old_geometry, 80}}}, new_resources{{{new_geometry, 320}}};
        REQUIRE(cache.retain(victim, 1, victim->publication(), ra, 1));
        REQUIRE(cache.retain(other, 2, other->publication(), rb, 1));
        auto old_packet = publish(incoming, old_geometry);
        std::shared_ptr<const Source> replacement;
        const std::uint32_t frame = age_trim ? 4 : 2;
        auto observer = std::make_shared<OnWithdrawal>();
        observer->action = [&]
        {
            replacement = publish(incoming, new_geometry);
            REQUIRE(cache.retain(incoming, 51, incoming->publication(), new_resources, frame));
        };
        victim->observe(observer);
        // Deliberately pass State's shared_ptr member by reference: replacement
        // must not turn the old caller resources/serial into a new admission.
        CHECK_FALSE(cache.retain(incoming, 50, incoming->publication(), old_resources, frame));
        REQUIRE(observer->called); REQUIRE_FALSE(observer->error);
        REQUIRE(replacement);
        CHECK(incoming->publication().get() == replacement.get());
        CHECK_FALSE(incoming->dirty());
        CHECK(cache.touch(incoming->identity(), 51, frame));
        CHECK_FALSE(cache.touch(incoming->identity(), 50, frame));
        CHECK_FALSE(cache.erase(incoming->identity(), 50));
        CHECK(cache.entryCount() == (age_trim ? 1 : 2));
        CHECK(cache.estimatedRetainedBytes() == (age_trim ? 320 : 440));
        if (!age_trim) CHECK(cache.touch(other->identity(), 2, frame));
        CHECK(old_packet->geometry.get() == old_geometry.get());
        CHECK(victim_packet->geometry.get() == a.get());
        CHECK(other_packet->geometry.get() == b.get());
        REQUIRE(cache.erase(incoming->identity(), 51));
        CHECK(cache.estimatedRetainedBytes() == (age_trim ? 0 : 120));
        CHECK(replacement->geometry.get() == new_geometry.get());
    }
}

TEST_CASE("Native source eviction callbacks can invalidate an incoming publication without admitting it",
          "[native-source-working-set][publication-reentrancy]")
{
    ALNativeSourceWorkingSet cache(1, 1024, 100);
    auto victim = std::make_shared<State>(), incoming = std::make_shared<State>();
    auto a = std::make_shared<int>(1), b = std::make_shared<int>(2);
    publish(victim, a); auto reader = publish(incoming, b);
    const std::array<ALNativeSourceWorkingSet::Resource, 1> ra{{{a, 100}}}, rb{{{b, 200}}};
    REQUIRE(cache.retain(victim, 1, victim->publication(), ra, 1));
    auto observer = std::make_shared<OnWithdrawal>();
    observer->action = [&] { incoming->invalidate(); };
    victim->observe(observer);
    CHECK_FALSE(cache.retain(incoming, 2, incoming->publication(), rb, 2));
    REQUIRE(observer->called); REQUIRE_FALSE(observer->error);
    CHECK(incoming->dirty()); CHECK_FALSE(incoming->publication());
    CHECK(cache.entryCount() == 0); CHECK(cache.estimatedRetainedBytes() == 0);
    CHECK_FALSE(cache.touch(incoming->identity(), 2, 2));
    CHECK(reader->geometry.get() == b.get());
}

TEST_CASE("A callback that already retained the exact native request is acknowledged once",
          "[native-source-working-set][publication-reentrancy]")
{
    ALNativeSourceWorkingSet cache(1, 1024, 100);
    auto victim = std::make_shared<State>(), incoming = std::make_shared<State>();
    auto a = std::make_shared<int>(1), b = std::make_shared<int>(2);
    publish(victim, a); auto reader = publish(incoming, b);
    const std::array<ALNativeSourceWorkingSet::Resource, 1> ra{{{a, 100}}}, rb{{{b, 200}}};
    REQUIRE(cache.retain(victim, 1, victim->publication(), ra, 1));
    auto observer = std::make_shared<OnWithdrawal>();
    observer->action = [&] { REQUIRE(cache.retain(incoming, 2, incoming->publication(), rb, 2)); };
    victim->observe(observer);
    REQUIRE(cache.retain(incoming, 2, incoming->publication(), rb, 2));
    REQUIRE(observer->called); REQUIRE_FALSE(observer->error);
    CHECK(incoming->publication().get() == reader.get());
    CHECK_FALSE(incoming->dirty());
    CHECK(cache.entryCount() == 1); CHECK(cache.estimatedRetainedBytes() == 200);
    const auto census = cache.stats();
    CHECK(census.retain_calls == 3); CHECK(census.retain_successes == 3);
    CHECK(census.retain_failures == 0); CHECK(census.retain_exceptions == 0);
    CHECK(census.new_retains == 2); // Nested insertion, outer acknowledgement.
    CHECK(census.capacity_events[1] == 1); CHECK(census.capacity_rejections[1] == 0);
    CHECK(census.capacity_evictions == 1); CHECK(census.age_evictions == 0);
    CHECK(census.touch_calls == 1); CHECK(census.touch_hits == 1); // Outer resume().
    CHECK(cache.touch(incoming->identity(), 2, 2));
    REQUIRE(cache.erase(incoming->identity(), 2));
    CHECK(cache.entryCount() == 0); CHECK(cache.estimatedRetainedBytes() == 0);
}

TEST_CASE("Native source clear preserves a newer tuple admitted by an eviction observer",
          "[native-source-working-set][publication-reentrancy]")
{
    ALNativeSourceWorkingSet cache(4, 1024, 100);
    auto a = std::make_shared<State>(), b = std::make_shared<State>();
    auto ga = std::make_shared<int>(1), gb = std::make_shared<int>(2), fresh = std::make_shared<int>(3);
    auto reader_a = publish(a, ga), reader_b = publish(b, gb);
    const std::array<ALNativeSourceWorkingSet::Resource, 1> ra{{{ga, 100}}}, rb{{{gb, 120}}}, rc{{{fresh, 320}}};
    REQUIRE(cache.retain(a, 1, a->publication(), ra, 1));
    REQUIRE(cache.retain(b, 2, b->publication(), rb, 1));
    std::shared_ptr<const Source> replacement;
    auto observer = std::make_shared<OnWithdrawal>();
    observer->action = [&]
    {
        replacement = publish(b, fresh);
        REQUIRE(cache.retain(b, 3, b->publication(), rc, 2));
    };
    a->observe(observer);
    cache.clear();
    REQUIRE(observer->called); REQUIRE_FALSE(observer->error);
    CHECK_FALSE(a->publication());
    REQUIRE(replacement); CHECK(b->publication().get() == replacement.get());
    CHECK_FALSE(b->dirty());
    CHECK(cache.entryCount() == 1); CHECK(cache.estimatedRetainedBytes() == 320);
    CHECK(cache.touch(b->identity(), 3, 2));
    CHECK_FALSE(cache.erase(b->identity(), 2));
    CHECK(reader_a->geometry.get() == ga.get()); CHECK(reader_b->geometry.get() == gb.get());
    cache.clear();
    CHECK_FALSE(b->publication());
    CHECK(cache.entryCount() == 0); CHECK(cache.estimatedRetainedBytes() == 0);
}

TEST_CASE("Native source diagnostics distinguish entry byte and combined pressure without changing admission",
          "[native-source-working-set][residency-diagnostics]")
{
    for (unsigned mask : {1u, 2u, 3u})
    {
        CAPTURE(mask);
        const std::size_t entry_limit = mask & 1 ? 1 : 4;
        const std::uint64_t byte_limit = mask & 2 ? 150 : 1024;
        ALNativeSourceWorkingSet cache(entry_limit, byte_limit, 100);
        auto a = std::make_shared<State>(), b = std::make_shared<State>();
        auto ga = std::make_shared<int>(1), gb = std::make_shared<int>(2);
        const std::array<ALNativeSourceWorkingSet::Resource, 1> ra{{{ga, 100}}}, rb{{{gb, 100}}};
        auto reader_a = publish(a, ga), reader_b = publish(b, gb);
        REQUIRE(cache.retain(a, 1, a->publication(), ra, 10));
        CHECK_FALSE(cache.retain(b, 2, b->publication(), rb, 10));
        CHECK(a->publication().get() == reader_a.get()); CHECK_FALSE(b->publication());
        auto census = cache.stats();
        CHECK(census.max_entries == entry_limit); CHECK(census.max_bytes == byte_limit); CHECK(census.max_age == 100);
        CHECK(census.entries == 1); CHECK(census.unique_resources == 1); CHECK(census.estimated_bytes == 100);
        CHECK(census.capacity_events[mask] == 1); CHECK(census.capacity_rejections[mask] == 1);
        CHECK(census.capacity_evictions == 0);
        reader_b = publish(b, gb);
        REQUIRE(cache.retain(b, 3, b->publication(), rb, 11));
        CHECK_FALSE(a->publication()); CHECK(b->publication().get() == reader_b.get());
        REQUIRE(cache.retain(b, 3, b->publication(), rb, 11)); // Existing exact entry, not another insertion.
        census = cache.stats();
        CHECK(census.retain_calls == 4); CHECK(census.retain_successes == 3); CHECK(census.retain_failures == 1);
        CHECK(census.retain_exceptions == 0); CHECK(census.new_retains == 2);
        CHECK(census.capacity_events[mask] == 2); CHECK(census.capacity_rejections[mask] == 1);
        for (unsigned other = 0; other < 4; ++other) if (other != mask)
        { CHECK(census.capacity_events[other] == 0); CHECK(census.capacity_rejections[other] == 0); }
        CHECK(census.capacity_evictions == 1); CHECK(census.age_evictions == 0); CHECK(census.budget_shrink_evictions == 0);
        CHECK(census.touch_calls == 1); CHECK(census.touch_hits == 1);
        CHECK(census.entries == 1); CHECK(census.unique_resources == 1); CHECK(census.estimated_bytes == 100);
        CHECK(reader_a->geometry.get() == ga.get()); // The diagnostic does not withdraw actual readers.
        cache.clear();
        const auto cleared = cache.stats();
        CHECK(cleared.entries == 0); CHECK(cleared.unique_resources == 0); CHECK(cleared.estimated_bytes == 0);
        CHECK(cleared.retain_calls == census.retain_calls); CHECK(cleared.new_retains == census.new_retains);
    }
}

TEST_CASE("Native source diagnostic oversize and resource conflicts preserve exact owners",
          "[native-source-working-set][residency-diagnostics]")
{
    ALNativeSourceWorkingSet cache(4, 100, 2);
    auto a = std::make_shared<State>(), b = std::make_shared<State>();
    auto ga = std::make_shared<int>(1), gb = std::make_shared<int>(2);
    const std::array<ALNativeSourceWorkingSet::Resource, 2> sum{{{ga, 60}, {gb, 60}}}, conflict{{{ga, 40}, {ga, 50}}};
    const std::array<ALNativeSourceWorkingSet::Resource, 1> large{{{ga, 101}}}, empty{{{nullptr, 1}}}, valid{{{ga, 40}}}, wrong{{{ga, 50}}};
    auto reader = publish(a, ga, gb);
    CHECK_FALSE(cache.retain(a, 1, a->publication(), sum, 1));
    CHECK_FALSE(a->publication()); CHECK(reader->image.get() == gb.get());
    publish(a, ga); CHECK_FALSE(cache.retain(a, 2, a->publication(), large, 1));
    publish(a, ga); CHECK_FALSE(cache.retain(a, 3, a->publication(), conflict, 1));
    publish(a, ga); CHECK_FALSE(cache.retain(a, 4, a->publication(), empty, 1));
    auto current = publish(a, ga); REQUIRE(cache.retain(a, 5, a->publication(), valid, 1));
    publish(b, ga); CHECK_FALSE(cache.retain(b, 6, b->publication(), wrong, 1));
    CHECK(a->publication().get() == current.get()); CHECK_FALSE(b->publication());
    const auto census = cache.stats();
    CHECK(census.retain_calls == 6); CHECK(census.retain_successes == 1); CHECK(census.retain_failures == 5);
    CHECK(census.new_retains == 1); CHECK(census.oversized_sources == 2); CHECK(census.oversized_resources == 1);
    CHECK(census.resource_size_conflicts == 2); CHECK(census.invalid_resources == 1);
    CHECK((census.capacity_events == std::array<std::uint64_t, 4>{}));
    CHECK(census.entries == 1); CHECK(census.estimated_bytes == 40); CHECK(census.unique_resources == 1);
    ALNativeSourceWorkingSet disabled(0, 100, 2);
    auto unpublished = publish(b, ga);
    CHECK_FALSE(disabled.retain(b, 7, b->publication(), valid, 1));
    CHECK_FALSE(b->publication()); CHECK(unpublished->geometry.get() == ga.get());
    CHECK(disabled.stats().entry_disabled_rejections == 1);
    CHECK((disabled.stats().capacity_events == std::array<std::uint64_t, 4>{}));
}

TEST_CASE("Native source diagnostics separate age shrink and touch mismatch events",
          "[native-source-working-set][residency-diagnostics]")
{
    ALNativeSourceWorkingSet cache(4, 1024, 2);
    auto a = std::make_shared<State>(), b = std::make_shared<State>();
    auto ga = std::make_shared<int>(1), gb = std::make_shared<int>(2);
    const std::array<ALNativeSourceWorkingSet::Resource, 1> ra{{{ga, 100}}}, rb{{{gb, 200}}};
    auto reader_a = publish(a, ga), reader_b = publish(b, gb);
    REQUIRE(cache.retain(a, 1, a->publication(), ra, 1));
    REQUIRE(cache.retain(b, 2, b->publication(), rb, 4)); // retain's age loop removes a.
    CHECK_FALSE(a->publication()); CHECK(cache.stats().age_evictions == 1);
    CHECK_FALSE(cache.touch(0, 1, 4));
    CHECK_FALSE(cache.touch(b->identity(), 1, 4));
    auto replacement = publish(b, gb); // Same producer revision, new exact publication owner.
    CHECK_FALSE(cache.touch(b->identity(), 2, 4));
    CHECK(b->publication().get() == replacement.get()); CHECK_FALSE(b->dirty());
    CHECK(cache.entryCount() == 0); CHECK(cache.estimatedRetainedBytes() == 0);
    REQUIRE(cache.retain(b, 3, b->publication(), rb, 5));
    REQUIRE(cache.touch(b->identity(), 3, 6));
    cache.trim(8); REQUIRE(b->publication()); // Age exactly two remains admitted.
    cache.trim(9); CHECK_FALSE(b->publication()); // trim's age loop removes b.
    publish(a, ga); REQUIRE(cache.retain(a, 4, a->publication(), ra, 10));
    cache.setByteBudget(50); CHECK_FALSE(a->publication());
    const auto census = cache.stats();
    CHECK(census.max_bytes == 50); CHECK(census.entries == 0); CHECK(census.unique_resources == 0);
    CHECK(census.estimated_bytes == 0); CHECK(census.age_evictions == 2); CHECK(census.capacity_evictions == 0);
    CHECK(census.budget_shrink_evictions == 1); CHECK(census.oversized_sources == 0);
    CHECK(census.touch_calls == 4); CHECK(census.touch_hits == 1);
    CHECK(census.touch_missing_identity == 1); CHECK(census.touch_serial_mismatch == 1); CHECK(census.touch_publication_mismatch == 1);
    CHECK(census.retain_calls == 4); CHECK(census.retain_successes == 4); CHECK(census.new_retains == 4);
    CHECK((census.capacity_events == std::array<std::uint64_t, 4>{}));
    CHECK(reader_a->geometry.get() == ga.get()); CHECK(reader_b->geometry.get() == gb.get());
}

TEST_CASE("Native source large unions preserve duplicate accounting pressure recovery and packet lifetime",
          "[native-source-working-set][residency-budget][publication-lifetime]")
{
    using Resource = ALNativeSourceWorkingSet::Resource;
    for (const std::size_t count : {16u, 17u, 64u, 256u})
    {
        CAPTURE(count);
        ALNativeSourceWorkingSet cache(3, count * 4, 100);
        auto victim = std::make_shared<State>(), incoming = std::make_shared<State>();
        auto shared = std::make_shared<State>(), invalid = std::make_shared<State>();
        auto victim_geometry = std::make_shared<int>(-1);
        const std::array<Resource, 1> victim_resources{{{victim_geometry, 1}}};
        auto victim_packet = publish(victim, victim_geometry);
        REQUIRE(cache.retain(victim, 1, victim->publication(), victim_resources, 10));
        std::vector<Resource> resources;
        for (std::size_t at = 0; at < count; ++at)
            resources.push_back({std::make_shared<int>(static_cast<int>(at)), 4});
        // Duplicates contribute neither bytes nor another reference within
        // one source, including large unions and reversed input order.
        for (std::size_t at = 0; at < count; ++at) resources.push_back(resources[count - at - 1]);
        auto packet = std::make_shared<const std::vector<Resource>>(resources);
        REQUIRE(incoming->publish(incoming->revision(), packet));
        REQUIRE_FALSE(cache.retain(incoming, 2, incoming->publication(), resources, 10));
        CHECK_FALSE(incoming->publication());
        CHECK(cache.entryCount() == 1); CHECK(cache.estimatedRetainedBytes() == 1);
        CHECK(cache.stats().capacity_rejections[2] == 1);
        CHECK(cache.stats().capacity_evictions == 0);
        CHECK(packet->front().allocation.get() == resources.front().allocation.get());
        REQUIRE(incoming->publish(incoming->revision(), packet));
        REQUIRE(cache.retain(incoming, 3, incoming->publication(), resources, 11));
        CHECK_FALSE(victim->publication()); CHECK(cache.stats().capacity_evictions == 1);
        CHECK(cache.estimatedRetainedBytes() == count * 4);
        CHECK(cache.stats().unique_resources == count);
        auto shared_packet = std::make_shared<const std::vector<Resource>>(resources);
        REQUIRE(shared->publish(shared->revision(), shared_packet));
        REQUIRE(cache.retain(shared, 4, shared->publication(), resources, 11));
        CHECK(cache.entryCount() == 2); CHECK(cache.estimatedRetainedBytes() == count * 4);
        CHECK(cache.stats().unique_resources == count);
        auto conflicting = resources;
        conflicting.push_back({resources.front().allocation, 5});
        auto invalid_packet = std::make_shared<const std::vector<Resource>>(conflicting);
        REQUIRE(invalid->publish(invalid->revision(), invalid_packet));
        CHECK_FALSE(cache.retain(invalid, 5, invalid->publication(), conflicting, 11));
        CHECK_FALSE(invalid->publication()); CHECK(cache.stats().resource_size_conflicts == 1);
        CHECK(cache.entryCount() == 2); CHECK(cache.estimatedRetainedBytes() == count * 4);
        std::weak_ptr<const void> allocation = resources.front().allocation;
        cache.clear();
        CHECK_FALSE(incoming->publication()); CHECK_FALSE(shared->publication());
        CHECK(cache.entryCount() == 0); CHECK(cache.estimatedRetainedBytes() == 0);
        CHECK_FALSE(allocation.expired()); // Independent packets still read it.
        resources.clear(); conflicting.clear();
        packet.reset(); shared_packet.reset(); invalid_packet.reset();
        CHECK(allocation.expired()); // No staging or ledger owner survives.
    }
}

TEST_CASE("Native source admission freezes large input unions before eviction callbacks",
          "[native-source-working-set][publication-reentrancy]")
{
    using Resource = ALNativeSourceWorkingSet::Resource;
    for (const std::size_t count : {16u, 17u, 64u, 256u})
    {
        CAPTURE(count);
        ALNativeSourceWorkingSet cache(1, count * 4 + 1, 100);
        auto victim = std::make_shared<State>(), incoming = std::make_shared<State>();
        auto geometry = std::make_shared<int>(-1);
        const std::array<Resource, 1> victim_resources{{{geometry, 1}}};
        auto victim_packet = publish(victim, geometry);
        REQUIRE(cache.retain(victim, 1, victim->publication(), victim_resources, 1));
        std::vector<Resource> resources;
        for (std::size_t at = 0; at < count; ++at)
            resources.push_back({std::make_shared<int>(static_cast<int>(at)), 4});
        const auto packet = std::make_shared<const std::vector<Resource>>(resources);
        REQUIRE(incoming->publish(incoming->revision(), packet));
        auto observer = std::make_shared<OnWithdrawal>();
        observer->action = [&]
        {
            // Retain must use its frozen identities after this caller-owned
            // span ceases to exist. The packet separately owns the originals.
            std::vector<Resource>().swap(resources);
            cache.setByteBudget(count * 4);
        };
        victim->observe(observer);
        REQUIRE(cache.retain(incoming, 2, incoming->publication(), resources, 2));
        REQUIRE(observer->called); REQUIRE_FALSE(observer->error);
        CHECK(resources.empty()); CHECK(incoming->publication().get() == packet.get());
        CHECK(cache.entryCount() == 1); CHECK(cache.stats().unique_resources == count);
        CHECK(cache.estimatedRetainedBytes() == count * 4);
        REQUIRE(cache.touch(incoming->identity(), 2, 2));
        CHECK(cache.stats().capacity_evictions == 1);
        cache.clear(); CHECK_FALSE(incoming->publication());
        CHECK(packet->size() == count);
        CHECK(*static_cast<const int*>(packet->back().allocation.get()) == static_cast<int>(count - 1));
    }
}

TEST_CASE("Native source removal attribution preserves rejected and viable resource unions",
          "[native-source-working-set][residency-budget][capacity-attribution]")
{
    using Resource = ALNativeSourceWorkingSet::Resource;
    for (unsigned scenario : {0u, 1u, 2u})
    {
        CAPTURE(scenario);
        ALNativeSourceWorkingSet cache(8, 100, 100);
        auto old = std::make_shared<State>(), protected_source = std::make_shared<State>();
        auto incoming = std::make_shared<State>();
        auto a = std::make_shared<int>(1), b = std::make_shared<int>(2);
        auto shared = std::make_shared<int>(3), fresh = std::make_shared<int>(4);
        const bool shared_old = scenario == 1;
        const bool viable = scenario == 2;
        auto old_packet = publish(old, a, shared_old ? shared : nullptr);
        auto protected_packet = publish(protected_source, b, shared_old ? shared : nullptr);
        auto incoming_packet = publish(incoming, fresh, viable ? b : nullptr);
        std::vector<Resource> old_resources{{a, 20}};
        std::vector<Resource> protected_resources{{b, shared_old ? 30u : 70u}};
        if (shared_old)
        {
            old_resources.push_back({shared, 30});
            protected_resources.push_back({shared, 30});
        }
        std::vector<Resource> incoming_resources{{fresh, viable ? 20u : shared_old ? 50u : 40u}};
        if (viable) incoming_resources.push_back({b, 70});
        REQUIRE(cache.retain(old, 1, old->publication(), old_resources, 1));
        REQUIRE(cache.retain(protected_source, 2, protected_source->publication(), protected_resources, 2));
        CHECK(cache.retain(incoming, 3, incoming->publication(), incoming_resources, 2) == viable);
        CHECK_FALSE(old->publication()); CHECK(protected_source->publication());
        CHECK(bool(incoming->publication()) == viable);
        CHECK(cache.entryCount() == (viable ? 2u : 1u));
        CHECK(cache.estimatedRetainedBytes() == (viable ? 90u : shared_old ? 60u : 70u));
        CHECK(old_packet->geometry == a); CHECK(protected_packet->geometry == b);
        CHECK(incoming_packet->geometry == fresh);
        const auto census = cache.stats();
        CHECK(census.capacity_evictions == 1);
        CHECK(census.capacity_evictions_on_success == (viable ? 1u : 0u));
        CHECK(census.capacity_evictions_on_false == (viable ? 0u : 1u));
        CHECK(census.capacity_evictions_on_exception == 0);
        CHECK(census.false_retains_with_capacity_evictions == (viable ? 0u : 1u));
        CHECK(census.capacity_rejections[2] == (viable ? 0u : 1u));
        CHECK(census.capacity_evictions == census.capacity_evictions_on_success +
              census.capacity_evictions_on_false + census.capacity_evictions_on_exception);
        CHECK(census.retain_calls == 3);
        CHECK(census.retain_successes == (viable ? 3u : 2u));
        CHECK(census.retain_failures == (viable ? 0u : 1u));
        CHECK(census.retain_exceptions == 0);
        const auto before_clear = census;
        cache.clear();
        CHECK(cache.stats().capacity_evictions_on_success == before_clear.capacity_evictions_on_success);
        CHECK(cache.stats().capacity_evictions_on_false == before_clear.capacity_evictions_on_false);
        CHECK(cache.stats().false_retains_with_capacity_evictions == before_clear.false_retains_with_capacity_evictions);
    }
}

TEST_CASE("Native source callback rescue is attributed to the successful outer request",
          "[native-source-working-set][publication-reentrancy][capacity-attribution]")
{
    using Resource = ALNativeSourceWorkingSet::Resource;
    ALNativeSourceWorkingSet cache(8, 100, 100);
    auto old = std::make_shared<State>(), protected_source = std::make_shared<State>();
    auto incoming = std::make_shared<State>();
    auto a = std::make_shared<int>(1), b = std::make_shared<int>(2), fresh = std::make_shared<int>(3);
    auto old_packet = publish(old, a), protected_packet = publish(protected_source, b);
    auto incoming_packet = publish(incoming, fresh);
    const std::array<Resource, 1> ra{{{a, 20}}}, rb{{{b, 70}}}, rc{{{fresh, 40}}};
    REQUIRE(cache.retain(old, 1, old->publication(), ra, 1));
    REQUIRE(cache.retain(protected_source, 2, protected_source->publication(), rb, 2));
    auto observer = std::make_shared<OnWithdrawal>();
    observer->action = [&] { REQUIRE(cache.erase(protected_source->identity(), 2)); };
    old->observe(observer);
    REQUIRE(cache.retain(incoming, 3, incoming->publication(), rc, 2));
    REQUIRE(observer->called); REQUIRE_FALSE(observer->error);
    CHECK_FALSE(old->publication()); CHECK_FALSE(protected_source->publication());
    CHECK(incoming->publication() == incoming_packet);
    CHECK(cache.entryCount() == 1); CHECK(cache.estimatedRetainedBytes() == 40);
    CHECK(old_packet->geometry == a); CHECK(protected_packet->geometry == b);
    const auto census = cache.stats();
    CHECK(census.capacity_evictions == 1); // The callback's explicit erase is not a capacity victim.
    CHECK(census.capacity_evictions_on_success == 1);
    CHECK(census.capacity_evictions_on_false == 0); CHECK(census.capacity_evictions_on_exception == 0);
    CHECK(census.false_retains_with_capacity_evictions == 0); CHECK(census.capacity_rejections[2] == 0);
    CHECK(census.retain_calls == 3); CHECK(census.retain_successes == 3); CHECK(census.retain_failures == 0);
}

TEST_CASE("Native source nested admissions attribute only their own capacity removals",
          "[native-source-working-set][publication-reentrancy][capacity-attribution]")
{
    using Resource = ALNativeSourceWorkingSet::Resource;
    ALNativeSourceWorkingSet cache(8, 100, 100);
    auto first = std::make_shared<State>(), second = std::make_shared<State>();
    auto protected_source = std::make_shared<State>(), outer = std::make_shared<State>(), nested = std::make_shared<State>();
    auto a = std::make_shared<int>(1), b = std::make_shared<int>(2), c = std::make_shared<int>(3);
    auto d = std::make_shared<int>(4), e = std::make_shared<int>(5);
    auto first_packet = publish(first, a), second_packet = publish(second, b);
    auto protected_packet = publish(protected_source, c);
    auto outer_packet = publish(outer, d), nested_packet = publish(nested, e);
    const std::array<Resource, 1> ra{{{a, 20}}}, rb{{{b, 20}}}, rc{{{c, 50}}}, rd{{{d, 40}}}, re{{{e, 40}}};
    REQUIRE(cache.retain(first, 1, first->publication(), ra, 1));
    REQUIRE(cache.retain(second, 2, second->publication(), rb, 1));
    REQUIRE(cache.retain(protected_source, 3, protected_source->publication(), rc, 2));
    auto observer = std::make_shared<OnWithdrawal>();
    observer->action = [&] { REQUIRE(cache.retain(nested, 5, nested->publication(), re, 2)); };
    first->observe(observer);
    CHECK_FALSE(cache.retain(outer, 4, outer->publication(), rd, 2));
    REQUIRE(observer->called); REQUIRE_FALSE(observer->error);
    CHECK_FALSE(first->publication()); CHECK_FALSE(second->publication()); CHECK_FALSE(outer->publication());
    CHECK(protected_source->publication() == protected_packet); CHECK(nested->publication() == nested_packet);
    CHECK(cache.entryCount() == 2); CHECK(cache.estimatedRetainedBytes() == 90);
    CHECK(first_packet->geometry == a); CHECK(second_packet->geometry == b); CHECK(outer_packet->geometry == d);
    const auto census = cache.stats();
    CHECK(census.retain_calls == 5); CHECK(census.retain_successes == 4); CHECK(census.retain_failures == 1);
    CHECK(census.retain_exceptions == 0); CHECK(census.capacity_evictions == 2);
    CHECK(census.capacity_evictions_on_success == 1); // Nested removes only second.
    CHECK(census.capacity_evictions_on_false == 1); // Outer removes only first.
    CHECK(census.capacity_evictions_on_exception == 0);
    CHECK(census.false_retains_with_capacity_evictions == 1);
    CHECK(census.capacity_evictions == census.capacity_evictions_on_success +
          census.capacity_evictions_on_false + census.capacity_evictions_on_exception);
}

TEST_CASE("Native source touch follows publication control blocks across alias pointer changes",
          "[native-source-working-set][publication-lifetime][publication-identity]")
{
    ALNativeSourceWorkingSet cache(4, 1024, 100);
    auto state = std::make_shared<State>();
    auto storage = std::make_shared<std::array<int, 2>>(std::array<int, 2>{17, 29});
    const std::shared_ptr<const void> first(storage, &(*storage)[0]);
    const std::shared_ptr<const void> second(storage, &(*storage)[1]);
    const std::array<Resource, 1> resources{{{storage, sizeof(*storage)}}};
    REQUIRE(first.get() != second.get());
    REQUIRE(state->publish(state->revision(), first));
    REQUIRE(cache.retain(state, 1, state->publication(), resources, 1));
    REQUIRE(state->publish(state->revision(), second));
    CHECK(cache.touch(state->identity(), 1, 2));
    CHECK(cache.retain(state, 1, state->publication(), resources, 2));
    CHECK(cache.entryCount() == 1);
    CHECK(cache.estimatedRetainedBytes() == sizeof(*storage));

    // The address stays the same while ownership changes. Stale ledger
    // removal must not evict this independently installed replacement.
    const std::shared_ptr<const void> replacement(second.get(), [](const void*) {});
    REQUIRE(replacement.get() == second.get());
    REQUIRE(state->publish(state->revision(), replacement));
    CHECK_FALSE(cache.touch(state->identity(), 1, 3));
    CHECK(state->publication().get() == replacement.get());
    CHECK_FALSE(state->dirty());
    CHECK(cache.entryCount() == 0);
    CHECK(cache.estimatedRetainedBytes() == 0);
}

TEST_CASE("Native source eviction callbacks may grow identity lookup without changing LRU",
          "[native-source-working-set][publication-reentrancy][residency-budget]")
{
    ALNativeSourceWorkingSet cache(2048, 1, 100);
    auto victim = std::make_shared<State>(), incoming = std::make_shared<State>();
    auto old_geometry = std::make_shared<int>(17), new_geometry = std::make_shared<int>(29);
    const std::array<Resource, 1> old_resources{{{old_geometry, 1}}}, new_resources{{{new_geometry, 1}}};
    const auto victim_packet = publish(victim, old_geometry);
    const auto incoming_packet = publish(incoming, new_geometry);
    REQUIRE(cache.retain(victim, 1, victim->publication(), old_resources, 1));
    constexpr std::size_t count = 1024;
    std::vector<std::shared_ptr<State>> states;
    std::vector<std::shared_ptr<const Source>> readers;
    auto observer = std::make_shared<OnWithdrawal>();
    observer->action = [&]
    {
        cache.setByteBudget(4096);
        for (std::size_t i = 0; i < count; ++i)
        {
            auto nested = std::make_shared<State>();
            readers.push_back(publish(nested, old_geometry));
            REQUIRE(cache.retain(nested, 100 + i, nested->publication(), old_resources, 2));
            states.push_back(std::move(nested));
        }
    };
    victim->observe(observer);
    // This first needs an eviction. Its callback forces several identity-table
    // growths before the outer admission resumes and inserts its own entry.
    REQUIRE(cache.retain(incoming, 2, incoming->publication(), new_resources, 2));
    REQUIRE(observer->called); REQUIRE_FALSE(observer->error);
    REQUIRE(states.size() == count);
    CHECK(cache.entryCount() == count + 1);
    CHECK(cache.estimatedRetainedBytes() == 2);
    for (std::size_t i = 0; i < count; ++i)
        REQUIRE(cache.touch(states[i]->identity(), 100 + i, 2));
    REQUIRE(cache.touch(incoming->identity(), 2, 2));
    REQUIRE(cache.touch(states.front()->identity(), 100, 3));
    cache.setByteBudget(1);
    // Precise list order, not hash-bucket iteration, chooses the survivors.
    CHECK(cache.entryCount() == 1); CHECK(cache.estimatedRetainedBytes() == 1);
    CHECK_FALSE(incoming->publication()); CHECK(states.front()->publication());
    for (std::size_t i = 1; i < count; ++i) CHECK_FALSE(states[i]->publication());
    CHECK(victim_packet->geometry == old_geometry);
    CHECK(incoming_packet->geometry == new_geometry);
    CHECK(readers.back()->geometry == old_geometry);
}

TEST_CASE("Aliased late promotion counts once across the prepared tuple boundary",
          "[native-source-working-set][authoritative-image-accounting]")
{
    for (std::size_t count : {32u, 33u})
    {
        CAPTURE(count);
        ALNativeSourceWorkingSet cache(4, 8, 2);
        auto a = std::make_shared<State>(), b = std::make_shared<State>();
        auto owner = std::make_shared<std::array<int, 2>>();
        std::shared_ptr<const void> alias(owner, &owner->back());
        publish(a, owner);
        publish(b, alias);
        std::vector<Resource> tuple{{owner, 8, Charge::authoritative_image}};
        REQUIRE(cache.retain(a, 1, a->publication(), tuple, 1));
        for (std::size_t i = 1; i < count - 2; ++i)
            tuple.push_back({std::make_shared<int>(), 1, Charge::authoritative_image});
        tuple.push_back({alias, 8});
        tuple.push_back({owner, 8});
        REQUIRE(cache.retain(b, 2, b->publication(), tuple, 1));
        CHECK(cache.stats().unique_resources == count - 2);
        CHECK(cache.stats().referenced_estimated_bytes == 8 + count - 3);
        CHECK(cache.estimatedRetainedBytes() == 8);
        REQUIRE(cache.erase(b->identity(), 2));
        CHECK(cache.stats().referenced_estimated_bytes == 8);
        CHECK(cache.estimatedRetainedBytes() == 0);
    }
}

TEST_CASE("Capacity callbacks may clear the ledger and reseed an owner at another size",
          "[native-source-working-set][residency-budget]")
{
    ALNativeSourceWorkingSet cache(2, 8, 2);
    auto a = std::make_shared<State>(), b = std::make_shared<State>();
    auto nested = std::make_shared<State>(), request = std::make_shared<State>();
    auto owner = std::make_shared<int>(), other = std::make_shared<int>();
    publish(a, other);
    publish(b, owner);
    publish(request, owner);
    std::array<Resource, 1> first{{{other, 2}}}, second{{{owner, 5}}};
    REQUIRE(cache.retain(a, 1, a->publication(), first, 1));
    REQUIRE(cache.retain(b, 2, b->publication(), second, 1));
    auto observer = std::make_shared<OnWithdrawal>();
    observer->action = [&] {
        cache.clear();
        publish(nested, owner);
        std::array<Resource, 1> changed{{{owner, 6, Charge::authoritative_image}}};
        REQUIRE(cache.retain(nested, 4, nested->publication(), changed, 2));
    };
    a->observe(observer);
    CHECK_FALSE(cache.retain(request, 3, request->publication(), second, 2));
    REQUIRE(observer->called);
    REQUIRE_FALSE(observer->error);
    CHECK(cache.stats().resource_size_conflicts == 1);
    CHECK(cache.entryCount() == 1);
    CHECK(cache.stats().referenced_estimated_bytes == 6);
    CHECK(cache.estimatedRetainedBytes() == 0);
    CHECK(cache.touch(nested->identity(), 4, 2));
}
