// ps5-homebrew-ui - Localization and locale-aware formatting.
// Copyright (C) 2026 BlackBearReloaded
// SPDX-License-Identifier: GPL-3.0-or-later

#include "core/localization.hpp"
#include "core/settings.hpp"
#include "font_loader.hpp"
#include "gfx/bidi.hpp"
#include "ui/components/keyboard.hpp"
#include <gtest/gtest.h>

namespace
{
using namespace hui;

TEST(Localization, SystemRegionalOverridesAndFallback)
{
    i18n::Locale locale;
    locale.install("en", {{"go", "Go"}});
    locale.install("fr", {{"go", "Aller"}, {"back", "Retour"}});
    locale.install("fr-CA", {{"go", "Allons-y"}});
    locale.set_system("fr_CA.UTF-8");
    EXPECT_EQ(locale.translate("go"), "Allons-y");
    EXPECT_EQ(locale.translate("back"), "Retour");
    locale.select("de");
    EXPECT_EQ(locale.translate("go"), "Go");
    EXPECT_EQ(locale.translate("missing"), "missing");
    locale.select("");
    EXPECT_EQ(locale.base(), "fr");
    EXPECT_EQ(i18n::ps5_language(21), "ar");
    EXPECT_EQ(i18n::ps5_language(-1), "en");
}

TEST(Localization, NumericFormatsAndPluralClasses)
{
    auto locale = i18n::current();
    locale.select("fr");
    EXPECT_EQ(locale.file_size(1536), "1,5 Kio");
    EXPECT_EQ(locale.date(2026, 3, 2), "02/03/2026");
    EXPECT_EQ(locale.plural("results", 0), "0 résultat");
    locale.select("ja");
    EXPECT_EQ(locale.date(2026, 3, 2), "2026年03月02日");
    EXPECT_EQ(locale.plural("results", 1), "1 件");
    locale.select("zh-TW");
    EXPECT_EQ(locale.translate("Transfers"), "傳輸");
    locale.select("ar");
    EXPECT_TRUE(locale.rtl());
    EXPECT_EQ(locale.number(12345), "١٢٬٣٤٥");
    EXPECT_EQ(locale.category(0), "zero");
    EXPECT_EQ(locale.category(1), "one");
    EXPECT_EQ(locale.category(2), "two");
    EXPECT_EQ(locale.plural("results", 4), "٤ نتائج");
    EXPECT_EQ(locale.category(11), "many");
    EXPECT_EQ(locale.category(101), "other");
}

TEST(Localization, FrenchNumberSeparatorsRenderWithTheBakedFont)
{
    auto locale = i18n::current();
    locale.select("fr");
    const auto face = hui::testing::load_font("inter-regular");
    const auto count = locale.number(1234);
    EXPECT_EQ(count, "1\u202f234");
    EXPECT_EQ(locale.file_size(1572864), "1,5 Mio");
    std::vector<gfx::GlyphQuad> quads;
    const float width = face.layout(count, 0, 40, 32, gfx::Align::left, quads);
    EXPECT_EQ(quads.size(), 4u);
    EXPECT_FLOAT_EQ(width, face.measure(count, 32));
    EXPECT_GT(width, face.measure("1234", 32));
    EXPECT_TRUE(face.has_glyph(','));
}

TEST(Localization, ExpandedLabelsFitTheirBounds)
{
    auto locale = i18n::current();
    locale.select("en-XA");
    const auto face = hui::testing::load_font("inter-regular");
    for (auto key : {"Search and filter", "Clear filters", "Transfer history", "Confirm to resume"})
    {
        auto label = locale.translate(key);
        EXPECT_GT(face.measure(label, 32), face.measure(key, 32));
        auto fitted = face.fit(label, 32, 180);
        EXPECT_FALSE(fitted.empty());
        EXPECT_LE(face.measure(fitted, 32), 180);
    }
}

TEST(Localization, KeyboardFollowsLocaleAndKeepsCustomPages)
{
    auto &locale = i18n::current();
    auto saved = locale;
    ui::Keyboard keyboard;
    locale.select("ar");
    keyboard.update(0.1f);
    EXPECT_EQ(keyboard.layouts().front().rows.front().front().text, "ض");
    keyboard.set_layouts({ui::KeyboardLayout::numeric()});
    locale.select("ko");
    keyboard.update(0.1f);
    EXPECT_EQ(keyboard.layouts().front().name, "123");
    locale = std::move(saved);
    ui::KeyboardLayout layout;
    layout.add_row("é日한");
    EXPECT_EQ(layout.rows.front().size(), 3u);
}

TEST(Localization, ReadLegacySettingsAndRoundTripLanguage)
{
    Settings s;
    s.language = "pt-BR";
    Settings out;
    EXPECT_TRUE(decode_settings(encode_settings(s), &out));
    EXPECT_EQ(out.language, "pt-BR");
    s.language.clear();
    auto old = encode_settings(s);
    old[0] = 4;
    old.pop_back();
    EXPECT_TRUE(decode_settings(old, &out));
    EXPECT_TRUE(out.language.empty());
}

TEST(Localization, MixedDirectionKeepsNumericOrder)
{
    std::vector<std::uint8_t> levels;
    EXPECT_EQ(gfx::bidi::resolve({U'ع', U'1', U'2', U'ب'}, &levels), 1);
    EXPECT_EQ(gfx::bidi::visual_order(levels), (std::vector<int>{3, 1, 2, 0}));
}

TEST(Localization, DynamicGlyphsShareAtlasAndOnlyUploadOnce)
{
    auto face = hui::testing::load_font("inter-regular");
    auto bold = hui::testing::load_font("inter-semibold");
    auto baked = face.atlas_height();
    face.use_system_fonts({std::string(HUI_SOURCE_DIR) + "/third_party/fonts/DejaVuSansMono.ttf"},
                          "ar");
    ASSERT_TRUE(face.has_glyph(U'ل'));
    bold.add_fallback(&face, 42);
    std::vector<gfx::GlyphQuad> quads;
    auto width = bold.layout("لا", 0, 40, 32, gfx::Align::left, quads);
    EXPECT_FLOAT_EQ(width, bold.measure("لا", 32));
    ASSERT_EQ(quads.size(), 1u);
    EXPECT_EQ(quads.front().texture, 42u);
    int first = 0, last = 0;
    EXPECT_TRUE(face.take_changed_rows(&first, &last));
    EXPECT_GE(first, baked);
    EXPECT_GT(last, first);
    bold.layout("لا", 0, 40, 32, gfx::Align::left, quads);
    EXPECT_FALSE(face.take_changed_rows(&first, &last));
}
} // namespace
