/** CPU-only production handoff/reentry invariants; no device/display claim. */
#include "../almetalsurfacehandoff.h"
#include "../almetalpairedpresentationpolicy.h"
#include <catch2/catch_test_macros.hpp>
#include <algorithm>
#include <atomic>
#include <cstdint>
#include <thread>

namespace
{
struct Consumer
{
    std::atomic<unsigned>& destroyed;
    explicit Consumer(std::atomic<unsigned>& count) : destroyed(count) {}
    ~Consumer() { ++destroyed; }
};
struct Pair
{
    std::shared_ptr<Consumer> consumer;
    std::atomic<unsigned>& destroyed;
    unsigned id;
    bool retired = false;
    Pair(unsigned value, std::atomic<unsigned>& owners, std::shared_ptr<Consumer> lease)
        : consumer(std::move(lease)), destroyed(owners), id(value) {}
    ~Pair() { retire(); ++destroyed; }
    void retire() { if (!retired) { retired = true; consumer.reset(); } }
};
using Mailbox = ALMetalSurfaceCallbacks::MainOwnerHandoff<Pair, 2>;
}

TEST_CASE("Native pair issue permits same-pair and other-pair callback reentry",
          "[surface-handoff]")
{
    std::mutex state, event, other_event;
    unsigned preparations = 0, issues = 0;
    bool other_callback = false;
    const auto value = ALMetalSurfaceCallbacks::prepareThenIssue(state, event,
        [&] { ++preparations; return 42; }, [&](int prepared) {
            ++issues;
            // Same-pair native callback can take both application locks.
            std::unique_lock own_state(state, std::try_to_lock);
            std::unique_lock own_event(event, std::try_to_lock);
            CHECK(own_state.owns_lock()); CHECK(own_event.owns_lock());
            if (own_event.owns_lock()) own_event.unlock();
            if (own_state.owns_lock()) own_state.unlock();
            // The captured owner hang involved another pair's CA callback,
            // with a different event mutex but the same Surface state mutex.
            std::thread callback([&] {
                std::unique_lock shared_state(state, std::try_to_lock);
                std::unique_lock separate_event(other_event, std::try_to_lock);
                other_callback = shared_state.owns_lock() && separate_event.owns_lock();
            });
            callback.join();
            return prepared + 1;
        });
    CHECK(preparations == 1); CHECK(issues == 1);
    CHECK(other_callback); CHECK(value == 43);
}

TEST_CASE("Completion publishes two pairs and releases its scheduler before the main drain",
          "[surface-handoff]")
{
    Mailbox mailbox;
    std::atomic<unsigned> consumers{0}, owners{0};
    auto first = std::make_shared<Pair>(1, owners, std::make_shared<Consumer>(consumers));
    auto second = std::make_shared<Pair>(2, owners, std::make_shared<Consumer>(consumers));
    auto third = std::make_shared<Pair>(3, owners, std::make_shared<Consumer>(consumers));
    bool scheduler_released = false;
    bool first_published = false, second_published = false, duplicate_rejected = false;
    std::thread completion([&] {
        first_published = mailbox.publish(first);
        duplicate_rejected = !mailbox.publish(first); // A free slot still exists.
        second_published = mailbox.publish(second);
        scheduler_released = true; // Later MTL completion handlers may run now.
    });
    completion.join();
    CHECK(first_published); CHECK(second_published); CHECK(duplicate_rejected);
    CHECK(scheduler_released); CHECK(consumers == 0);
    CHECK_FALSE(mailbox.publish(third)); // Hard capacity, no growing queue.
    first.reset(); second.reset();
    CHECK(owners == 0); CHECK(consumers == 0);
    auto ready = mailbox.take();
    REQUIRE(ready[0]); REQUIRE(ready[1]);
    CHECK(ready[0]->id == 1); CHECK(ready[1]->id == 2);
    ready[0]->retire(); ready[0]->retire(); ready[1]->retire();
    CHECK(consumers == 2); CHECK(owners == 0);
    ready = {}; CHECK(owners == 2);
    third.reset(); CHECK(owners == 3); CHECK(consumers == 3);
    const auto empty = mailbox.take(); CHECK_FALSE(empty[0]); CHECK_FALSE(empty[1]);
}

TEST_CASE("Handoff cancellation stops late publication and abandons owners exactly once",
          "[surface-handoff]")
{
    Mailbox mailbox;
    std::atomic<unsigned> consumers{0}, owners{0};
    auto queued = std::make_shared<Pair>(1, owners, std::make_shared<Consumer>(consumers));
    REQUIRE(mailbox.publish(queued)); queued.reset();
    auto cancelled = mailbox.stop();
    REQUIRE(cancelled[0]); CHECK_FALSE(cancelled[1]);
    CHECK(consumers == 0); CHECK(owners == 0);
    cancelled[0]->retire(); cancelled[0]->retire(); CHECK(consumers == 1);
    cancelled = {}; CHECK(owners == 1);
    auto late = std::make_shared<Pair>(2, owners, std::make_shared<Consumer>(consumers));
    CHECK_FALSE(mailbox.publish(late));
    late.reset(); CHECK(owners == 2); CHECK(consumers == 2);
    const auto empty = mailbox.stop(); CHECK_FALSE(empty[0]); CHECK_FALSE(empty[1]);
    CHECK_FALSE(mailbox.publish({}));
}

TEST_CASE("Main drawable acquisition can await older completion without a main dispatch dependency",
          "[surface-handoff]")
{
    Mailbox mailbox;
    std::atomic<unsigned> consumers{0}, owners{0};
    auto pair = std::make_shared<Pair>(1, owners, std::make_shared<Consumer>(consumers));
    const auto token = mailbox.progressToken();
    bool published = false, scheduler_released = false;
    std::thread completion([&] {
        published = mailbox.publish(pair);
        scheduler_released = true;
    });
    CHECK(mailbox.waitForProgress(token, std::chrono::milliseconds(1000)));
    completion.join();
    CHECK(published); CHECK(scheduler_released);
    auto ready = mailbox.take(); REQUIRE(ready[0]);
    pair.reset(); ready = {}; CHECK(consumers == 1); CHECK(owners == 1);
    const auto unchanged = mailbox.progressToken();
    CHECK_FALSE(mailbox.waitForProgress(unchanged, std::chrono::milliseconds(1)));
    mailbox.notifyProgress();
    CHECK(mailbox.waitForProgress(unchanged, std::chrono::milliseconds(1)));
    const auto stopped = mailbox.progressToken(); mailbox.stop();
    CHECK(mailbox.waitForProgress(stopped, std::chrono::milliseconds(1)));
}

TEST_CASE("Main issue rechecks cancellation and preserves chronological finite tails",
          "[surface-handoff]")
{
    std::mutex state, first_event, second_event;
    std::uint64_t epoch = 1;
    ALMetalPairedPresentationPolicy timeline;
    double reserved_tail = 0.;
    struct Prepared { bool current; ALMetalPairedPresentationPolicy::Deadlines deadlines; };
    const auto prepare = [&](std::uint64_t pair_epoch) {
        Prepared value{pair_epoch == epoch, {}};
        if (value.current)
        {
            timeline.previous_real_deadline = std::max(timeline.previous_real_deadline, reserved_tail);
            value.current = timeline.plan(100., .02, value.deadlines);
            if (value.current) reserved_tail = value.deadlines.real;
        }
        return value;
    };
    ALMetalPairedPresentationPolicy::Deadlines first, second;
    ALMetalSurfaceCallbacks::prepareThenIssue(state, first_event,
        [&] { return prepare(1); }, [&](Prepared value) { REQUIRE(value.current); first = value.deadlines; });
    ALMetalSurfaceCallbacks::prepareThenIssue(state, second_event,
        [&] { return prepare(1); }, [&](Prepared value) { REQUIRE(value.current); second = value.deadlines; });
    CHECK(second.generated >= first.real + .02);
    CHECK(second.real <= 100. + timeline.maximum_future_lead);
    // Completion may enqueue before a toggle/resize/destruction. Its late main
    // drain must reject that old epoch and retain the already-issued tail.
    { std::lock_guard lock(state); ++epoch; timeline.reset(); }
    const auto before_cancel = reserved_tail;
    bool native_called = false;
    ALMetalSurfaceCallbacks::prepareThenIssue(state, first_event,
        [&] { return prepare(1); }, [&](Prepared value) { if (value.current) native_called = true; });
    CHECK_FALSE(native_called); CHECK(reserved_tail == before_cancel);
    ALMetalSurfaceCallbacks::prepareThenIssue(state, second_event,
        [&] { return prepare(2); }, [&](Prepared value) { REQUIRE(value.current); CHECK(value.deadlines.generated > before_cancel); });
}
