/**
 * @file alpointerset_test.cpp
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#include "linden_common.h"
#include "alpointerset.h"
#include <catch2/catch_test_macros.hpp>
#include <array>
#include <memory>
#include <random>
#include <unordered_set>

TEST_CASE("Capture pointer identities reject null and preserve distinct unaligned addresses",
          "[pointer-set]")
{
    ALPointerSet set;
    CHECK_FALSE(set.insert(nullptr).second);
    CHECK(set.size() == 0);
    std::array<char, 2048> storage{};
    for (auto& byte : storage) CHECK(set.insert(&byte).second);
    CHECK(set.size() == storage.size());
    for (auto& byte : storage) CHECK_FALSE(set.insert(&byte).second);
    CHECK(set.size() == storage.size());
}

TEST_CASE("Capture pointer rollback preserves older identities across growth and collisions",
          "[pointer-set]")
{
    std::array<char, 4096> storage{};
    ALPointerSet set;
    std::unordered_set<const void*> reference;
    std::mt19937 random(141);
    for (unsigned i = 0; i < 50000; ++i)
    {
        const void* value = &storage[random() % storage.size()];
        const auto [position, inserted] = set.insert(value);
        const auto [at, expected] = reference.insert(value);
        REQUIRE(inserted == expected);
        if (inserted && random() % 3 == 0)
        {
            // Mirrors strong-owner vector allocation failure: only the just
            // admitted identity rolls back before the caller can continue.
            set.eraseLatest(position);
            reference.erase(at);
        }
        REQUIRE(set.size() == reference.size());
    }
    for (const auto value : reference) CHECK_FALSE(set.insert(value).second);
}

TEST_CASE("Capture pointer membership does not own resources and moves remain reusable",
          "[pointer-set]")
{
    ALPointerSet first;
    auto resource = std::make_shared<int>(17);
    std::weak_ptr<int> weak(resource);
    CHECK(first.insert(resource.get()).second);
    CHECK(resource.use_count() == 1);
    ALPointerSet copied(first);
    CHECK_FALSE(copied.insert(resource.get()).second);
    ALPointerSet moved(std::move(first));
    CHECK(first.size() == 0);
    CHECK_FALSE(moved.insert(resource.get()).second);
    CHECK(first.insert(resource.get()).second);
    copied = std::move(moved);
    CHECK(moved.size() == 0);
    CHECK_FALSE(copied.insert(resource.get()).second);
    CHECK(moved.insert(resource.get()).second);
    resource.reset();
    CHECK(weak.expired());
}
