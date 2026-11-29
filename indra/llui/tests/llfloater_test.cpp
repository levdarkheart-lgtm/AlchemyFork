/**
 * @file llfloater_test.cpp
 * @brief Tests for floaters and the view that holds them
 *
 * $LicenseInfo:firstyear=2026&license=viewerlgpl$
 * Second Life Viewer Source Code
 * Copyright (C) 2026, Rye <rye@alchemyviewer.org>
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

#include "alxuidiagnostics.h"
#include "../llfloater.h"
#include "../llfloaterreg.h"
#include "../lluictrlfactory.h"

#include "alheadlessui_fixture.h"
#include "aluistatescope.h"

#include <catch2/catch_test_macros.hpp>

namespace
{
        struct TestFloater : public LLFloater
        {
            TestFloater(const LLFloater::Params& p) : LLFloater(LLSD(), p) {}
            using LLFloater::setInstanceName;
            using LLFloater::setKey;
        };

        struct TestView : public LLView
        {
            TestView(const LLView::Params& p) : LLView(p) {}
        };

    struct llfloater_data
    {
        ll_test::HeadlessUI& ui = ll_test::HeadlessUI::get();

        static LLFloaterView* floaterView()
        {
            LLFloaterView::Params p;
            p.name = "floater_view";
            p.rect = LLRect(0, 600, 800, 0);
            return LLUICtrlFactory::create<LLFloaterView>(p);
        }
    };

    // A floater view holds floaters and nothing else. Every loop over its
    // children treats a child as one, so anything else is refused at the
    // door rather than dereferenced later.
    TEST_CASE_METHOD(llfloater_data, "llfloater: a floater view refuses a child that is not a floater", "[llfloater]")
    {
        if (!ui.ok())
        {
            SKIP("no UI: LLUI_TEST_APP_DIR does not point at the source tree");
        }

        std::unique_ptr<LLFloaterView> fv(floaterView());
        ll_test::FloaterViewScope floater_view(fv.get());

        LLFloater::Params fp;
        fp.name = "floater";
        fp.rect = LLRect(0, 100, 200, 0);
        TestFloater* f = new TestFloater(fp);   // parents itself into gFloaterView
        CHECK(f->getParent() == fv.get());
        CHECK(fv->getChildCount() == 1);

        LLView::Params vp;
        vp.name = "plain";
        TestView* v = new TestView(vp);
        CHECK_FALSE(fv->addChild(v));
        CHECK(v->getParent() == nullptr);
        CHECK(fv->getChildCount() == 1);
        delete v;

        fv.reset();
    }

    void registerTestFloater(const std::string& name, const std::string& group)
    {
        LLFloaterReg::add(name, "floater_test_spinner.xml", [](const LLSD&)
        {
            LLFloater::Params params;
            params.name = "registry_test_floater";
            params.rect = LLRect(0, 100, 200, 0);
            return new TestFloater(params);
        }, group);
    }

    TEST_CASE_METHOD(llfloater_data, "llfloater: teardown keeps another group member with the same key", "[llfloater][floater_registry]")
    {
        if (!ui.ok())
        {
            SKIP("no UI: LLUI_TEST_APP_DIR does not point at the source tree");
        }

        std::unique_ptr<LLFloaterView> fv(floaterView());
        ll_test::FloaterViewScope floater_view(fv.get());
        registerTestFloater("registry_test_survivor", "registry_test_group");
        registerTestFloater("registry_test_closing", "registry_test_group");

        const LLSD key("session");
        auto* survivor = LLFloaterReg::getInstance("registry_test_survivor", key);
        auto* closing = LLFloaterReg::getInstance("registry_test_closing", LLSD("temporary"));
        REQUIRE(survivor);
        REQUIRE(closing);
        REQUIRE(closing != survivor);
        static_cast<TestFloater*>(closing)->setKey(key);

        const auto graveyard_before = LLMortician::graveyardCount();
        closing->closeFloater();

        CHECK(closing->isDead());
        CHECK(LLMortician::graveyardCount() == graveyard_before + 1);
        CHECK(LLFloaterReg::findInstance("registry_test_group", key) == survivor);
        CHECK(LLFloaterReg::getFloaterList("registry_test_group") == LLFloaterReg::instance_list_t{survivor});

        // Discard the test registrations before closing the fixture view.
        while (LLFloaterReg::removeInstance("registry_test_group", key))
        {
        }
        fv.reset();
        CHECK(LLMortician::graveyardCount() == graveyard_before);
    }

    TEST_CASE_METHOD(llfloater_data, "llfloater: deferred destruction keeps a new instance with the old key", "[llfloater][floater_registry]")
    {
        if (!ui.ok())
        {
            SKIP("no UI: LLUI_TEST_APP_DIR does not point at the source tree");
        }

        std::unique_ptr<LLFloaterView> fv(floaterView());
        ll_test::FloaterViewScope floater_view(fv.get());
        registerTestFloater("registry_test_replacement", "registry_test_replacement");
        const LLSD key("session");
        auto* closing = LLFloaterReg::getInstance("registry_test_replacement", key);
        REQUIRE(closing);

        closing->closeFloater();
        REQUIRE(closing->isDead());
        REQUIRE(LLFloaterReg::findInstance("registry_test_replacement", key) == nullptr);
        auto* replacement = LLFloaterReg::getInstance("registry_test_replacement", key);
        REQUIRE(replacement);
        REQUIRE(replacement != closing);
        LLMortician::updateClass();

        CHECK(LLFloaterReg::findInstance("registry_test_replacement", key) == replacement);
        CHECK(LLFloaterReg::destroyInstance("registry_test_replacement", key));
        CHECK_FALSE(LLFloaterReg::destroyInstance("registry_test_replacement", key));
        fv.reset();
    }

    TEST_CASE_METHOD(llfloater_data, "llfloater: keyed destruction keeps other instances sharing the key", "[llfloater][floater_registry]")
    {
        if (!ui.ok())
        {
            SKIP("no UI: LLUI_TEST_APP_DIR does not point at the source tree");
        }

        std::unique_ptr<LLFloaterView> fv(floaterView());
        ll_test::FloaterViewScope floater_view(fv.get());
        registerTestFloater("registry_test_keyed", "registry_test_keyed");
        const LLSD key("session");
        auto* closing = LLFloaterReg::getInstance("registry_test_keyed", key);
        auto* survivor = LLFloaterReg::getInstance("registry_test_keyed", LLSD("temporary"));
        REQUIRE(closing);
        REQUIRE(survivor);
        REQUIRE(survivor != closing);
        static_cast<TestFloater*>(survivor)->setKey(key);

        CHECK(LLFloaterReg::destroyInstance("registry_test_keyed", key));
        CHECK(LLFloaterReg::findInstance("registry_test_keyed", key) == survivor);
        CHECK(LLFloaterReg::getInstance("registry_test_keyed", key) == survivor);
        CHECK(LLFloaterReg::destroyInstance("registry_test_keyed", key));
        CHECK_FALSE(LLFloaterReg::destroyInstance("registry_test_keyed", key));
        fv.reset();
    }

    TEST_CASE_METHOD(llfloater_data, "llfloater: unregistered teardown does not create a list", "[llfloater][floater_registry]")
    {
        if (!ui.ok())
        {
            SKIP("no UI: LLUI_TEST_APP_DIR does not point at the source tree");
        }

        std::unique_ptr<LLFloaterView> fv(floaterView());
        ll_test::FloaterViewScope floater_view(fv.get());
        registerTestFloater("registry_test_uncreated", "registry_test_unused_group");

        const auto& absent = LLFloaterReg::getFloaterList("registry_test_unknown");
        REQUIRE(&LLFloaterReg::getFloaterList("registry_test_unused_group") == &absent);

        LLFloater::Params params;
        params.name = "test_unregistered_floater";
        params.rect = LLRect(0, 100, 200, 0);
        auto unregistered = std::make_unique<TestFloater>(params);
        unregistered->setInstanceName("registry_test_uncreated");
        LLFloaterReg::removeInstance(nullptr);
        LLFloaterReg::removeInstance(unregistered.get());
        CHECK(&LLFloaterReg::getFloaterList("registry_test_unused_group") == &absent);
        unregistered.reset();
        CHECK(&LLFloaterReg::getFloaterList("registry_test_unused_group") == &absent);
        fv.reset();
    }

    // Built from a tree the caller already holds rather than from the file
    // it would have been read from. A tool that keeps a file's layers in
    // memory, because they are being edited, has the tree that read would
    // have produced -- and going to the file for a second read of its own
    // builds the version the edit is not in. The name here is of no file,
    // so a build that reached for one could not succeed.
    TEST_CASE_METHOD(llfloater_data, "llfloater: buildFromXML builds from the tree it is given and reads no file", "[llfloater]")
    {
        if (!ui.ok())
        {
            SKIP("no UI: LLUI_TEST_APP_DIR does not point at the source tree");
        }

        std::unique_ptr<LLFloaterView> fv(floaterView());
        ll_test::FloaterViewScope floater_view(fv.get());

        const std::string xml =
            "<floater name=\"built\" title=\"Held in memory\" width=\"123\" height=\"45\"/>";
        LLXMLNodePtr root;
        REQUIRE(LLXMLNode::parseBuffer(xml.data(), (U32)xml.size(), root));

        LLFloater::Params fp;
        fp.name = "shell";
        fp.rect = LLRect(0, 10, 10, 0);
        TestFloater* f = new TestFloater(fp);
        CHECK(f->buildFromXML(root, "floater_of_no_file.xml"));
        CHECK(f->getRect().getWidth() == 123);
        CHECK(f->getTitle() == std::string("Held in memory"));

        fv.reset();
    }

    // A floater's strings are parameters written as elements, and every
    // file has several: the parser reads each into the block and takes it
    // out of the tree so the factory, which builds what is left as child
    // widgets, never sees it. Taking one out is a removal from a run of
    // same-named siblings, which has to work from anywhere in the run --
    // it once worked only from wherever multimap::find happened to land,
    // and the string it missed reached the factory as a widget it could
    // not build. Panel strings under a nested panel are the same case one
    // level down.
    TEST_CASE_METHOD(llfloater_data, "llfloater: buildFromXML reads every string element and takes each out of the tree", "[llfloater]")
    {
        if (!ui.ok())
        {
            SKIP("no UI: LLUI_TEST_APP_DIR does not point at the source tree");
        }

        std::unique_ptr<LLFloaterView> fv(floaterView());
        ll_test::FloaterViewScope floater_view(fv.get());

        const std::string xml =
            "<floater name=\"strings\" width=\"200\" height=\"100\">"
            "<floater.string name=\"a\">A</floater.string>"
            "<string name=\"b\">B</string>"
            "<string name=\"c\">C</string>"
            "<string name=\"d\">D</string>"
            "<panel name=\"inner\" width=\"100\" height=\"50\">"
            "<panel.string name=\"e\">E</panel.string>"
            "<panel.string name=\"f\">F</panel.string>"
            "<panel.string name=\"g\">G</panel.string>"
            "</panel>"
            "</floater>";
        LLXMLNodePtr root;
        REQUIRE(LLXMLNode::parseBuffer(xml.data(), (U32)xml.size(), root));

        LLFloater::Params fp;
        fp.name = "shell";
        fp.rect = LLRect(0, 10, 10, 0);
        TestFloater* f = new TestFloater(fp);

        ALXUIDiagnostics sink;
        CHECK(f->buildFromXML(root, "floater_of_no_file.xml"));
        UNSCOPED_INFO("nothing reached the factory that it could not build");
        CHECK(sink.count(ALXUIDiagnostics::Kind::CreateFailed) == (size_t)0);

        for (const char* name : { "a", "b", "c", "d" })
        {
            std::string upper(name);
            upper[0] = (char)toupper(upper[0]);
            CAPTURE(name);
            REQUIRE(f->getString(name) == upper);
        }
        LLPanel* inner = f->findChild<LLPanel>("inner");
        REQUIRE(inner != nullptr);
        for (const char* name : { "e", "f", "g" })
        {
            std::string upper(name);
            upper[0] = (char)toupper(upper[0]);
            CAPTURE(name);
            REQUIRE(inner->getString(name) == upper);
        }

        // The strings were taken out of the tree; the panel is what is left.
        CHECK(root->getChildCount() == 1u);
        LLXMLNodePtr panel_node;
        REQUIRE(root->getChild("panel", panel_node));
        CHECK(panel_node->getChildCount() == 0u);

        fv.reset();
    }
}
