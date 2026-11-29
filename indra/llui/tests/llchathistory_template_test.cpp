/**
 * @file llchathistory_template_test.cpp
 * @brief Layered chat template instances and text emptiness.
 *
 * $LicenseInfo:firstyear=2026&license=viewerlgpl$
 * Alchemy Viewer Source Code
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

#include "alheadlessui_fixture.h"
#include "alxmllayermerge.h"
#include "llpanel.h"
#include "lltextbox.h"
#include "lltexteditor.h"
#include "lluictrlfactory.h"
#include "namedtempfile.h"

#include <catch2/catch_test_macros.hpp>

#include <fstream>
#include <memory>

namespace
{
    class ChatTemplateReads final : public ALXmlMergeObserver
    {
    public:
        ChatTemplateReads() : mPrevious(ALXmlLayerMerge::defaultObserver())
        {
            ALXmlLayerMerge::setDefaultObserver(this);
        }

        ~ChatTemplateReads() override
        {
            ALXmlLayerMerge::setDefaultObserver(mPrevious);
        }

        void layerParsed(S32, const std::string& path) override
        {
            headers += path.ends_with("/panel_chat_header.xml");
            separators += path.ends_with("/panel_chat_separator.xml");
        }

        S32 headers = 0;
        S32 separators = 0;

    private:
        ALXmlMergeObserver* mPrevious;
    };

    class RestoreSkin
    {
    public:
        RestoreSkin() : mSkin(gDirUtilp->getSkinFolder()), mLanguage(gDirUtilp->getLanguage()) {}
        ~RestoreSkin() { gDirUtilp->setSkinFolder(mSkin, mLanguage); }

    private:
        std::string mSkin;
        std::string mLanguage;
    };

    class TestHeader final : public LLPanel
    {
    public:
        bool postBuild() override
        {
            ++builds;
            return LLPanel::postBuild();
        }

        S32 builds = 0;
    };

    TEST_CASE("chat templates parse once per skin selection and produce independent panels", "[chat-template]")
    {
        if (!ll_test::HeadlessUI::get().ok())
        {
            SKIP("no UI resource tree");
        }
        RestoreSkin restore;
        gDirUtilp->setSkinFolder("default", "en");

        ChatTemplateReads reads;
        auto& factory = LLUICtrlFactory::instance();
        const std::string header = "panel_chat_header.xml";
        const std::string separator = "panel_chat_separator.xml";
        const std::string original_filename = factory.getCurFileName();

        TestHeader first;
        TestHeader second;
        REQUIRE(first.buildFromXML(factory.getCachedLayeredXMLNode(header), header));
        REQUIRE(second.buildFromXML(factory.getCachedLayeredXMLNode(header), header));
        CHECK(first.builds == 1);
        CHECK(second.builds == 1);
        CHECK(factory.getCurFileName() == original_filename);
        CHECK(reads.headers == 1);

        auto* first_name = first.findChild<LLTextBox>("user_name");
        auto* second_name = second.findChild<LLTextBox>("user_name");
        REQUIRE(first_name);
        REQUIRE(second_name);
        CHECK(first_name != second_name);
        const std::string second_label = second_name->getText();
        first_name->setText(ALStringViewExplicit("Only the first header"));
        CHECK(second_name->getText() == second_label);

        const auto first_separator = factory.getCachedLayeredXMLNode(separator);
        const auto second_separator = factory.getCachedLayeredXMLNode(separator);
        REQUIRE(first_separator.notNull());
        REQUIRE(second_separator.notNull());
        CHECK(first_separator.get() != second_separator.get());
        CHECK(reads.separators == 1);

        // The directory layer refresh clears the parsed templates even when
        // a caller switches back to an earlier locale.
        gDirUtilp->setSkinFolder("default", "de");
        REQUIRE(factory.getCachedLayeredXMLNode(header).notNull());
        CHECK(reads.headers == 3);
        gDirUtilp->setSkinFolder("default", "en");
        REQUIRE(factory.getCachedLayeredXMLNode(header).notNull());
        CHECK(reads.headers == 4);
    }

    TEST_CASE("a failed chat template read can be retried, and an absent tree cannot build a header", "[chat-template]")
    {
        if (!ll_test::HeadlessUI::get().ok())
        {
            SKIP("no UI resource tree");
        }

        NamedTempFile template_xml("chat-template", "<panel", ".xml");
        // Own the directory refresh for this one-off file so the process
        // cache does not keep it and the fixture does not alter a skin.
        RestoreSkin restore;
        auto& factory = LLUICtrlFactory::instance();
        const std::string path = template_xml.getPath().string();
        auto root = factory.getCachedLayeredXMLNode(path);
        CHECK(root.isNull());
        TestHeader header;
        CHECK_FALSE(header.buildFromXML(root, path));
        CHECK(header.builds == 0);

        // Expanded chat uses the literal fallback when its panel cannot be
        // built. Existing and subsequent bodies stay in order, and the
        // sender text must never be interpreted as link markup.
        LLTextEditor::Params params;
        params.parse_urls = true;
        std::unique_ptr<LLTextEditor> editor(LLUICtrlFactory::create<LLTextEditor>(params));
        REQUIRE(editor);
        editor->appendText("Earlier body", false);
        editor->appendLiteralText("[12:34] [https://example.org Alice]: ", !editor->isEmpty(), LLStyle::Params());
        editor->appendText("Body with a missing header", false);
        editor->appendText("Subsequent body", true);
        CHECK(editor->getText() ==
            "Earlier body\n[12:34] [https://example.org Alice]: Body with a missing header\nSubsequent body");

        {
            std::ofstream file(template_xml.getPath(), std::ios::trunc);
            REQUIRE(file.good());
            file << "<panel name=\"chat_fixture\" />";
        }
        root = factory.getCachedLayeredXMLNode(path);
        REQUIRE(root.notNull());
        CHECK(header.buildFromXML(root, path));
        CHECK(header.builds == 1);
    }

    TEST_CASE("chat editor emptiness follows the plain and inline text storage", "[chat-template]")
    {
        if (!ll_test::HeadlessUI::get().ok())
        {
            SKIP("no UI resource tree");
        }

        LLTextEditor::Params params;
        std::unique_ptr<LLTextEditor> editor(LLUICtrlFactory::create<LLTextEditor>(params));
        REQUIRE(editor);
        CHECK(editor->isEmpty());
        editor->appendText("First", !editor->isEmpty());
        CHECK_FALSE(editor->isEmpty());
        editor->appendText("Second", !editor->isEmpty());
        CHECK(editor->getText() == "First\nSecond");

        editor->setText(std::string_view{});
        CHECK(editor->isEmpty());

        auto& factory = LLUICtrlFactory::instance();
        const std::string file = "panel_chat_separator.xml";
        auto root = factory.getCachedLayeredXMLNode(file);
        REQUIRE(root.notNull());
        factory.pushFileName(file);
        std::unique_ptr<LLView> panel(factory.createFromXML(root, nullptr, file, LLPanel::child_registry_t::instance()));
        factory.popFileName();
        REQUIRE(ALViewType::as<LLPanel>(panel.get()));
        LLInlineViewSegment::Params inline_panel;
        inline_panel.view = panel.release();
        inline_panel.force_newline = true;
        editor->appendWidget(inline_panel, "[time] Author", false);
        CHECK_FALSE(editor->isEmpty());
        CHECK_FALSE(editor->getText().empty());
    }
}
