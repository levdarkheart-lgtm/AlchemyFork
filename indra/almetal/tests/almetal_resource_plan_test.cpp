/**
 * @file almetal_resource_plan_test.cpp
 * @brief Unique backing, alias, submission and actual last-reader contracts.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#include "../almetalresourceplan.h"
#include <catch2/catch_test_macros.hpp>
#include <atomic>
#include <limits>
#include <new>
#include <thread>
#include <vector>

namespace
{
namespace RP = ALMetalResourcePlanning;
RP::Description owned(std::uint64_t bytes = 64)
{
    RP::Description d; d.declared_bytes = bytes; d.metal_reported_bytes = bytes + 16; return d;
}
void use(const std::shared_ptr<RP::Command>& command, const RP::View& view, RP::Access access)
{
    const auto pass = command->beginPass(RP::Pass::render); REQUIRE(pass);
    REQUIRE(command->use(view, access)); REQUIRE(command->endPass(pass));
}
}

TEST_CASE("Resource plan counts unique backing through aliases COW and last command reader",
          "[metal-resource-plan]")
{
    RP::Plan plan;
    auto original = plan.allocate(owned()); REQUIRE(original);
    auto alias = original;
    CHECK(alias.identity() == original.identity());
    CHECK(plan.stats().owned_backings == 1);
    CHECK(plan.stats().owned_declared_bytes == 64);
    CHECK(plan.stats().owned_metal_reported_bytes == 80);
    CHECK(plan.stats().logical_aliases == 2);
    CHECK_FALSE(original.canIssueGeneration());
    auto copied = plan.allocate(owned()); REQUIRE(copied);
    CHECK(copied.identity() != original.identity()); // A COW allocation is distinct.
    CHECK(plan.stats().owned_backings == 2);
    auto command = plan.command(); use(command, alias, RP::Access::read);
    REQUIRE(command->prepareSubmit()); REQUIRE(command->submitted(1));
    original = {}; alias = {};
    CHECK(plan.stats().owned_backings == 2); // The command retains its backing.
    command->retire(RP::Outcome::completed);
    CHECK(plan.stats().owned_backings == 1);
    copied = {};
    CHECK(plan.stats().owned_backings == 0);
    CHECK(plan.stats().owned_declared_bytes == 0);
    CHECK(plan.stats().backing_creations == plan.stats().backing_retirements);
}

TEST_CASE("Resource imports preserve native identity without accepting another registry",
          "[metal-resource-plan]")
{
    RP::Plan plan, other;
    int native = 0;
    auto backing = plan.allocate(owned(), {}, &native); REQUIRE(backing);
    auto alias = backing;
    CHECK(backing.nativeIdentity() == &native);
    CHECK(alias.nativeIdentity() == &native);
    CHECK(plan.containsCurrent(backing)); CHECK(plan.containsCurrent(alias));
    CHECK_FALSE(other.containsCurrent(backing)); CHECK_FALSE(plan.containsCurrent({}));
    auto foreign = other.allocate(owned(), {}, &native); REQUIRE(foreign);
    CHECK_FALSE(plan.containsCurrent(foreign)); // Pointer equality alone is insufficient.
    alias = {};
    REQUIRE(backing.issueGeneration());
    CHECK(plan.containsCurrent(backing));
    CHECK(backing.nativeIdentity() == &native);
}

TEST_CASE("Resource reuse follows actual submission not command creation or GPU completion",
          "[metal-resource-plan]")
{
    RP::Plan plan; auto view = plan.allocate(owned());
    auto made_first = plan.command(), made_second = plan.command();
    use(made_first, view, RP::Access::read);
    use(made_second, view, RP::Access::write);
    CHECK_FALSE(view.canIssueGeneration());
    REQUIRE(made_second->prepareSubmit()); REQUIRE(made_second->submitted(1));
    CHECK_FALSE(view.canIssueGeneration()); // The first-created command is still unsubmitted.
    REQUIRE(made_first->prepareSubmit()); REQUIRE(made_first->submitted(2));
    CHECK(view.canIssueGeneration()); // Both are ordered ahead of any future commit.
    const auto id = view.identity(), previous_generation = view.generation();
    REQUIRE(view.issueGeneration());
    CHECK(view.identity() == id);
    CHECK(view.generation() == previous_generation + 1);
    CHECK(plan.stats().submitted_uses == 2); // No early native retirement.
    auto later = plan.command(); use(later, view, RP::Access::write);
    CHECK_FALSE(view.canIssueGeneration());
    made_first->retire(RP::Outcome::completed);
    made_second->retire(RP::Outcome::error);
    CHECK(plan.stats().submitted_uses == 0);
    CHECK(plan.stats().uncommitted_uses == 1);
    later.reset(); // Abandonment releases an encoded but never submitted use.
    CHECK(view.canIssueGeneration());
    CHECK(plan.stats().completed_commands == 1);
    CHECK(plan.stats().errored_commands == 1);
    CHECK(plan.stats().abandoned_commands == 1);
}

TEST_CASE("CPU writes require the last actual reader retirement rather than queue ordering",
          "[metal-resource-plan]")
{
    RP::Plan plan; auto view = plan.allocate(owned());
    CHECK_FALSE(RP::View{}.canWriteFromCPU());
    CHECK(view.canWriteFromCPU());
    { auto alias = view; CHECK_FALSE(view.canWriteFromCPU()); }
    auto first = plan.command(), last = plan.command();
    use(first, view, RP::Access::read); use(last, view, RP::Access::read);
    CHECK_FALSE(view.canWriteFromCPU());
    REQUIRE(first->prepareSubmit()); REQUIRE(first->submitted(1));
    REQUIRE(last->prepareSubmit()); REQUIRE(last->submitted(2));
    CHECK(view.canIssueGeneration()); // GPU queue ordering is sufficient here.
    CHECK_FALSE(view.canWriteFromCPU()); // The CPU cannot use that ordering.
    first->retire(RP::Outcome::completed);
    CHECK_FALSE(view.canWriteFromCPU());
    last->retire(RP::Outcome::error); // Failed native execution still retires readers.
    CHECK(view.canWriteFromCPU());
    auto canceled = plan.command(); use(canceled, view, RP::Access::read);
    CHECK_FALSE(view.canWriteFromCPU());
    canceled.reset();
    CHECK(view.canWriteFromCPU());
    REQUIRE(view.issueGeneration());
    CHECK(view.canWriteFromCPU());
}

TEST_CASE("CPU writes exclude opaque native work through submission and terminal retirement",
          "[metal-resource-plan]")
{
    for (const auto outcome : {RP::Outcome::completed, RP::Outcome::error, RP::Outcome::abandoned})
    {
        RP::Plan plan; auto view = plan.allocate(owned()); auto command = plan.command();
        command->markOpaque(); command->markOpaque();
        CHECK_FALSE(view.canWriteFromCPU());
        if (outcome != RP::Outcome::abandoned)
        {
            REQUIRE(command->prepareSubmit()); REQUIRE(command->submitted(1));
            CHECK(plan.stats().opaque_submitted_commands == 1);
            CHECK_FALSE(view.canWriteFromCPU());
        }
        command->retire(outcome); command->retire(outcome);
        CHECK(plan.stats().opaque_submitted_commands == 0);
        CHECK(plan.stats().opaque_uncommitted_commands == 0);
        CHECK(view.canWriteFromCPU());
    }
    RP::Plan plan; auto view = plan.allocate(owned()); auto command = plan.command();
    command->markOpaque(); REQUIRE(command->prepareSubmit());
    std::thread completion([&] { command->retire(RP::Outcome::completed); });
    completion.join();
    REQUIRE(command->submitted(1)); // Completion won the commit-publication race.
    CHECK(plan.stats().opaque_submitted_commands == 0);
    CHECK(plan.stats().opaque_uncommitted_commands == 0);
    CHECK(view.canWriteFromCPU());
}

TEST_CASE("Resource pass uses deduplicate backing while preserving read write and generation scopes",
          "[metal-resource-plan]")
{
    RP::Plan plan, other;
    auto view = plan.allocate(owned()); auto foreign = other.allocate(owned());
    auto command = plan.command();
    CHECK_FALSE(command->use(view, RP::Access::read));
    const auto first = command->beginPass(RP::Pass::render); REQUIRE(first);
    CHECK_FALSE(command->beginPass(RP::Pass::compute));
    CHECK_FALSE(command->use(foreign, RP::Access::read));
    REQUIRE(command->use(view, RP::Access::read));
    REQUIRE(command->use(view, RP::Access::read));
    CHECK_FALSE(command->prepareSubmit());
    CHECK_FALSE(command->endPass(first + 1));
    REQUIRE(command->endPass(first));
    const auto second = command->beginPass(RP::Pass::compute); REQUIRE(second);
    REQUIRE(command->use(view, RP::Access::read_write)); REQUIRE(command->endPass(second));
    CHECK(command->stats().passes == 2);
    CHECK(command->stats().resources == 1);
    CHECK(command->stats().read_resources == 1);
    CHECK(command->stats().write_resources == 1);
    CHECK(plan.stats().uncommitted_uses == 1);
    REQUIRE(command->prepareSubmit()); REQUIRE(command->submitted(7));
    CHECK_FALSE(command->submitted(8)); CHECK_FALSE(command->beginPass(RP::Pass::render));
    command->retire(RP::Outcome::completed);
    command->retire(RP::Outcome::error); // Idempotent: neither double retirement nor relabeling.
    CHECK(plan.stats().completed_commands == 1); CHECK(plan.stats().errored_commands == 0);
}

TEST_CASE("Unknown native scopes prevent uncommitted alias reuse and retire on all terminal paths",
          "[metal-resource-plan]")
{
    for (const auto outcome : {RP::Outcome::completed, RP::Outcome::error, RP::Outcome::abandoned})
    {
        RP::Plan plan; auto view = plan.allocate(owned()); auto command = plan.command();
        command->markOpaque(); command->markOpaque();
        CHECK(plan.stats().opaque_uncommitted_commands == 1);
        CHECK_FALSE(view.canIssueGeneration());
        if (outcome != RP::Outcome::abandoned)
        { REQUIRE(command->prepareSubmit()); REQUIRE(command->submitted(1)); CHECK(view.canIssueGeneration()); }
        command->retire(outcome);
        CHECK(plan.stats().opaque_uncommitted_commands == 0);
        CHECK(plan.stats().active_commands == 0);
        CHECK(view.canIssueGeneration());
    }
}

TEST_CASE("Resource completion before commit publication cannot resurrect backing uses",
          "[metal-resource-plan]")
{
    RP::Plan plan; auto view = plan.allocate(owned()); auto command = plan.command();
    use(command, view, RP::Access::read); REQUIRE(command->prepareSubmit());
    view = {};
    std::thread completion([&] { command->retire(RP::Outcome::completed); });
    completion.join();
    CHECK(plan.stats().owned_backings == 0);
    CHECK(plan.stats().uncommitted_uses == 0);
    REQUIRE(command->submitted(1));
    CHECK(plan.stats().submitted_uses == 0); CHECK(plan.stats().active_commands == 0);
    CHECK(command->stats().retired); CHECK(command->stats().submitted);
}

TEST_CASE("Allocation registry distinguishes memoryless external and reported native scopes",
          "[metal-resource-plan]")
{
    RP::Plan plan;
    auto unknown = owned(8); unknown.metal_reported_bytes.reset();
    auto a = plan.allocate(unknown);
    auto memoryless = owned(32); memoryless.memoryless = true;
    auto b = plan.allocate(memoryless);
    auto external = owned(1'024); external.origin = RP::Origin::external_unknown;
    auto c = plan.allocate(external);
    CHECK(plan.stats().owned_backings == 1); CHECK(plan.stats().owned_declared_bytes == 8);
    CHECK(plan.stats().owned_unknown_metal_sizes == 1); CHECK(plan.stats().owned_metal_reported_bytes == 0);
    CHECK(plan.stats().owned_unknown_declared_bytes == 8);
    CHECK(plan.stats().memoryless_backings == 1); CHECK(plan.stats().memoryless_declared_bytes == 32);
    CHECK(plan.stats().external_unknown_records == 1);
    a = {}; b = {}; c = {};
    CHECK(plan.stats().owned_backings == 0); CHECK(plan.stats().memoryless_backings == 0);
    CHECK(plan.stats().external_unknown_records == 0);
}

TEST_CASE("Allocation registration is transactional through overflow failure and destructor reentry",
          "[metal-resource-plan][PPD-415]")
{
    RP::Plan plan;
    auto maximal = owned(std::numeric_limits<std::uint64_t>::max());
    maximal.metal_reported_bytes.reset();
    auto full = plan.allocate(maximal); REQUIRE(full);
    CHECK_FALSE(plan.allocate(owned(1)));
    CHECK(plan.stats().backing_creations == 1); CHECK(plan.stats().backing_retirements == 0);
    full = {};
    CHECK(plan.stats().owned_declared_bytes == 0); CHECK(plan.stats().backing_retirements == 1);
    bool owner_retired = false;
    auto native = std::shared_ptr<const void>(new int(7), [&](const void* value) {
        CHECK(plan.stats().owned_backings == 0); // Reenters registry from native owner destruction.
        owner_retired = true; delete static_cast<const int*>(value);
    });
    plan.failNextAllocationForTesting();
    CHECK_THROWS_AS(plan.allocate(owned(), std::move(native)), std::bad_alloc);
    CHECK(owner_retired);
    CHECK(plan.stats().backing_creations == 1); CHECK(plan.stats().backing_retirements == 1);
    auto recovered = plan.allocate(owned()); REQUIRE(recovered);
    CHECK(plan.stats().owned_backings == 1);
}

TEST_CASE("Exact command identity permits ended-pass generation reuse without guessing submission order",
          "[metal-resource-plan]")
{
    RP::Plan plan; auto view = plan.allocate(owned()); auto current = plan.command();
    const auto pass = current->beginPass(RP::Pass::render); REQUIRE(pass);
    REQUIRE(current->use(view, RP::Access::write));
    CHECK_FALSE(view.canIssueGeneration(current)); // This render pass is still active.
    REQUIRE(current->endPass(pass));
    CHECK_FALSE(view.canIssueGeneration());
    CHECK(view.canIssueGeneration(current));
    REQUIRE(view.issueGeneration(current));
    use(current, view, RP::Access::read_write);
    CHECK(current->stats().resources == 2); // Two logical generations, one backing.
    CHECK(plan.stats().owned_backings == 1);
    CHECK(plan.stats().uncommitted_uses == 2);
    CHECK(view.canIssueGeneration(current));
    auto other = plan.command(); use(other, view, RP::Access::read);
    CHECK_FALSE(view.canIssueGeneration(current));
    CHECK_FALSE(view.canIssueGeneration(other));
    other->retire(RP::Outcome::abandoned);
    // A formerly mixed owner set is conservatively unknown until all its
    // pending uses are queued/retired; it must not guess which owner remains.
    CHECK_FALSE(view.canIssueGeneration(current));
    REQUIRE(current->prepareSubmit()); REQUIRE(current->submitted(1));
    CHECK(view.canIssueGeneration());
    current->retire(RP::Outcome::completed);
    CHECK(plan.stats().uncommitted_uses == 0); CHECK(plan.stats().submitted_uses == 0);
}

TEST_CASE("Readback readiness separates uncommitted writes opaque scopes and producer success",
          "[metal-resource-plan][PPD-417]")
{
    RP::Plan plan; auto view = plan.allocate(owned());
    CHECK(view.canReadAfterQueueBarrier());
    auto reader = plan.command(); use(reader, view, RP::Access::read);
    CHECK(view.canReadAfterQueueBarrier()); // Concurrent readers do not write its contents.
    reader->retire(RP::Outcome::abandoned);
    auto writer = plan.command(); use(writer, view, RP::Access::write);
    CHECK_FALSE(view.canReadAfterQueueBarrier());
    REQUIRE(writer->prepareSubmit());
    CHECK_FALSE(view.canReadAfterQueueBarrier()); // Not queued merely because commit begins.
    REQUIRE(writer->submitted(1));
    CHECK(view.canReadAfterQueueBarrier()); // A new ordered barrier can settle it.
    writer->retire(RP::Outcome::error);
    CHECK(view.canReadAfterQueueBarrier()); // Lifetime readiness is NOT content success.
    CHECK(plan.stats().errored_commands == 1);
    auto raw = plan.command(); raw->markOpaque();
    CHECK_FALSE(view.canReadAfterQueueBarrier());
    raw->retire(RP::Outcome::abandoned);
    CHECK(view.canReadAfterQueueBarrier());
}

TEST_CASE("Cached reads require an exact registry ticket and current active command pass",
          "[metal-resource-plan][PPD-435]")
{
    using Result=RP::Command::ReadUseResult;
    RP::Plan plan, foreign_plan;
    int native_identity=0;
    auto view=plan.allocate(owned(),{},&native_identity);
    auto foreign=foreign_plan.allocate(owned(),{},&native_identity);
    REQUIRE(view.identity()==foreign.identity()); REQUIRE(view.generation()==foreign.generation());
    REQUIRE(view.nativeIdentity()==foreign.nativeIdentity()); // Numeric/native IDs alone are insufficient.
    auto command=plan.command(); RP::Command::ReadUseCache cache;
    CHECK(command->useCachedRead(view,cache)==Result::failed);
    const auto pass=command->beginPass(RP::Pass::render); REQUIRE(pass);
    CHECK(command->useCachedRead(view,cache)==Result::recorded);
    CHECK(command->useCachedRead(view,cache)==Result::cached);
    CHECK(plan.stats().logical_aliases==1); // No extra View/native lease in the cache.
    CHECK(command->useCachedRead(foreign,cache)==Result::failed);
    CHECK(command->useCachedRead(view,cache)==Result::recorded);
    CHECK(command->useCachedRead({},cache)==Result::failed);
    CHECK(command->useCachedRead(view,cache)==Result::recorded);
    command->markOpaque();
    CHECK(command->useCachedRead(view,cache)==Result::recorded);
    CHECK(command->useCachedRead(view,cache)==Result::cached);
    REQUIRE(command->endPass(pass));
    CHECK(command->useCachedRead(view,cache)==Result::failed);
    const auto next=command->beginPass(RP::Pass::render); REQUIRE(next);
    CHECK(command->useCachedRead(view,cache)==Result::recorded);
    CHECK(command->useCachedRead(view,cache)==Result::cached);
    REQUIRE(command->endPass(next)); REQUIRE(command->prepareSubmit());
    CHECK(command->useCachedRead(view,cache)==Result::failed);
    REQUIRE(command->submitted(1)); CHECK(command->useCachedRead(view,cache)==Result::failed);
    command->retire(RP::Outcome::completed);
    CHECK(command->useCachedRead(view,cache)==Result::failed);
    CHECK(command->stats().resources==1); CHECK(command->stats().passes==2);
}

TEST_CASE("Cached reads invalidate on cancellation generation and command replacement without retaining backing",
          "[metal-resource-plan][PPD-435]")
{
    using Result=RP::Command::ReadUseResult;
    RP::Plan plan; auto view=plan.allocate(owned());
    RP::Command::ReadUseCache cache;
    auto command=plan.command(); REQUIRE(command->beginPass(RP::Pass::render));
    REQUIRE(command->useCachedRead(view,cache)==Result::recorded);
    REQUIRE(command->useCachedRead(view,cache)==Result::cached);
    std::thread invalidator([&]{command->invalidate();}); invalidator.join();
    CHECK(command->useCachedRead(view,cache)==Result::failed);
    command.reset(); CHECK(plan.stats().uncommitted_uses==0);
    auto second=plan.command(); const auto pass=second->beginPass(RP::Pass::render); REQUIRE(pass);
    REQUIRE(second->useCachedRead(view,cache)==Result::recorded);
    REQUIRE(second->useCachedRead(view,cache)==Result::cached);
    REQUIRE(second->endPass(pass));
    const auto generation=view.generation(); REQUIRE(view.issueGeneration(second));
    REQUIRE(view.generation()==generation+1);
    REQUIRE(second->beginPass(RP::Pass::render));
    CHECK(second->useCachedRead(view,cache)==Result::recorded);
    CHECK(second->useCachedRead(view,cache)==Result::cached);
    CHECK(second->stats().resources==2); // Both generations stay pinned until retirement.
    std::thread canceller([&]{second->retire(RP::Outcome::abandoned);}); canceller.join();
    CHECK(second->useCachedRead(view,cache)==Result::failed);
    view={}; second.reset();
    CHECK(plan.stats().owned_backings==0); CHECK(plan.stats().active_commands==0);
    // A retained cache/expired registry cannot certify a new command/registry.
    { RP::Plan temporary; auto value=temporary.allocate(owned()); auto c=temporary.command();
      REQUIRE(c->beginPass(RP::Pass::render)); REQUIRE(c->useCachedRead(value,cache)==Result::recorded); }
    { RP::Plan replacement; auto value=replacement.allocate(owned()); auto c=replacement.command();
      REQUIRE(c->beginPass(RP::Pass::render)); CHECK(c->useCachedRead(value,cache)==Result::recorded); }
}

TEST_CASE("Changing and unique cached reads preserve every use and release their exact last readers",
          "[metal-resource-plan][PPD-435]")
{
    using Result=RP::Command::ReadUseResult;
    RP::Plan plan; std::vector<RP::View> views;
    for(unsigned i=0;i!=64;++i) views.push_back(plan.allocate(owned()));
    REQUIRE(plan.stats().logical_aliases==64);
    auto command=plan.command(); REQUIRE(command->beginPass(RP::Pass::render));
    RP::Command::ReadUseCache cache;
    for(const auto& view:views)
    {
        CHECK(command->useCachedRead(view,cache)==Result::recorded);
        CHECK(command->useCachedRead(view,cache)==Result::cached);
    }
    for(unsigned i=0;i!=128;++i)
        CHECK(command->useCachedRead(views[i%2],cache)==Result::recorded);
    CHECK(command->stats().resources==64); CHECK(command->stats().read_resources==64);
    CHECK(plan.stats().uncommitted_uses==64); CHECK(plan.stats().logical_aliases==64);
    views.clear(); CHECK(plan.stats().owned_backings==64);
    command->retire(RP::Outcome::abandoned);
    CHECK(plan.stats().owned_backings==0); CHECK(plan.stats().logical_aliases==0);
    CHECK(plan.stats().backing_creations==plan.stats().backing_retirements);
}

TEST_CASE("Interleaved command uses survive growth and retire exact backing owners",
          "[metal-resource-plan][resource-use-interleaving]")
{
    using Result = RP::Command::ReadUseResult;
    constexpr unsigned shared = 33, total = 257;
    RP::Plan plan;
    std::atomic<unsigned> owners_retired{0};
    std::vector<RP::View> views;
    for (unsigned index = 0; index < total; ++index)
    {
        auto native = std::shared_ptr<const void>(new unsigned(index), [&](const void* value) {
            // Native-owner destruction must remain outside the registry lock,
            // including when commands are retained after their GPU retirement.
            (void)plan.stats();
            owners_retired.fetch_add(1, std::memory_order_relaxed);
            delete static_cast<const unsigned*>(value);
        });
        views.push_back(plan.allocate(owned(), std::move(native)));
        REQUIRE(views.back());
    }
    auto first = plan.command(), second = plan.command();
    const auto first_pass = first->beginPass(RP::Pass::render);
    const auto second_pass = second->beginPass(RP::Pass::compute);
    REQUIRE(first_pass); REQUIRE(second_pass);
    RP::Command::ReadUseCache cache;
    CHECK(first->useCachedRead(views[0], cache) == Result::recorded);
    for (unsigned index = 0; index < shared; ++index)
    {
        REQUIRE(first->use(views[index], RP::Access::read));
        REQUIRE(second->use(views[index], RP::Access::write));
        REQUIRE(first->use(views[index], RP::Access::read_write));
        REQUIRE(second->use(views[index], RP::Access::read_write));
    }
    // Both commands remain open while the first gains many distinct uses.
    // Previously recorded resources must retain their identities and access.
    for (unsigned index = shared; index < total; ++index)
        REQUIRE(first->use(views[index], RP::Access::read));
    CHECK(first->useCachedRead(views[0], cache) == Result::cached);
    for (unsigned index = shared; index-- > 0;)
    {
        REQUIRE(first->use(views[index], RP::Access::read_write));
        REQUIRE(second->use(views[index], RP::Access::read));
        REQUIRE(first->use(views[index], RP::Access::read));
    }
    CHECK(first->stats().resources == total);
    CHECK(first->stats().read_resources == total);
    CHECK(first->stats().write_resources == shared);
    CHECK(second->stats().resources == shared);
    CHECK(second->stats().read_resources == shared);
    CHECK(second->stats().write_resources == shared);
    CHECK(plan.stats().uncommitted_uses == total + shared);
    CHECK(plan.stats().logical_aliases == total);
    views.clear();
    CHECK(plan.stats().logical_aliases == 0);
    CHECK(plan.stats().owned_backings == total);
    CHECK(owners_retired.load() == 0);
    REQUIRE(first->endPass(first_pass)); REQUIRE(second->endPass(second_pass));
    // Actual submission order is independent of command creation order.
    REQUIRE(second->prepareSubmit()); REQUIRE(second->submitted(1));
    REQUIRE(first->prepareSubmit()); REQUIRE(first->submitted(2));
    CHECK(plan.stats().uncommitted_uses == 0);
    CHECK(plan.stats().submitted_uses == total + shared);
    second->retire(RP::Outcome::error);
    CHECK(plan.stats().submitted_uses == total);
    CHECK(plan.stats().owned_backings == total);
    CHECK(owners_retired.load() == 0);
    first->retire(RP::Outcome::completed);
    CHECK(plan.stats().submitted_uses == 0);
    CHECK(plan.stats().owned_backings == 0);
    CHECK(owners_retired.load() == total);
    CHECK(plan.stats().active_commands == 0);
    CHECK_FALSE(first->beginPass(RP::Pass::render));
    CHECK_FALSE(second->beginPass(RP::Pass::render));
    first->retire(RP::Outcome::abandoned); second->retire(RP::Outcome::completed);
    CHECK(plan.stats().completed_commands == 1);
    CHECK(plan.stats().errored_commands == 1);
    CHECK(plan.stats().abandoned_commands == 0);
    CHECK(plan.stats().backing_creations == plan.stats().backing_retirements);
}

TEST_CASE("Interleaved generation uses preserve old readers across retirement and resubmission",
          "[metal-resource-plan][resource-use-interleaving]")
{
    constexpr unsigned extra_count = 129;
    RP::Plan plan;
    auto view = plan.allocate(owned()); REQUIRE(view);
    const auto identity = view.identity(), generation = view.generation();
    auto first = plan.command();
    use(first, view, RP::Access::write);
    REQUIRE(view.issueGeneration(first));
    CHECK(view.identity() == identity); CHECK(view.generation() == generation + 1);
    const auto first_pass = first->beginPass(RP::Pass::compute); REQUIRE(first_pass);
    REQUIRE(first->use(view, RP::Access::read));
    auto second = plan.command();
    const auto second_pass = second->beginPass(RP::Pass::render); REQUIRE(second_pass);
    REQUIRE(second->use(view, RP::Access::write));
    REQUIRE(first->use(view, RP::Access::read_write));
    std::vector<RP::View> extra;
    for (unsigned index = 0; index < extra_count; ++index)
    {
        extra.push_back(plan.allocate(owned())); REQUIRE(extra.back());
        REQUIRE(first->use(extra.back(), RP::Access::read));
    }
    REQUIRE(second->use(view, RP::Access::read_write));
    REQUIRE(first->use(view, RP::Access::read));
    CHECK(first->stats().resources == extra_count + 2);
    CHECK(first->stats().read_resources == extra_count + 1);
    CHECK(first->stats().write_resources == 2);
    CHECK(second->stats().resources == 1);
    CHECK(plan.stats().uncommitted_uses == extra_count + 3);
    REQUIRE(second->endPass(second_pass));
    second->retire(RP::Outcome::abandoned);
    CHECK(plan.stats().uncommitted_uses == extra_count + 2);
    // The latest other command has retired; its prior cache state cannot
    // create another use or conceal the current command's generation pair.
    REQUIRE(first->use(view, RP::Access::read_write));
    REQUIRE(first->endPass(first_pass));
    CHECK(first->stats().resources == extra_count + 2);
    CHECK_FALSE(view.canIssueGeneration(first)); // Mixed-owner history remains conservative.
    REQUIRE(first->prepareSubmit()); REQUIRE(first->submitted(1));
    REQUIRE(view.issueGeneration());
    CHECK(view.identity() == identity); CHECK(view.generation() == generation + 2);
    auto latest = plan.command(); use(latest, view, RP::Access::read);
    CHECK(plan.stats().submitted_uses == extra_count + 2);
    CHECK(plan.stats().uncommitted_uses == 1);
    view = {}; extra.clear();
    CHECK(plan.stats().owned_backings == extra_count + 1);
    first->retire(RP::Outcome::completed);
    CHECK(plan.stats().submitted_uses == 0);
    CHECK(plan.stats().owned_backings == 1); // The latest generation still has a reader.
    latest->retire(RP::Outcome::error);
    CHECK(plan.stats().uncommitted_uses == 0);
    CHECK(plan.stats().owned_backings == 0);
    CHECK(plan.stats().active_commands == 0);
    CHECK(plan.stats().completed_commands == 1);
    CHECK(plan.stats().abandoned_commands == 1);
    CHECK(plan.stats().errored_commands == 1);
    CHECK(plan.stats().backing_creations == plan.stats().backing_retirements);
}

#include "../almetaltexturestudy.h"
namespace TP = ALMetalResourcePlanning::TexturePolicy;

TEST_CASE("Fixed texture ranking and history have strict boundaries", "[metal-resource-plan][texture-trial]")
{
    TP::History h;
    CHECK_FALSE(h.observe(1,1,true,true,true));
    CHECK_FALSE(h.observe(1,1+TP::second,true,true,true));
    CHECK(h.observe(1,2+2*TP::second,true,true,true));
    CHECK(h.returns == 1);
    CHECK(h.observe(1,3+3*TP::second,true,false,true));
    CHECK_FALSE(h.observe(1,4+3*TP::second,true,true,true));
    CHECK(h.returns == 1);
    CHECK(h.observe(1,5+4*TP::second,true,true,true));
    CHECK(h.returns == 2);
    h.observe(2,6+5*TP::second,true,true,true);
    CHECK(h.rejected);
    TP::History written;
    written.observe(1,10,false,false,true);
    CHECK(written.rejected);
    std::array<TP::Rank,4> order{{{3,400,2,0},{9,2,3,1},{5,400,2,2},{1,1,2,3}}};
    std::sort(order.begin(),order.end());
    CHECK(order[0].identity == 9);
    CHECK(order[1].identity == 3);
    CHECK(order[2].identity == 5);
    TP::Prefix prefix;
    CHECK_FALSE(prefix.take(0));
    CHECK_FALSE(prefix.take(UINT64_MAX));
    CHECK_FALSE(prefix.take(TP::budget+1));
    CHECK(prefix.take(TP::budget));
    CHECK_FALSE(prefix.take(1));
    TP::Prefix count;
    for (unsigned i=0; i<TP::members; ++i) REQUIRE(count.take(1));
    CHECK_FALSE(count.take(1));
    TP::Prefix almost{UINT64_MAX-2,1};
    CHECK_FALSE(almost.take(3,UINT64_MAX));
}

TEST_CASE("Texture experiment holds only the selected backing and drains exact readers",
          "[metal-resource-plan][texture-trial]")
{
    RP::Plan plan;
    int device = 0, other = 1;
    auto d = owned(); d.kind = RP::Kind::texture;
    auto owner = std::make_shared<int>(4);
    auto image = plan.allocate(d,owner,owner.get());
    image.markImageSource(&device);
    auto alias = image;
    auto wrong = plan.allocate(d,owner,owner.get()); wrong.markImageSource(&other);
    auto buffer = plan.allocate(owned(),owner,owner.get()); buffer.markImageSource(&device);
    auto study = std::make_shared<RP::TextureStudy>(&device);
    auto make = [&] {
        auto c = plan.command();
        c->probeFace = {3,4,0,false};
        use(c,image,RP::Access::read);
        use(c,alias,RP::Access::read);
        use(c,buffer,RP::Access::read);
        use(c,wrong,RP::Access::read);
        REQUIRE(c->stats().resources == 3);
        return c;
    };
    RP::TextureUse off;
    auto disabled = make();
    REQUIRE(disabled->prepareSubmit(nullptr,false,0,&off));
    REQUIRE(disabled->submitted(1));
    disabled->retire(RP::Outcome::completed);
    REQUIRE_FALSE(off.epoch);
    CHECK_FALSE(off.set);
    REQUIRE(study->start(plan,study));
    REQUIRE_FALSE(study->start(plan,study));
    for (unsigned i=0; i<3; ++i)
    {
        auto c = make();
        RP::TextureUse sample;
        sample.stamp = 1+i*(TP::second+1);
        REQUIRE(c->prepareSubmit(nullptr,false,0,&sample));
        if (i==1) c->retire(RP::Outcome::completed);
        REQUIRE(c->submitted(i+2));
        c->retire(RP::Outcome::completed);
        CHECK(sample.images==1);
        CHECK(sample.bytes==80);
    }
    REQUIRE(study->observed==1);
    study->freeze(plan);
    SECTION("No observation lease after expired backing")
    {
        alias = {}; image = {};
        study->select(plan,true,nullptr);
        CHECK(study->failure.load()==TP::empty);
        CHECK(study->selection.count==0);
    }
    SECTION("Observation alone does not retain")
    {
        const auto owners = owner.use_count();
        study->select(plan,false,nullptr);
        CHECK(study->selection.count==1);
        CHECK(owner.use_count()==owners);
        CHECK_FALSE(study->leases[0].owner);
    }
    SECTION("Bounded candidate overflow")
    {
        study->ranked = TP::candidates;
        study->select(plan,true,nullptr);
        CHECK(study->failure.load()==TP::overflow);
    }
    SECTION("History overflow")
    {
        study->observed = TP::histories;
        auto extra = plan.allocate(d,owner,owner.get());
        extra.markImageSource(&device);
        auto cmd = plan.command();
        use(cmd,extra,RP::Access::read);
        RP::TextureUse sample;
        REQUIRE(cmd->prepareSubmit(nullptr,false,0,&sample));
        REQUIRE(cmd->submitted(5));
        CHECK(study->failure.load()==TP::overflow);
    }
    SECTION("Published generation")
    {
        struct FakeSet final : RP::TextureSet { bool attach(void*) noexcept override { return true; } };
        study->select(plan,true,nullptr);
        REQUIRE(study->selection.count==1);
        CHECK_FALSE(study->publish(plan,{}));
        auto set = std::make_shared<FakeSet>();
        std::weak_ptr<FakeSet> weak = set;
        REQUIRE(study->publish(plan,set));
        REQUIRE_FALSE(study->publish(plan,set));
        auto c = make();
        RP::TextureUse sample;
        sample.stamp = 10*TP::second;
        REQUIRE(c->prepareSubmit(nullptr,false,0,&sample));
        REQUIRE(sample.set==set.get());
        CHECK(set->readers.load()==1);
        set.reset();
        SECTION("Abandonment before commit")
        {
            study->stop(plan,true);
            CHECK_FALSE(weak.expired());
            c.reset();
        }
        SECTION("Concurrent retirement during failure")
        {
            REQUIRE(c->submitted(5));
            CHECK(sample.selectedOld==80);
            std::thread retire([&]{ c->retire(RP::Outcome::error); });
            study->invalidate(TP::scene);
            study->stop(plan,true);
            retire.join();
            CHECK(study->failure.load()!=0);
        }
        SECTION("Uncommitted write invalidates selected backing")
        {
            auto writer=plan.command(); use(writer,image,RP::Access::write);
            CHECK(study->failure.load()==TP::write);
            c->retire(RP::Outcome::abandoned);
            study->stop(plan,true);
        }
        SECTION("Replacement blocks new attachments")
        {
            c->retire(RP::Outcome::abandoned);
            alias={};
            REQUIRE(image.issueGeneration());
            CHECK(study->failure.load()==TP::rollover);
            auto later=plan.command();
            later->probeFace={4,5,0,true};
            RP::TextureUse stale;
            REQUIRE(later->prepareSubmit(nullptr,false,0,&stale));
            CHECK_FALSE(stale.set);
            study->stop(plan,true);
        }
        CHECK(weak.expired());
    }
    study->stop(plan,true);
    auto next = std::make_shared<RP::TextureStudy>(&device);
    REQUIRE(next->start(plan,next));
    CHECK(next->epoch!=study->epoch);
    study->stop(plan,true);
    CHECK_FALSE(study->start(plan,study));
    next->stop(plan,true);
}
