// SPDX-License-Identifier: MIT
#include <gtest/gtest.h>

#include "CNAUI/detail/text/TextLayout.hpp"
#include "CNAUI/detail/text/Unicode.hpp"

using namespace cnaui;
using namespace cnaui::detail;
using scene::text::Font;
using scene::text::TextAlignment;

TEST(Unicode, DecodesAndRepairs)
{
    EXPECT_EQ(decodeAt("č", 0).value, 0x10Du);
    EXPECT_EQ(decodeAt("\xF0\x9F\x98\x80", 0).value, 0x1F600u);
    EXPECT_EQ(decodeAt("\xFF", 0).value, 0xFFFDu);
    EXPECT_EQ(decodeAt("\xE2\x82", 0).length, 1);      // truncated
    EXPECT_EQ(decodeAt("\xC0\x80", 0).value, 0xFFFDu); // overlong
    std::string s;
    for (const char32_t c : {U'a', U'č', U'€', U'😀'})
        appendUtf8(s, c);
    EXPECT_EQ(s, "ač€😀");
}

TEST(Unicode, MovesByGrapheme)
{
    const std::string combined = "e\u0301x"; // e + combining acute
    EXPECT_EQ(nextGrapheme(combined, 0), 3);
    EXPECT_EQ(previousGrapheme(combined, 3), 0);
    const std::string family = "\U0001F468\u200D\U0001F469!";
    EXPECT_EQ(nextGrapheme(family, 0), static_cast<int>(family.size()) - 1);
    const std::string flags = "\U0001F1E8\U0001F1FF\U0001F1F8\U0001F1F0";
    EXPECT_EQ(nextGrapheme(flags, 0), 8);
    EXPECT_EQ(previousGrapheme(flags, 16), 8);
    EXPECT_EQ(nextGrapheme("\r\n", 0), 2);
    EXPECT_EQ(graphemeBoundary(combined, 2), 0);
}

TEST(Unicode, MovesByWord)
{
    const std::string text = "Hello, svět  end";
    EXPECT_EQ(nextWord(text, 0), 5);
    EXPECT_EQ(nextWord(text, 5), 7);
    EXPECT_EQ(nextWord(text, 7), 14);
    EXPECT_EQ(previousWord(text, 14), 7);
    EXPECT_EQ(endOfWord(text, 6), 12);
}

TEST(TextLayout, MeasuresLines)
{
    const Font font(20);
    const TextLayout one("Hello", font), two("Hello\nHi", font), empty("", font), trailing("a\n", font);
    EXPECT_GT(one.width(), 40);
    EXPECT_LT(one.width(), 60);
    EXPECT_NEAR(one.height(), TextLayout::lineHeight(font), 1e-9);
    EXPECT_NEAR(two.height(), 2 * one.height(), 1e-9);
    EXPECT_EQ(two.lines()[1].start, 6);
    EXPECT_EQ(empty.lines().size(), 1u);
    EXPECT_GT(empty.height(), 0);
    EXPECT_EQ(trailing.lines().size(), 2u);
    EXPECT_NEAR(TextLayout("Hello", Font(40)).width(), 2 * one.width(), 1e-6);
}

TEST(TextLayout, WrapsAtWordsAndInsideLongOnes)
{
    const Font font(13);
    TextLayout::Options options;
    options.wrappingWidth = TextLayout::measure("aaa bbb", font) + 1;
    const TextLayout layout("aaa bbb ccc ddddddddddddddddddd", font, options);
    ASSERT_GE(layout.lines().size(), 4u);
    EXPECT_EQ(layout.lines()[0].end, 8);
    EXPECT_EQ(layout.lines()[1].start, 8);
    for (const auto& line : layout.lines())
        EXPECT_GT(line.end, line.start);
    EXPECT_LE(layout.width(), options.wrappingWidth);
}

TEST(TextLayout, CaretAndHitTestAgree)
{
    const Font font(16);
    const std::string text = "Příliš žluťoučký\nkůň";
    const TextLayout layout(text, font);
    for (int i = 0; i < static_cast<int>(text.size()); i = nextGrapheme(text, i))
    {
        const auto caret = layout.caret(i);
        const auto hit = layout.hitTest(caret.getMinX() + 0.5, caret.getCenterY());
        EXPECT_EQ(hit.insertion, i);
    }
    EXPECT_EQ(layout.hitTest(1000, 1000).insertion, static_cast<int>(text.size()));
    EXPECT_EQ(layout.hitTest(-5, -5).insertion, 0);
}

TEST(TextLayout, RangesCoverSelectedCharacters)
{
    const Font font(16);
    const TextLayout layout("abc\ndef", font);
    const auto boxes = layout.range(1, 6);
    ASSERT_EQ(boxes.size(), 2u);
    EXPECT_NEAR(boxes[0].getMinX(), TextLayout::measure("a", font), 0.01);
    EXPECT_NEAR(boxes[1].getWidth(), TextLayout::measure("de", font), 0.01);
}

TEST(TextLayout, RightToLeftTextRunsBackwards)
{
    const Font font(16);
    const TextLayout layout("אבג", font); // DejaVu Sans has Hebrew
    EXPECT_GT(layout.caret(0).getMinX(), layout.caret(2).getMinX());
    EXPECT_NEAR(layout.caret(6).getMinX(), 0, 1e-9);
    const TextLayout mixed("abc אבג def", font);
    EXPECT_LT(mixed.caret(0).getMinX(), mixed.caret(4).getMinX());
    EXPECT_GT(mixed.caret(4).getMinX(), mixed.caret(6).getMinX());
    EXPECT_GT(mixed.caret(11).getMinX(), mixed.caret(4).getMinX());
}

TEST(TextLayout, AlignsAndJustifies)
{
    const Font font(13);
    TextLayout::Options options;
    options.wrappingWidth = 100;
    options.alignment = TextAlignment::RIGHT;
    const TextLayout right("abc", font, options);
    EXPECT_NEAR(right.lines()[0].x + right.lines()[0].width, 100, 1e-6);
    options.alignment = TextAlignment::JUSTIFY;
    const TextLayout justified("aa bb cc dd ee ff gg hh ii jj", font, options);
    ASSERT_GT(justified.lines().size(), 1u);
    const auto& glyphs = justified.lines()[0].runs.back().glyphs;
    double end = 0;
    for (const auto& glyph : glyphs)
        if (glyph.id != 0 && justified.text()[static_cast<std::size_t>(glyph.cluster)] != ' ')
            end = glyph.origin + glyph.advance;
    EXPECT_NEAR(end, 100, 0.01);
}

TEST(TextLayout, TabsReachTheNextStop)
{
    const Font font(13);
    const double stop = 8 * TextLayout::measure(" ", font);
    const TextLayout layout("a\tb\tc", font);
    EXPECT_NEAR(layout.caret(2).getMinX(), stop, 1e-6);
    EXPECT_NEAR(layout.caret(4).getMinX(), 2 * stop, 1e-6);
}

TEST(TextLayout, Truncates)
{
    const Font font(13);
    const std::string text = "The quick brown fox";
    const auto fits = [&](const std::string& s) { return TextLayout::measure(s, font) <= 95.01; };
    for (const auto where : {Truncate::End, Truncate::Start, Truncate::Center})
    {
        const auto s = truncateText(text, font, 95, "...", where, false);
        EXPECT_TRUE(fits(s)) << s;
        EXPECT_NE(s.find("..."), std::string::npos);
    }
    EXPECT_EQ(truncateText(text, font, 95, "...", Truncate::End, true), "The quick...");
    EXPECT_EQ(truncateText("ab", font, 95, "...", Truncate::End, false), "ab");
}

TEST(Font, SynthesizesMissingFaces)
{
    const auto italic = Font::font("System", scene::text::FontPosture::ITALIC, 20);
    EXPECT_TRUE(italic.face()->italic());
    EXPECT_EQ(Font::font("System", scene::text::FontWeight::BOLD, 20).face()->weight(), 700);
    EXPECT_EQ(Font("no such family", 12).face(), Font(12).face());
    EXPECT_THROW(Font::loadFont("/nonexistent.ttf", 12), std::runtime_error);
}

TEST(Fonts, NamesOfFonts)
{
    using cnaui::scene::text::Font;
    // As JavaFX 21 names them (tools/javafx-probes/FontStyleLab.java): family | name | style.
    const auto names3 = [](const Font& f) { return f.getFamily() + " | " + f.getName() + " | " + f.getStyle(); };
    using cnaui::scene::text::FontPosture;
    using cnaui::scene::text::FontWeight;
    EXPECT_EQ(names3(Font()), "System | System Regular | Regular");
    EXPECT_EQ(names3(Font::font("System", FontWeight::BOLD, 13)), "System | System Bold | Bold");
    EXPECT_EQ(names3(Font::font("System", FontPosture::ITALIC, 13)), "System | System Italic | Italic");
    EXPECT_EQ(names3(Font::font("System", FontWeight::BOLD, FontPosture::ITALIC, 13)), "System | System Bold Italic | Bold Italic");
    EXPECT_EQ(names3(Font::font("DejaVu Sans", 13)), "DejaVu Sans | DejaVu Sans | Book");
    EXPECT_EQ(names3(Font::font("DejaVu Sans", FontWeight::BOLD, 13)), "DejaVu Sans | DejaVu Sans Bold | Bold");
    EXPECT_EQ(names3(Font::font("dejavu sans", 13)), "DejaVu Sans | DejaVu Sans | Book");
    EXPECT_EQ(names3(Font::font("Monospaced", 13)), "Monospaced | Monospaced Regular | Regular");
    EXPECT_EQ(names3(Font::font("Serif", FontWeight::BOLD, 13)), "Serif | Serif Bold | Bold");
    EXPECT_EQ(names3(Font::font("SansSerif", 13)), "SansSerif | SansSerif Regular | Regular");
    EXPECT_EQ(names3(Font::font("No Such Family", 13)), "System | System Regular | Regular");
    EXPECT_EQ(names3(Font("DejaVu Sans Bold", 13)), "DejaVu Sans | DejaVu Sans Bold | Bold");
    EXPECT_EQ(names3(Font("Nothing", 13)), "System | System Regular | Regular");
    // FontTextLab: as JavaFX 21 writes a font (Arial is not on the machine there or here)
    EXPECT_EQ(Font().toString(), "Font[name=System Regular, family=System, style=Regular, size=13.0]");
    EXPECT_EQ(Font::font("Arial", 12).toString(), "Font[name=System Regular, family=System, style=Regular, size=12.0]");
    EXPECT_EQ(Font::font("DejaVu Sans", FontWeight::BOLD, 14.5).toString(), "Font[name=DejaVu Sans Bold, family=DejaVu Sans, style=Bold, size=14.5]");
    EXPECT_EQ(Font::font("System", FontWeight::BOLD, FontPosture::ITALIC, 13).toString(), "Font[name=System Bold Italic, family=System, style=Bold Italic, size=13.0]");
    const auto names = Font::getFontNames("DejaVu Sans");
    EXPECT_NE(std::ranges::find(names, "DejaVu Sans Bold"), names.end());
    EXPECT_NE(std::ranges::find(names, "DejaVu Sans"), names.end());
    EXPECT_GE(Font::getFontNames().size(), names.size());
}
