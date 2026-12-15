/** CPU production transaction checks; not a GPU/display performance claim. */
#include "../almetaluisubmissiontransaction.h"
#include <catch2/catch_test_macros.hpp>
#include <array>
#include <memory>
#include <stdexcept>
#include <vector>

TEST_CASE("UI producer commits and settles before either drawable is acquired",
          "[ui-submission-transaction]")
{
    std::vector<unsigned> order;
    unsigned submitted = 0, abandoned = 0, producer = 0, copies = 0;
    {
        ALMetalUISubmissionTransaction transaction{[&](bool committed) {
            if (committed) { ++submitted; order.push_back(2); } else ++abandoned;
        }};
        const bool complete = transaction.commitBeforeDrawableWork([&] {
            ++producer; order.push_back(1); return true;
        }, [&] {
            // This models the captured acquire refusing to return until the
            // already-encoded producer has actually been submitted/settled.
            REQUIRE(producer == 1); REQUIRE(submitted == 1);
            order.push_back(3); // Generated drawable acquisition.
            REQUIRE(submitted == 1); order.push_back(4); // Real acquisition.
            ++copies; order.push_back(5); return true;
        });
        REQUIRE(complete);
        transaction.markCommitted(); // A second settlement is forbidden.
    }
    CHECK((order == std::vector<unsigned>{1,2,3,4,5}));
    CHECK(producer == 1); CHECK(copies == 1);
    CHECK(submitted == 1); CHECK(abandoned == 0);
}

TEST_CASE("Failed second UI phase cannot abandon a committed producer",
          "[ui-submission-transaction]")
{
    // Fail at generated acquire, real acquire, copy encode, or copy submit.
    for (unsigned failure = 0; failure != 4; ++failure)
    {
        CAPTURE(failure);
        unsigned submitted = 0, abandoned = 0, copies_abandoned = 0;
        unsigned steps = 0;
        {
            ALMetalUISubmissionTransaction transaction{[&](bool committed) {
                committed ? ++submitted : ++abandoned;
            }};
            CHECK_FALSE(transaction.commitBeforeDrawableWork([] { return true; }, [&] {
                REQUIRE(submitted == 1);
                for (unsigned step = 0; step != 4; ++step)
                {
                    ++steps;
                    if (step == failure) { ++copies_abandoned; return false; }
                }
                return true;
            }));
        }
        CHECK(steps == failure + 1); CHECK(copies_abandoned == 1);
        CHECK(submitted == 1); CHECK(abandoned == 0);
    }
}

TEST_CASE("Producer failure and exception settle exactly the actual commit result",
          "[ui-submission-transaction]")
{
    unsigned submitted = 0, abandoned = 0, drawable_attempts = 0;
    {
        ALMetalUISubmissionTransaction transaction{[&](bool committed) {
            committed ? ++submitted : ++abandoned;
        }};
        CHECK_FALSE(transaction.commitBeforeDrawableWork([] { return false; }, [&] {
            ++drawable_attempts; return true;
        }));
    }
    CHECK(submitted == 0); CHECK(abandoned == 1); CHECK(drawable_attempts == 0);
    CHECK_THROWS_AS(([&] {
        ALMetalUISubmissionTransaction transaction{[&](bool committed) {
            committed ? ++submitted : ++abandoned;
        }};
        transaction.commitBeforeDrawableWork([] { return true; }, []() -> bool {
            throw std::runtime_error("copy-stage allocation failure");
        });
    }()), std::runtime_error);
    CHECK(submitted == 1); CHECK(abandoned == 1);
}

TEST_CASE("Copy command retains pooled consumers beyond producer completion",
          "[ui-submission-transaction]")
{
    unsigned destroyed = 0, submitted = 0, abandoned = 0;
    auto snapshot = std::shared_ptr<unsigned>(new unsigned(42), [&](unsigned* value) {
        delete value; ++destroyed;
    });
    auto producer_owner = snapshot;
    std::shared_ptr<unsigned> copy_owner, presentation_owner;
    {
        ALMetalUISubmissionTransaction transaction{[&](bool committed) {
            committed ? ++submitted : ++abandoned;
        }};
        const bool complete = transaction.commitBeforeDrawableWork([] { return true; }, [&] {
            REQUIRE(submitted == 1);
            producer_owner.reset(); // Actual first GPU completion can retire now.
            CHECK(destroyed == 0);
            copy_owner = snapshot; // Actual copy command retainUntilCompletion.
            presentation_owner = snapshot;
            return true;
        });
        REQUIRE(complete);
    }
    snapshot.reset(); CHECK(destroyed == 0);
    copy_owner.reset(); CHECK(destroyed == 0);
    presentation_owner.reset(); CHECK(destroyed == 1);
    CHECK(submitted == 1); CHECK(abandoned == 0);
}
