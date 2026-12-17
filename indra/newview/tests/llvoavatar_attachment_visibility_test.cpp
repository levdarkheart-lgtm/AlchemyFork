/**
 * @file llvoavatar_attachment_visibility_test.cpp
 * @brief Execute the production attachment query against the original expression.
 * $LicenseInfo:firstyear=2026&license=viewerlgpl$
 * Copyright (C) 2026, Alchemy Viewer Project
 * Licensed under the GNU Lesser General Public License version 2.1 only.
 * $/LicenseInfo$
 */
#include <catch2/catch_test_macros.hpp>
#include <algorithm>
#include <utility>
#include <vector>

namespace AttachmentVisibilityFixture
{
constexpr int RLV_BHVR_SETCAM_AVDIST = 1;
namespace RlvActions
{
bool active = false;
bool hasBehaviour(int) { return active; }
}

enum class Query { self, mute, complex, slow, visual, impostor, control_impostor, appearance, needs };
using Event = std::pair<unsigned, Query>;
using Trace = std::vector<Event>;

struct AvatarQueries
{
    enum VisualMuteSettings { AV_RENDER_NORMALLY, AV_DO_NOT_RENDER, AV_ALWAYS_RENDER };
    enum AvatarOverallAppearance { AOA_NORMAL, AOA_JELLYDOLL, AOA_INVISIBLE };
    inline static bool sLimitNonImpostors = false;
    VisualMuteSettings mVisuallyMuteSetting = AV_RENDER_NORMALLY;
    bool mIsControlAvatar = false;
    int mUpdatePeriod = 1;
    bool self = false, mute = false, complex = false, slow = false;
    bool jellyImpostors = false;
    mutable bool mNeedsImpostorUpdate = false;
    mutable unsigned complexityQueries = 0;
    unsigned silhouetteTransitionQuery = 0;
    AvatarQueries* attached = nullptr;
    Trace* trace = nullptr;
    unsigned id = 0;
    virtual ~AvatarQueries() = default;

    void record(Query query) const { if (trace) trace->emplace_back(id, query); }
    bool isSelf() const { record(Query::self); return self; }
    bool isInMuteList() const { record(Query::mute); return mute; }
    bool isTooComplex() const
    {
        record(Query::complex);
        ++complexityQueries;
        // Model the real-clock RLVa query crossing its refresh boundary
        // between repeated queries in the same original expression.
        if (RlvActions::active && silhouetteTransitionQuery &&
            complexityQueries >= silhouetteTransitionQuery)
        {
            mNeedsImpostorUpdate = true;
            return true;
        }
        return complex;
    }
    bool isTooSlow() const { record(Query::slow); return slow; }
    bool needsImpostorUpdate() const { record(Query::needs); return mNeedsImpostorUpdate; }
    bool isVisuallyMuted()
    {
        record(Query::visual);
        if (isSelf() || mVisuallyMuteSetting == AV_ALWAYS_RENDER) return false;
        if (mVisuallyMuteSetting == AV_DO_NOT_RENDER) return jellyImpostors;
        if (isInMuteList()) return true;
        if (mIsControlAvatar) return isTooSlow();
        return isTooComplex() || isTooSlow();
    }
    virtual bool isImpostor()
    {
        record(Query::impostor);
        return isVisuallyMuted() || (sLimitNonImpostors && mUpdatePeriod > 1);
    }
    AvatarOverallAppearance getOverallAppearance() const
    {
        record(Query::appearance);
        if (isSelf()) return AOA_NORMAL;
        if (isInMuteList()) return AOA_INVISIBLE;
        if (mVisuallyMuteSetting == AV_ALWAYS_RENDER) return AOA_NORMAL;
        if (mVisuallyMuteSetting == AV_DO_NOT_RENDER) return AOA_JELLYDOLL;
        if (isTooComplex() || isTooSlow()) return AOA_JELLYDOLL;
        return AOA_NORMAL;
    }
    bool originalExpression(bool impostor_render)
    {
        return ((!impostor_render && isImpostor())
                || isInMuteList()
                || (AOA_JELLYDOLL == getOverallAppearance() && !needsImpostorUpdate()));
    }
};

// Compile the actual method definition in both supported preprocessor states.
// The fake owners expose query results and calls; no viewer or render backend
// is replaced or required by this CPU fixture.
#pragma push_macro("JELLYDOLLS_SHOULD_IMPOSTOR")
#undef JELLYDOLLS_SHOULD_IMPOSTOR
#define JELLYDOLLS_SHOULD_IMPOSTOR
namespace JellyImpostors
{
struct LLVOAvatar : AvatarQueries
{
    LLVOAvatar() { jellyImpostors = true; }
    bool shouldCullAttachment(bool impostor_render);
};
#include "../llvoavatar_attachment_visibility.inl"
}
#undef JELLYDOLLS_SHOULD_IMPOSTOR
namespace NoJellyImpostors
{
struct LLVOAvatar : AvatarQueries
{
    bool shouldCullAttachment(bool impostor_render);
};
#include "../llvoavatar_attachment_visibility.inl"
}
#pragma pop_macro("JELLYDOLLS_SHOULD_IMPOSTOR")

template<class Avatar> struct LLControlAvatar : Avatar
{
    LLControlAvatar() { this->mIsControlAvatar = true; }
    bool isImpostor() override
    {
        this->record(Query::control_impostor);
        if (this->attached) return this->attached->isImpostor();
        return Avatar::isImpostor();
    }
};

template<class Avatar> void truthTable()
{
    for (unsigned bits = 0; bits < (1u << 13); ++bits)
    {
        for (auto policy : {AvatarQueries::AV_RENDER_NORMALLY,
                            AvatarQueries::AV_DO_NOT_RENDER,
                            AvatarQueries::AV_ALWAYS_RENDER})
        {
            const auto bit = [bits](unsigned at) { return bool(bits & (1u << at)); };
            Avatar normal_reference, normal_actual, attached_reference, attached_actual;
            LLControlAvatar<Avatar> control_reference, control_actual;
            const bool control = bit(7), impostor_render = bit(11);
            auto& reference = control ? static_cast<Avatar&>(control_reference) : normal_reference;
            auto& actual = control ? static_cast<Avatar&>(control_actual) : normal_actual;
            Trace expected_trace, actual_trace;
            expected_trace.reserve(32);
            actual_trace.reserve(32);
            reference.trace = attached_reference.trace = &expected_trace;
            actual.trace = attached_actual.trace = &actual_trace;
            attached_reference.id = attached_actual.id = 1;
            for (auto* owner : {&reference, &actual})
            {
                owner->self = bit(0);
                owner->mute = bit(1);
                owner->complex = bit(2);
                owner->slow = bit(3);
                owner->mUpdatePeriod = bit(5) ? 2 : 1;
                owner->mNeedsImpostorUpdate = bit(6);
                owner->mVisuallyMuteSetting = policy;
            }
            AvatarQueries::sLimitNonImpostors = bit(4);
            for (auto* owner : {&attached_reference, &attached_actual})
            {
                owner->mUpdatePeriod = bit(9) ? 2 : 1;
                owner->mute = bit(10);
            }
            if (bit(8))
            {
                reference.attached = &attached_reference;
                actual.attached = &attached_actual;
            }
            RlvActions::active = bit(12);
            const bool expected = reference.originalExpression(impostor_render);
            const bool result = actual.shouldCullAttachment(impostor_render);
            CAPTURE(bits, policy, actual.jellyImpostors);
            CHECK(result == expected);
            if (control || impostor_render || RlvActions::active)
            {
                // Exceptional paths retain exact virtual dispatch, call count
                // and order, including queries on attached control-avatar owners.
                CHECK(actual_trace == expected_trace);
            }
        }
    }
    RlvActions::active = false;
}

template<class Avatar> void clockTransition()
{
    for (bool impostor_render : {false, true})
    {
        Avatar reference, actual;
        Trace expected_trace, actual_trace;
        reference.trace = &expected_trace;
        actual.trace = &actual_trace;
        reference.silhouetteTransitionQuery = actual.silhouetteTransitionQuery = impostor_render ? 1 : 2;
        AvatarQueries::sLimitNonImpostors = false;
        RlvActions::active = true;
        CHECK_FALSE(reference.originalExpression(impostor_render));
        CHECK_FALSE(actual.shouldCullAttachment(impostor_render));
        CHECK(actual.mNeedsImpostorUpdate);
        CHECK(actual_trace == expected_trace);
        const auto appearance = std::find(actual_trace.begin(), actual_trace.end(), Event{0, Query::appearance});
        const auto needs = std::find(actual_trace.begin(), actual_trace.end(), Event{0, Query::needs});
        REQUIRE(appearance != actual_trace.end());
        REQUIRE(needs != actual_trace.end());
        CHECK(appearance < needs);
    }
    RlvActions::active = false;
}

template<class Avatar> void liveInputs()
{
    Avatar reference, actual;
    Trace expected_trace, actual_trace;
    reference.trace = &expected_trace;
    actual.trace = &actual_trace;
    AvatarQueries::sLimitNonImpostors = true;
    RlvActions::active = false;
    CHECK_FALSE(reference.originalExpression(false));
    CHECK_FALSE(actual.shouldCullAttachment(false));
    CHECK(actual_trace.size() < expected_trace.size());
    CHECK(std::count(actual_trace.begin(), actual_trace.end(), Event{0, Query::mute}) == 1);
    CHECK(std::count(actual_trace.begin(), actual_trace.end(), Event{0, Query::complex}) == 1);
    CHECK(std::count(actual_trace.begin(), actual_trace.end(), Event{0, Query::slow}) == 1);
    CHECK(std::count(expected_trace.begin(), expected_trace.end(), Event{0, Query::mute}) == 3);
    CHECK(std::count(expected_trace.begin(), expected_trace.end(), Event{0, Query::complex}) == 2);
    CHECK(std::count(expected_trace.begin(), expected_trace.end(), Event{0, Query::slow}) == 2);
    CHECK(std::none_of(actual_trace.begin(), actual_trace.end(), [](const Event& event)
        { return event.second == Query::impostor || event.second == Query::appearance; }));

    // Consecutive calls represent another attachment/view in the same frame.
    // Change live mute, cost/friend-policy results and impostor state in between.
    for (unsigned change = 0; change < 8; ++change)
    {
        for (auto* owner : {&reference, &actual})
        {
            owner->mute = change == 0;
            owner->complex = change == 2;
            owner->slow = change == 4;
            owner->mUpdatePeriod = change == 6 ? 2 : 1;
        }
        const bool expected = reference.originalExpression(false);
        CHECK(expected == (change % 2 == 0));
        CHECK(actual.shouldCullAttachment(false) == expected);
    }
    reference.mVisuallyMuteSetting = actual.mVisuallyMuteSetting = AvatarQueries::AV_DO_NOT_RENDER;
    CHECK(actual.shouldCullAttachment(false) == reference.originalExpression(false));
    CHECK(actual.shouldCullAttachment(false));
    // Impostor publication can remove the need for an update between calls.
    reference.mNeedsImpostorUpdate = actual.mNeedsImpostorUpdate = true;
    CHECK(actual.shouldCullAttachment(false) == reference.originalExpression(false));
    CHECK(actual.shouldCullAttachment(false) == actual.jellyImpostors);
    reference.mVisuallyMuteSetting = actual.mVisuallyMuteSetting = AvatarQueries::AV_ALWAYS_RENDER;
    CHECK(actual.shouldCullAttachment(false) == reference.originalExpression(false));
    CHECK_FALSE(actual.shouldCullAttachment(false));
}
}

TEST_CASE("Attachment cull factoring matches the original query truth table in both jelly modes",
          "[avatar][attachment-visibility]")
{
    AttachmentVisibilityFixture::truthTable<AttachmentVisibilityFixture::JellyImpostors::LLVOAvatar>();
    AttachmentVisibilityFixture::truthTable<AttachmentVisibilityFixture::NoJellyImpostors::LLVOAvatar>();
}

TEST_CASE("Attachment cull preserves RLVa appearance query before impostor update state",
          "[avatar][attachment-visibility]")
{
    AttachmentVisibilityFixture::clockTransition<AttachmentVisibilityFixture::JellyImpostors::LLVOAvatar>();
    AttachmentVisibilityFixture::clockTransition<AttachmentVisibilityFixture::NoJellyImpostors::LLVOAvatar>();
}

TEST_CASE("Attachment cull removes repeated ordinary queries while observing each call's inputs",
          "[avatar][attachment-visibility]")
{
    AttachmentVisibilityFixture::liveInputs<AttachmentVisibilityFixture::JellyImpostors::LLVOAvatar>();
    AttachmentVisibilityFixture::liveInputs<AttachmentVisibilityFixture::NoJellyImpostors::LLVOAvatar>();
}
