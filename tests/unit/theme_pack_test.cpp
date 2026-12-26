// ps5-homebrew-ui - Shareable theme packs and runtime gallery.
// Copyright (C) 2026 BlackBearReloaded
// SPDX-License-Identifier: GPL-3.0-or-later

#include "concept_fixture.hpp"
#include "concepts/concepts.hpp"
#include "ui/theme_pack.hpp"
#include <filesystem>
#include <gtest/gtest.h>

namespace
{
using namespace hui;
using namespace hui::ui;
namespace fs = std::filesystem;
const std::string example = std::string(HUI_SOURCE_DIR) + "/assets/themes/deep-ocean.json";

TEST(ThemePackTest, SampleInheritsAcrylicAndReexports)
{
    ThemePack p;
    ASSERT_EQ(read_theme_pack(example, p), "");
    EXPECT_EQ(p.id, "deep-ocean");
    EXPECT_EQ(color_hex(p.tokens.primary), "#63E6D4");
    EXPECT_FLOAT_EQ(p.tokens.radius, 24);
    EXPECT_FLOAT_EQ(p.tokens.damping, .85f);
    EXPECT_EQ(p.tokens.heading, find_theme("acrylic")->heading);
    EXPECT_EQ(p.tokens.backdrop.mode, gfx::BackdropMode::waves);
    EXPECT_EQ(p.tokens.sounds, audio::SoundSet::glass);
    auto copy = p;
    p.name.clear();
    EXPECT_STREQ(copy.view().name, "Deep Ocean");
    auto out = theme_json(copy);
    ThemePack reloaded;
    ASSERT_EQ(parse_theme_pack(out, reloaded), "");
    EXPECT_EQ(theme_json(reloaded), out);
    EXPECT_EQ(theme_cpp(copy), theme_cpp(reloaded));
    EXPECT_NE(theme_cpp(copy).find("hui_theme_deep_ocean()"), std::string::npos);
}
TEST(ThemePackTest, AllBasesRoundTripAndKeepTheirBuiltInTokens)
{
    ThemeLibrary gallery;
    for (std::size_t i = 0; i < themes().size(); ++i)
    {
        auto p = gallery.edit(i);
        ThemePack copy;
        ASSERT_EQ(parse_theme_pack(theme_json(p), copy), "") << p.name;
        EXPECT_EQ(theme_json(copy), theme_json(p));
        EXPECT_FLOAT_EQ(copy.tokens.surface.a, themes()[i].surface.a);
        EXPECT_EQ(copy.tokens.style, themes()[i].style);
        for (auto name : backdrop_names())
        {
            ASSERT_TRUE(set_backdrop(copy, name));
            EXPECT_FALSE(theme_cpp(copy).empty());
        }
    }
}
TEST(ThemePackTest, RejectsMalformedAndUnsafeDataWithoutChangingDraft)
{
    ThemePack draft;
    ASSERT_EQ(read_theme_pack(example, draft), "");
    for (const char *bad : {R"({})",
                            R"({"name":" "})",
                            R"({"name":"X","id":"acrylic"})",
                            R"({"name":"X","id":"../escape"})",
                            R"({"name":"X","extends":"missing"})",
                            R"({"name":"X","shape":{"radius":-1}})",
                            R"({"name":"X","motion":{"damping":1e99}})",
                            R"({"name":"X","motion":{"spring":null}})",
                            R"({"name":"X","colors":{"text":"#00GF02"}})",
                            R"({"name":"X","shape":{"radius":12,"radius":4}})",
                            R"({"name":"X","typography":{"label":"XX"}})",
                            R"({"name":"X","soundSet":"../paper"})",
                            R"({"name":"X","backdrop":"custom.glsl"})",
                            R"({"name":"X","colors.text":"#123456"})",
                            R"({"name":"X","colors":[]})",
                            R"({"name":"X",})",
                            R"({"name":"X"}{})",
                            R"({"name":"\u0000"})",
                            R"({"name":"\ud800"})",
                            "{\"name\":\"\xff\"}"})
    {
        EXPECT_NE(parse_theme_pack(bad, draft), "") << bad;
        EXPECT_EQ(draft.name, "Deep Ocean");
    }
    EXPECT_NE(parse_theme_pack(std::string(16385, ' '), draft), "");
}
TEST(ThemePackTest, UnicodeNamesAlphaAndTypography)
{
    ThemePack p;
    ASSERT_EQ(
        parse_theme_pack(
            R"({"name":"\u6d77 \"Blue\" \ud83c\udf0a","colors":{"primary":"#ff000080"},"typography":{"heading":"serif","label":"mono","caps":true,"tracking":1.5,"scale":1.2},"soundSet":"paper"})",
            p),
        "");
    EXPECT_EQ(p.name, "海 \"Blue\" 🌊");
    EXPECT_EQ(p.id, "blue");
    EXPECT_EQ(p.tokens.heading, FontRole::serif);
    EXPECT_TRUE(p.tokens.caps);
    EXPECT_EQ(color_hex(p.tokens.primary), "#FF000080");
    EXPECT_EQ(p.tokens.sounds, audio::SoundSet::paper);
    EXPECT_FLOAT_EQ(with_legibility(p.tokens, Settings{}).text_scale, 1.2f);
    EXPECT_NE(theme_cpp(p).find("\\\"Blue\\\""), std::string::npos);
}

class PackEditorTest : public hui::testing::ConceptFixture
{
  protected:
    void SetUp() override
    {
        char path[] = "/tmp/hui-pack-XXXXXX";
        ASSERT_NE(mkdtemp(path), nullptr);
        root = path;
        context_.packs.load(root.string());
        context_.theme_import = example;
    }
    void TearDown() override
    {
        if (!root.empty())
            fs::remove_all(root);
    }
    fs::path root;
};
TEST_F(PackEditorTest, GalleryCapacityAndInvalidFilesDoNotDisplaceInstalledPacks)
{
    auto p = context_.packs.edit(0);
    for (int i = 0; i < 16; ++i)
    {
        p.id = "pack-" + std::to_string(i);
        ASSERT_EQ(context_.packs.save(p), "");
    }
    p.id = "overflow";
    EXPECT_NE(context_.packs.save(p), "");
    EXPECT_FALSE(fs::exists(root / "overflow.json"));
    p.id = "pack-0";
    p.name = "Revised";
    EXPECT_EQ(context_.packs.save(p), "");
    ASSERT_EQ(save::write_atomic((root / "bad.json").string(), "{"), "");
    ThemeLibrary library;
    EXPECT_EQ(library.load(root.string()).size(), 1u);
    ASSERT_NE(library.find("pack-0"), nullptr);
    EXPECT_STREQ(library.find("pack-0")->name, "Revised");
    EXPECT_EQ(library.all().size(), themes().size() + 16);
}

TEST_F(PackEditorTest, ImportPreviewSaveAndReload)
{
    auto design = concepts::make_themes(context_);
    design->enter();
    send(*design, press(Action::north));
    for (int i = 0; i < 9; ++i)
    {
        for (int j = 0; j < 5; ++j)
        {
            send(*design, press(Action::north), .03f);
            expect_drawable(*design);
        }
        send(*design, press(Action::west), .03f);
    }
    send(*design, press(Action::jump_prev));
    send(*design, nav(Direction::down));
    send(*design, press(Action::confirm));
    EXPECT_FALSE(context_.packs.find("deep-ocean"));
    send(*design, press(Action::menu));
    ASSERT_EQ(settings_.theme_id, "deep-ocean");
    EXPECT_TRUE(context_.settings_changed);
    ASSERT_TRUE(fs::exists(root / "deep-ocean.hpp"));
    ThemeLibrary reopened;
    EXPECT_TRUE(reopened.load(root.string()).empty());
    ASSERT_NE(reopened.find("deep-ocean"), nullptr);
    EXPECT_EQ(color_hex(reopened.find("deep-ocean")->primary), "#63E6D4");
    expect_drawable(*design);
}
TEST_F(PackEditorTest, LiveChangesAreIsolatedUntilSaveAndReplacementRequiresConfirmation)
{
    auto design = concepts::make_themes(context_);
    design->enter();
    send(*design, press(Action::north));
    send(*design, nav(Direction::down));
    send(*design, nav(Direction::right));
    send(*design, press(Action::menu));
    auto *saved = context_.packs.find("acrylic-custom");
    ASSERT_NE(saved, nullptr);
    EXPECT_NE(saved->primary.r, find_theme("acrylic")->primary.r);
    const auto red = saved->primary.r;
    send(*design, press(Action::north));
    send(*design, nav(Direction::down));
    send(*design, nav(Direction::right));
    send(*design, press(Action::menu));
    EXPECT_EQ(saved->primary.r, red);
    send(*design, press(Action::menu));
    EXPECT_GT(saved->primary.r, red);
    EXPECT_EQ(context_.packs.all().size(), themes().size() + 1);
}
} // namespace
