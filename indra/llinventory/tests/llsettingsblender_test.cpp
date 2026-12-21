/**
 * @file llsettingsblender_test.cpp
 * @brief Keep settings blenders alive through completion callbacks and their callers.
 *
 * $LicenseInfo:firstyear=2026&license=viewerlgpl$
 * Second Life Viewer Source Code
 * Copyright (C) 2026, Linden Research, Inc.
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation;
 * version 2.1 of the License only.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA  02110-1301  USA
 * $/LicenseInfo$
 */

#include "linden_common.h"

#include "../llsettingssky.h"

#include <catch2/catch_test_macros.hpp>

namespace
{
    class BlenderTestSky final : public LLSettingsSky
    {
    public:
        BlenderTestSky() : LLSettingsSky(llsd_clone(LLSettingsSky::defaults())) {}

        ptr_t buildClone() override { return std::make_shared<BlenderTestSky>(); }
    };

    struct BlenderLifetime
    {
        bool destroyed = false;
        U32 completions = 0;
    };

    template <class Base>
    class TrackedBlender final : public Base
    {
    public:
        template <class... Args>
        TrackedBlender(BlenderLifetime& lifetime, Args&&... args)
            : Base(std::forward<Args>(args)...), mLifetime(lifetime) {}

        ~TrackedBlender() override { mLifetime.destroyed = true; }

    private:
        BlenderLifetime& mLifetime;
    };

    struct BlendSettings
    {
        std::shared_ptr<BlenderTestSky> initial = std::make_shared<BlenderTestSky>();
        std::shared_ptr<BlenderTestSky> target = std::make_shared<BlenderTestSky>();
        std::shared_ptr<BlenderTestSky> final = std::make_shared<BlenderTestSky>();

        BlendSettings()
        {
            initial->setCloudShadow(0.2f);
            final->setCloudShadow(0.8f);
        }
    };

    template <class Blender>
    void release_on_completion(std::shared_ptr<Blender>& owner, BlenderLifetime& lifetime)
    {
        owner->setOnFinished([&owner, &lifetime](LLSettingsBlender::ptr_t completed)
        {
            ++lifetime.completions;
            CHECK(completed.get() == owner.get());
            owner.reset();
            CHECK_FALSE(lifetime.destroyed);
        });
    }

    TEST_CASE("llsettingsblender: completion keeps setBlendFactor alive after its last owner releases it",
              "[llsettingsblender]")
    {
        BlendSettings settings;
        BlenderLifetime lifetime;
        auto owner = std::make_shared<TrackedBlender<LLSettingsBlender>>(
            lifetime, settings.target, settings.initial, settings.final);
        release_on_completion(owner, lifetime);

        // A strong copy would hide the defect. An external weak pointer would
        // also keep make_shared's allocation alive after the destructor, masking ASan's check.
        LLSettingsBlender* raw = owner.get();
        CHECK(raw->setBlendFactor(1.0) == 1.0);

        CHECK_FALSE(owner);
        CHECK(lifetime.destroyed);
        CHECK(lifetime.completions == 1);
        CHECK(settings.target->getCloudShadow() == settings.final->getCloudShadow());
    }

    TEST_CASE("llsettingsblender: completion keeps update alive through its final target update",
              "[llsettingsblender]")
    {
        BlendSettings settings;
        BlenderLifetime lifetime;
        auto owner = std::make_shared<TrackedBlender<LLSettingsBlender>>(
            lifetime, settings.target, settings.initial, settings.final);
        release_on_completion(owner, lifetime);

        LLSettingsBlender* raw = owner.get();
        raw->update(1.0);

        CHECK_FALSE(owner);
        CHECK(lifetime.destroyed);
        CHECK(lifetime.completions == 1);
        CHECK_FALSE(settings.target->isDirty());
        CHECK(settings.target->getCloudShadow() == settings.final->getCloudShadow());
    }

    TEST_CASE("llsettingsblender: timed completion can release its last owner without another member access",
              "[llsettingsblender]")
    {
        BlendSettings settings;
        BlenderLifetime lifetime;
        auto owner = std::make_shared<TrackedBlender<LLSettingsBlenderTimeDelta>>(
            lifetime, settings.target, settings.initial, settings.final, LLSettingsBase::Seconds(1.0));
        std::weak_ptr<LLSettingsBlender> weak = owner;
        release_on_completion(owner, lifetime);

        LLSettingsBlenderTimeDelta* raw = owner.get();
        CHECK_FALSE(raw->applyTimeDelta(LLSettingsBase::Seconds(1.1)));

        CHECK_FALSE(owner);
        CHECK(weak.expired());
        CHECK(lifetime.destroyed);
        CHECK(lifetime.completions == 1);
        CHECK(settings.target->getCloudShadow() == settings.final->getCloudShadow());
    }

    TEST_CASE("llsettingsblender: ordinary updates interpolate without completing early",
              "[llsettingsblender]")
    {
        BlendSettings settings;
        BlenderLifetime lifetime;
        auto owner = std::make_shared<TrackedBlender<LLSettingsBlender>>(
            lifetime, settings.target, settings.initial, settings.final);
        owner->setOnFinished([&lifetime](LLSettingsBlender::ptr_t) { ++lifetime.completions; });

        owner->update(0.5);

        CHECK_FALSE(lifetime.destroyed);
        CHECK(lifetime.completions == 0);
        CHECK(settings.target->getCloudShadow() == 0.5f);
        CHECK_FALSE(settings.target->isDirty());
    }

    class ConstructorBlender final : public LLSettingsBlender
    {
    public:
        ConstructorBlender(const LLSettingsBase::ptr_t& target,
                           const LLSettingsBase::ptr_t& initial,
                           const LLSettingsBase::ptr_t& final)
            : LLSettingsBlender(target, initial, final)
        {
            // Mirrors the looping environment blender's below-completion constructor call.
            setBlendFactor(0.999);
        }
    };

    TEST_CASE("llsettingsblender: below-completion constructor initialization does not need a shared owner",
              "[llsettingsblender]")
    {
        BlendSettings settings;
        std::shared_ptr<ConstructorBlender> blender;

        REQUIRE_NOTHROW(blender = std::make_shared<ConstructorBlender>(
            settings.target, settings.initial, settings.final));

        REQUIRE(blender);
        CHECK(settings.target->getCloudShadow() > settings.initial->getCloudShadow());
        CHECK(settings.target->getCloudShadow() < settings.final->getCloudShadow());
    }
}
