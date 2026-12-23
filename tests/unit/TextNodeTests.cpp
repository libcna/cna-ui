// SPDX-License-Identifier: MIT
// The numbers in TextShapes are those of JavaFX 21 with the same font; it measures without hinting.
#include "UiFixture.hpp"

#include "CNAUI/scene/image/WritableImage.hpp"
#include "CNAUI/scene/layout/VBox.hpp"
#include "CNAUI/scene/text/TextFlow.hpp"

using namespace cnaui::scene;
using cnaui::scene::shape::LineTo;
using cnaui::scene::shape::MoveTo;
using cnaui::scene::text::Font;
using cnaui::scene::text::PathElements;
using cnaui::scene::text::Text;
using cnaui::scene::text::TextFlow;

namespace
{
    cnaui::geometry::Point2D place(const PathElements& path, std::size_t i)
    {
        if (const auto* move = dynamic_cast<const MoveTo*>(path.at(i).get()))
            return {move->getX(), move->getY()};
        const auto& line = dynamic_cast<const LineTo&>(*path.at(i));
        return {line.getX(), line.getY()};
    }
    void near(const PathElements& path, std::size_t i, double x, double y)
    {
        EXPECT_NEAR(place(path, i).getX(), x, 1) << i;
        EXPECT_NEAR(place(path, i).getY(), y, 1) << i;
    }
}

class TextNodes : public cnaui::test::UiTest
{
};

TEST_F(TextNodes, TextShapes)
{
    Text text(10, 20, "Hello\nWorld");
    text.setFont(Font::font("DejaVu Sans", 20));
    EXPECT_EQ(text.getSelectionStart(), -1);
    EXPECT_TRUE(text.getSelectionShape().empty());
    EXPECT_TRUE(text.getCaretShape().empty());
    EXPECT_EQ(text.hitTest({12, 15}).getInsertionIndex(), 0);
    EXPECT_EQ(text.hitTest({500, 40}).getInsertionIndex(), 11);
    EXPECT_EQ(text.hitTest({-50, -50}).getCharIndex(), 0);

    const auto caret = text.caretShape(2, true);
    ASSERT_EQ(caret.size(), 2U);
    near(caret, 0, 37.34, 1.44);
    near(caret, 1, 37.34, 24.72);
    near(text.caretShape(1, false), 0, 37.34, 1.44);
    const auto range = text.rangeShape(1, 3);
    ASSERT_EQ(range.size(), 5U);
    near(range, 0, 25.04, 1.44);
    near(range, 2, 42.9, 24.72);
    const auto both = text.rangeShape(3, 8);
    ASSERT_EQ(both.size(), 10U);
    near(both, 5, 10, 24.72);
    near(both, 7, 42.01, 48); // the "o" is not moved closer to the "W", as in JavaFX
    const auto line = text.underlineShape(1, 3);
    ASSERT_EQ(line.size(), 5U);
    near(line, 0, 25.04, 20.39);
    near(line, 2, 42.9, 21.27);
    text.setSelectionStart(1);
    text.setSelectionEnd(3);
    EXPECT_EQ(text.getSelectionShape().size(), 5U);
    text.setCaretPosition(3);
    near(text.getCaretShape(), 0, 42.9, 1.44);
}

TEST_F(TextNodes, SelectionIsPaintedWithItsFill)
{
    auto text = std::make_shared<Text>("MMMM");
    text->setFont(Font::font("DejaVu Sans", 20));
    text->setFill(paint::Color::RED);
    text->setSelectionFill(paint::Color::BLUE);
    text->setSelectionStart(2);
    text->setSelectionEnd(4);
    const auto image = text->snapshot();
    int red = 0, blue = 0, wrong = 0;
    for (int y = 0; y < image->getHeight(); ++y)
        for (int x = 0; x < image->getWidth(); ++x)
        {
            const auto color = image->getPixelReader()->getColor(x, y);
            const bool left = x < image->getWidth() / 2 - 2, isRed = color.getRed() > 0.9 && color.getBlue() < 0.1, isBlue = color.getBlue() > 0.9 && color.getRed() < 0.1;
            red += isRed;
            blue += isBlue;
            wrong += left ? isBlue : isRed && x > image->getWidth() / 2 + 2;
        }
    EXPECT_GT(red, 30);
    EXPECT_GT(blue, 30);
    EXPECT_EQ(wrong, 0);
}

TEST_F(TextNodes, FlowKnowsItsCharacters)
{
    auto flow = std::make_shared<TextFlow>();
    flow->getChildren().addAll(std::make_shared<Text>("Hello "), std::make_shared<Text>("World"));
    show(std::make_shared<layout::VBox>(flow));
    EXPECT_EQ(flow->hitTest({1000, 5}).getInsertionIndex(), 11);
    EXPECT_EQ(flow->hitTest({0, 5}).getCharIndex(), 0);
    const auto range = flow->rangeShape(4, 8); // over both texts
    ASSERT_EQ(range.size(), 5U);
    EXPECT_NEAR(place(range, 0).getX(), place(flow->caretShape(4, true), 0).getX(), 0.01);
    EXPECT_NEAR(place(range, 1).getX(), place(flow->caretShape(8, true), 0).getX(), 0.01);
}
