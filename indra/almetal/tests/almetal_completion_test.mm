/**
 * @file almetal_completion_test.mm
 * @brief Real GPU completion identities used by shared frame-data arenas.
 *
 * $LicenseInfo:firstyear=2026&license=viewerlgpl$
 * Alchemy Viewer Source Code
 * Copyright (C) 2026, Alchemy Viewer Project
 * $/LicenseInfo$
 */

#include "../almetaldevice.h"
#include "../almetalresource.h"

#import <Metal/Metal.h>
#include <catch2/catch_test_macros.hpp>
#include <thread>
#include <future>
#include <iostream>

TEST_CASE("almetal: presentation handoff never precedes native scheduling",
          "[almetal][completion][presentation-scheduling]")
{
    std::string error;
    auto device = ALMetalDevice::create(&error);
    REQUIRE(device);
    ALMetalBufferDescriptor descriptor;
    descriptor.length = 16;
    descriptor.storage = ALMetalStorageMode::shared;
    auto buffer = ALMetalBuffer::create(*device, descriptor, &error);
    REQUIRE(buffer);
    unsigned premature = 0;
    for (unsigned attempt = 0; attempt < 64; ++attempt)
    {
        auto command = device->makeCommandBuffer("Offscreen presentation scheduling witness", &error);
        REQUIRE(command);
        id<MTLCommandBuffer> native = (__bridge id<MTLCommandBuffer>)command->nativeHandle();
        id<MTLBlitCommandEncoder> blit = [native blitCommandEncoder];
        REQUIRE(blit);
        [blit fillBuffer:(__bridge id<MTLBuffer>)buffer->nativeHandle()
                  range:NSMakeRange(0, descriptor.length) value:0x42];
        [blit endEncoding];
        auto result = std::make_shared<std::promise<unsigned>>();
        auto ready = result->get_future();
        // Observe only. This fixture has no layer, drawable or onscreen present.
        REQUIRE(command->setPresentationWhenScheduled([native, result] {
            result->set_value(static_cast<unsigned>(native.status));
        }, &error));
        REQUIRE(command->commit(&error));
        REQUIRE(ready.wait_for(std::chrono::seconds(2)) == std::future_status::ready);
        const auto status = ready.get();
        if (status < MTLCommandBufferStatusScheduled) ++premature;
        REQUIRE(command->waitUntilCompleted(&error));
    }
    std::cout << "presentation_scheduling premature=" << premature << " observations=64\n";
    CHECK(premature == 0);
}

TEST_CASE("almetal: completion tokens survive wrappers and distinguish abandonment",
          "[almetal][completion]")
{
    std::string error;
    auto device = ALMetalDevice::create(&error);
    REQUIRE(device);

    SECTION("discarded uncommitted commands release arena ownership")
    {
        auto command = device->makeCommandBuffer("abandoned arena command", &error);
        REQUIRE(command);
        auto token = command->completionToken();
        REQUIRE(token);
        CHECK(token == command->completionToken());
        CHECK_FALSE(token->isComplete());
        CHECK(token->status() == ALMetalCommandStatus::not_enqueued);
        CHECK_FALSE(token->waitUntilCompleted(&error));
        CHECK_FALSE(command->isCommitted());
        error.clear();
        command.reset();
        CHECK(token->isComplete());
        CHECK(token->status() == ALMetalCommandStatus::unknown);
        CHECK_FALSE(token->waitUntilCompleted(&error));
    }

    SECTION("submitted GPU work remains pending after wrapper destruction")
    {
        id<MTLDevice> native_device = (__bridge id<MTLDevice>)device->nativeHandle();
        id<MTLSharedEvent> gate = [native_device newSharedEvent];
        REQUIRE(gate);
        // Always release the queue, including when a REQUIRE unwinds.
        struct SignalOnExit
        {
            id<MTLSharedEvent> event;
            ~SignalOnExit() { event.signaledValue = 1; }
        } signal{gate};

        ALMetalBufferDescriptor descriptor;
        descriptor.length = 16;
        descriptor.storage = ALMetalStorageMode::shared;
        descriptor.label = "Completion lifetime regression buffer";
        auto buffer = ALMetalBuffer::create(*device, descriptor, &error);
        REQUIRE(buffer);
        auto command = device->makeCommandBuffer("pending arena command", &error);
        REQUIRE(command);
        id<MTLCommandBuffer> native_command =
            (__bridge id<MTLCommandBuffer>)command->nativeHandle();
        [native_command encodeWaitForEvent:gate value:1];
        id<MTLBlitCommandEncoder> blit = [native_command blitCommandEncoder];
        REQUIRE(blit);
        [blit fillBuffer:(__bridge id<MTLBuffer>)buffer->nativeHandle()
                  range:NSMakeRange(0, descriptor.length) value:0x73];
        [blit endEncoding];
        auto token = command->completionToken();
        REQUIRE(token);
        REQUIRE(command->commit(&error));
        command.reset();
        CHECK_FALSE(token->isComplete());
        CHECK(token->status() != ALMetalCommandStatus::completed);
        CHECK(token->status() != ALMetalCommandStatus::error);
        native_command = nil;
        gate.signaledValue = 1;
        const auto committed = ALMetalDevice::committedCommandBufferCount();
        REQUIRE(token->waitUntilCompleted(&error));
        CHECK(ALMetalDevice::committedCommandBufferCount() == committed);
        CHECK(token->isComplete());
        CHECK(token->status() == ALMetalCommandStatus::completed);
        CHECK(static_cast<const unsigned char*>(buffer->mappedBytes())[0] == 0x73);
    }

    SECTION("a token first obtained after submission waits on that same command")
    {
        auto command = device->makeCommandBuffer("Late completion observer", &error);
        REQUIRE(command);
        REQUIRE(command->commit(&error));
        auto token = command->completionToken();
        REQUIRE(token);
        command.reset();
        const auto committed = ALMetalDevice::committedCommandBufferCount();
        REQUIRE(token->waitUntilCompleted(&error));
        CHECK(token->status() == ALMetalCommandStatus::completed);
        CHECK(ALMetalDevice::committedCommandBufferCount() == committed);
    }
}

TEST_CASE("almetal: presentation hooks run once at native scheduling",
          "[almetal][completion][display-link]")
{
    std::string error;
    auto device = ALMetalDevice::create(&error, ALMetalResourcePlanMode::enabled);
    REQUIRE(device);

    SECTION("abandoned commands release presentation captures without invoking them")
    {
        auto command = device->makeCommandBuffer("Abandoned presentation", &error);
        REQUIRE(command);
        bool invoked = false;
        auto owner = std::make_shared<int>(17);
        std::weak_ptr<int> weak_owner = owner;
        REQUIRE(command->setPresentationWhenScheduled(
            [owner, &invoked] { invoked = *owner == 17; }, &error));
        owner.reset();
        CHECK_FALSE(weak_owner.expired());
        command.reset();
        CHECK(weak_owner.expired());
        CHECK_FALSE(invoked);
    }

    SECTION("failed precommit validation drops presentation captures without invoking them")
    {
        auto command = device->makeCommandBuffer("Rejected presentation", &error);
        REQUIRE(command);
        std::uint64_t pass = 0;
        REQUIRE(command->beginResourcePass(ALMetalResourcePlanning::Pass::render, pass, &error));
        REQUIRE(pass != 0);
        bool invoked = false;
        auto owner = std::make_shared<int>(23);
        std::weak_ptr<int> weak_owner = owner;
        REQUIRE(command->setPresentationWhenScheduled(
            [owner, &invoked] { invoked = *owner == 23; }, &error));
        owner.reset();
        const auto commits = ALMetalDevice::committedCommandBufferCount();
        CHECK_FALSE(command->commit(&error));
        CHECK_FALSE(command->isCommitted());
        CHECK(ALMetalDevice::committedCommandBufferCount() == commits);
        CHECK(weak_owner.expired());
        CHECK_FALSE(invoked);
        // Fixing the encoding error cannot resurrect the rejected presentation.
        REQUIRE(command->endResourcePass(pass, &error));
        REQUIRE(command->commitAndWait(&error));
        CHECK_FALSE(invoked);
    }

    SECTION("commit returns without waiting for native scheduling or completion")
    {
        id<MTLDevice> native_device = (__bridge id<MTLDevice>)device->nativeHandle();
        id<MTLSharedEvent> gate = [native_device newSharedEvent];
        REQUIRE(gate);
        struct SignalOnExit
        {
            id<MTLSharedEvent> event;
            ~SignalOnExit() { event.signaledValue = 1; }
        } signal{gate};
        auto command = device->makeCommandBuffer("Scheduled presentation ordering", &error);
        REQUIRE(command);
        id<MTLCommandBuffer> native_command =
            (__bridge id<MTLCommandBuffer>)command->nativeHandle();
        [native_command encodeWaitForEvent:gate value:1];
        auto token = command->completionToken();
        auto graph = command->resourceUsePlan();
        REQUIRE(token);
        REQUIRE(graph);
        const auto commits = ALMetalDevice::committedCommandBufferCount();
        auto owner = std::make_shared<int>(31);
        std::weak_ptr<int> weak_owner = owner;
        auto calls = std::make_shared<std::atomic<unsigned>>(0);
        auto result = std::make_shared<std::promise<std::pair<unsigned, bool>>>();
        auto ready = result->get_future();
        REQUIRE(command->setPresentationWhenScheduled([native_command, token, calls, result, owner]
        {
            ++*calls;
            result->set_value({static_cast<unsigned>(native_command.status),
                *owner == 31});
        }, &error));
        owner.reset();
        REQUIRE(command->commit(&error));
        // A shared-event dependency may defer native scheduling itself. The
        // caller must still return and be able to release that dependency.
        CHECK_FALSE(token->isComplete());
        gate.signaledValue = 1;
        REQUIRE(ready.wait_for(std::chrono::seconds(2)) == std::future_status::ready);
        const auto observed = ready.get();
        CHECK((observed.first == MTLCommandBufferStatusScheduled ||
               observed.first == MTLCommandBufferStatusCompleted));
        CHECK(observed.second);
        CHECK(calls->load() == 1);
        const auto stats = graph->stats();
        CHECK(stats.submitted);
        CHECK(stats.submission_serial != 0);
        CHECK(ALMetalDevice::committedCommandBufferCount() == commits + 1);
        CHECK_FALSE(command->setPresentationWhenScheduled([] {}, &error));
        CHECK_FALSE(command->commit(&error));
        gate.signaledValue = 1;
        REQUIRE(token->waitUntilCompleted(&error));
        const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(2);
        while (!weak_owner.expired() && std::chrono::steady_clock::now() < deadline)
            std::this_thread::yield();
        CHECK(weak_owner.expired());
        CHECK(calls->load() == 1);
    }

    SECTION("empty and duplicate registrations preserve the first hook")
    {
        auto command = device->makeCommandBuffer("One presentation per command", &error);
        REQUIRE(command);
        CHECK_FALSE(command->setPresentationWhenScheduled({}, &error));
        auto calls = std::make_shared<std::atomic<unsigned>>(0);
        auto duplicate_calls = std::make_shared<std::atomic<unsigned>>(0);
        REQUIRE(command->setPresentationWhenScheduled([calls] { ++*calls; }, &error));
        CHECK_FALSE(command->setPresentationWhenScheduled([duplicate_calls] { ++*duplicate_calls; }, &error));
        REQUIRE(command->commitAndWait(&error));
        const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(2);
        while (!calls->load() && std::chrono::steady_clock::now() < deadline)
            std::this_thread::yield();
        CHECK(calls->load() == 1);
        CHECK(duplicate_calls->load() == 0);
    }
}
