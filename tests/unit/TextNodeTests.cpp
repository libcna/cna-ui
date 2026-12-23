// SPDX-License-Identifier: MIT
// The numbers in TextShapes are those of JavaFX 21 with the same font; it measures without hinting.
#include "UiFixture.hpp"

#include <format>

#include "CNAUI/scene/control/Button.hpp"
#include "CNAUI/scene/control/Separator.hpp"
#include "CNAUI/scene/image/WritableImage.hpp"
#include "CNAUI/scene/layout/Pane.hpp"
#include "CNAUI/scene/shape/Rectangle.hpp"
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

// JavaFX 21, tools/javafx-probes/TextFlowNodesLab.java, TextFlowIndexLab.java and TextFlowBreakLab.java (their *-fx.txt):
// a node in a TextFlow stands on the baseline of its line at a whole pixel, makes the line as high as it needs, counts
// as one position and breaks lines as a letter does.
namespace
{
    std::string fixed(double value) { return std::format("{:.2f}", value); }
    std::shared_ptr<Text> dejaVu(const std::string& text)
    {
        auto node = std::make_shared<Text>(text);
        node->setFont(Font::font("DejaVu Sans", 13));
        return node;
    }
}

TEST_F(TextNodes, FlowPlacesNodesLikeJavaFX)
{
    using cnaui::scene::paint::Color;
    using cnaui::scene::shape::Rectangle;
    const auto make = [] {
        auto rect = std::make_shared<Rectangle>(80, 60);
        rect->setFill(nullptr);
        rect->setStroke(Color::GREEN);
        rect->setStrokeWidth(5);
        auto flow = std::make_shared<TextFlow>();
        flow->getChildren().addAll(dejaVu("Lets have "), rect, dejaVu(", then a button "), std::make_shared<cnaui::scene::control::Button>("click me"), dejaVu(", and a box "),
                                   std::make_shared<Rectangle>(20, 8, Color::RED), dejaVu(" and the end."));
        return flow;
    };
    auto box = std::make_shared<layout::VBox>();
    box->setStyle("-fx-font-family: 'DejaVu Sans'; -fx-font-size: 13px;");
    box->setFillWidth(false);
    std::vector<std::pair<std::string, std::shared_ptr<TextFlow>>> flows;
    for (const double width : {-1.0, 300.0, 150.0, 60.0})
    {
        auto flow = make();
        if (width > 0)
        {
            flow->setPrefWidth(width);
            flow->setMaxWidth(width);
        }
        flows.emplace_back(width < 0 ? "unbounded" : "width " + std::to_string(static_cast<int>(width)), flow);
        box->getChildren().add(flow);
    }
    show(box, 600, 900);
    std::string shown;
    for (const auto& [name, flow] : flows)
    {
        shown += name + ": size " + fixed(flow->getWidth()) + "x" + fixed(flow->getHeight()) + " pref " + fixed(flow->prefHeight(-1)) + " baseline " + fixed(flow->getBaselineOffset()) + "\n";
        for (const auto& child : flow->getChildren())
            if (!std::dynamic_pointer_cast<Text>(child))
                shown += "    at " + fixed(child->getLayoutX()) + "," + fixed(child->getLayoutY()) + " bounds " + fixed(child->getLayoutBounds().getWidth()) + "x" +
                         fixed(child->getLayoutBounds().getHeight()) + "\n";
    }
    // textflownodes-fx.txt without the places of the texts, which CNAUI does not set as JavaFX does (differences.md)
    EXPECT_EQ(shown, R"(unbounded: size 510.00x72.00 pref 72.00 baseline 65.00
    at 69.50,2.50 bounds 85.00x65.00
    at 253.00,48.00 bounds 72.00x24.00
    at 402.00,57.00 bounds 20.00x8.00
width 300: size 300.00x93.00 pref 72.00 baseline 65.00
    at 69.50,2.50 bounds 85.00x65.00
    at 0.00,68.00 bounds 72.00x24.00
    at 149.00,77.00 bounds 20.00x8.00
width 150: size 150.00x138.00 pref 72.00 baseline 12.07
    at 2.50,17.50 bounds 85.00x65.00
    at 47.00,83.00 bounds 72.00x24.00
    at 69.00,111.00 bounds 20.00x8.00
width 60: size 60.00x211.00 pref 72.00 baseline 12.07
    at 2.50,32.50 bounds 85.00x65.00
    at 0.00,126.00 bounds 72.00x24.00
    at 28.00,169.00 bounds 20.00x8.00
)");
}

TEST_F(TextNodes, ANodeIsOnePositionOfAFlowLikeJavaFX)
{
    auto rect = std::make_shared<cnaui::scene::shape::Rectangle>(20, 10, cnaui::scene::paint::Color::RED);
    auto flow = std::make_shared<TextFlow>();
    flow->getChildren().addAll(dejaVu("ab"), rect, dejaVu("cd"));
    show(std::make_shared<layout::Pane>(flow), 300, 100);
    std::string shown = "rect at " + fixed(rect->getLayoutX()) + "," + fixed(rect->getLayoutY()) + "\n";
    for (const double x : {2, 10, 18, 22, 30, 38, 42, 46, 50, 70})
    {
        const auto hit = flow->hitTest({x, 8});
        shown += "hit " + fixed(x) + " -> " + std::to_string(hit.getCharIndex()) + (hit.isLeading() ? " leading " : " trailing ") + std::to_string(hit.getInsertionIndex()) + "\n";
    }
    for (int i = 0; i <= 5; ++i)
        shown += "caret " + std::to_string(i) + " at " + fixed(place(flow->caretShape(i, true), 0).getX()) + "\n";
    // textflowindex-fx.txt
    EXPECT_EQ(shown, R"(rect at 16.00,2.00
hit 2.00 -> 0 leading 0
hit 10.00 -> 1 leading 1
hit 18.00 -> 2 leading 2
hit 22.00 -> 2 leading 2
hit 30.00 -> 2 trailing 3
hit 38.00 -> 3 leading 3
hit 42.00 -> 3 trailing 4
hit 46.00 -> 4 leading 4
hit 50.00 -> 4 trailing 5
hit 70.00 -> 4 trailing 5
caret 0 at 0.00
caret 1 at 7.97
caret 2 at 16.22
caret 3 at 36.22
caret 4 at 43.37
caret 5 at 51.62
)");
}

TEST_F(TextNodes, LinesBreakAroundNodesLikeJavaFX)
{
    const std::vector<std::pair<std::string, std::string>> cases = {{"aaaa", "bbbb"}, {"aaaa ", "bbbb"}, {"aaaa", ",bbb"}, {"aaaa", " bbbb"}, {"(", "bbbb"}};
    auto box = std::make_shared<layout::VBox>();
    box->setFillWidth(false);
    std::vector<std::shared_ptr<TextFlow>> flows;
    for (const auto& [before, after] : cases)
        for (const double width : {60.0, 90.0})
        {
            auto flow = std::make_shared<TextFlow>();
            flow->getChildren().addAll(dejaVu(before), std::make_shared<cnaui::scene::shape::Rectangle>(30, 10, cnaui::scene::paint::Color::RED), dejaVu(after));
            flow->setPrefWidth(width);
            flow->setMaxWidth(width);
            box->getChildren().add(flow);
            flows.push_back(flow);
        }
    show(box, 300, 900);
    std::string shown;
    for (const auto& flow : flows)
    {
        const auto& children = flow->getChildren();
        const auto a = std::static_pointer_cast<Text>(children.get(0)), b = std::static_pointer_cast<Text>(children.get(2));
        const auto rect = children.get(1);
        const int length = static_cast<int>(a->getText().size() + 1 + b->getText().size());
        shown += "'" + a->getText() + "' rect '" + b->getText() + "' width " + std::to_string(static_cast<int>(flow->getPrefWidth())) + ": rect at " + fixed(rect->getLayoutX()) + "," +
                 fixed(rect->getLayoutY()) + " lines of positions";
        for (int p = 0; p < length; ++p)
            shown += " " + fixed(place(flow->caretShape(p, true), 0).getY());
        shown += "\n";
    }
    // textflowbreak-fx.txt without the hyphen after a node: JavaFX does not break after it, CNAUI does (differences.md)
    EXPECT_EQ(shown, R"('aaaa' rect 'bbbb' width 60: rect at 0.00,17.00 lines of positions 0.00 0.00 0.00 0.00 15.13 15.13 15.13 15.13 30.27
'aaaa' rect 'bbbb' width 90: rect at 32.00,2.00 lines of positions 0.00 0.00 0.00 0.00 0.00 0.00 0.00 0.00 15.13
'aaaa ' rect 'bbbb' width 60: rect at 0.00,17.00 lines of positions 0.00 0.00 0.00 0.00 0.00 15.13 15.13 15.13 15.13 30.27
'aaaa ' rect 'bbbb' width 90: rect at 0.00,17.00 lines of positions 0.00 0.00 0.00 0.00 0.00 15.13 15.13 15.13 15.13 15.13
'aaaa' rect ',bbb' width 60: rect at 0.00,17.00 lines of positions 0.00 0.00 0.00 0.00 15.13 15.13 15.13 15.13 15.13
'aaaa' rect ',bbb' width 90: rect at 32.00,2.00 lines of positions 0.00 0.00 0.00 0.00 0.00 0.00 0.00 0.00 15.13
'aaaa' rect ' bbbb' width 60: rect at 0.00,17.00 lines of positions 0.00 0.00 0.00 0.00 15.13 15.13 30.27 30.27 30.27 30.27
'aaaa' rect ' bbbb' width 90: rect at 32.00,2.00 lines of positions 0.00 0.00 0.00 0.00 0.00 0.00 15.13 15.13 15.13 15.13
'(' rect 'bbbb' width 60: rect at 5.00,2.00 lines of positions 0.00 0.00 0.00 0.00 0.00 15.13
'(' rect 'bbbb' width 90: rect at 5.00,2.00 lines of positions 0.00 0.00 0.00 0.00 0.00 0.00
)");
}

TEST_F(TextNodes, FlowSizesResizableNodesLikeJavaFX)
{
    using cnaui::scene::layout::Region;
    using cnaui::scene::shape::Rectangle;
    const auto region = [](double w, double h, bool bounded = true) {
        auto r = std::make_shared<Region>();
        r->setPrefSize(w, h);
        if (bounded)
            r->setMaxSize(Region::USE_PREF_SIZE, Region::USE_PREF_SIZE);
        return r;
    };
    const auto flow = [](auto... nodes) {
        auto f = std::make_shared<TextFlow>();
        f->getChildren().addAll(nodes...);
        return f;
    };
    std::vector<std::pair<std::string, std::shared_ptr<TextFlow>>> flows = {
        {"text, region 20.3x10.4", flow(dejaVu("x"), region(20.3, 10.4))},
        {"text, region 20x30", flow(dejaVu("x"), region(20, 30))},
        {"region 20x10.4 alone", flow(region(20, 10.4))},
        {"text, rect 10x40, region 20x10", flow(dejaVu("x"), std::make_shared<Rectangle>(10, 40), region(20, 10))},
        {"text, region 20x10, rect 10x40", flow(dejaVu("x"), region(20, 10), std::make_shared<Rectangle>(10, 40))},
        {"text, region 20x10 unbounded max", flow(dejaVu("x"), region(20, 10, false))},
        {"text, button, text", flow(dejaVu("x"), std::make_shared<cnaui::scene::control::Button>("b"), dejaVu("x"))},
        {"text, vertical separator", flow(dejaVu("x"), std::make_shared<cnaui::scene::control::Separator>(cnaui::geometry::Orientation::VERTICAL))},
        {"plain", flow(dejaVu("Lets have a look"))},
    };
    auto box = std::make_shared<layout::VBox>();
    for (const auto& [name, f] : flows)
        box->getChildren().add(f);
    box->setStyle("-fx-font-family: 'DejaVu Sans'; -fx-font-size: 13px;");
    box->setFillWidth(false);
    show(box, 400, 600);
    std::string shown;
    for (const auto& [name, f] : flows)
    {
        shown += name + ": flow " + fixed(f->getWidth()) + "x" + fixed(f->getHeight()) + " pref " + fixed(f->prefWidth(-1)) + "x" + fixed(f->prefHeight(-1)) + " baseline " +
                 fixed(f->getBaselineOffset()) + ";";
        for (const auto& child : f->getChildren())
            if (!std::dynamic_pointer_cast<Text>(child))
                shown += " " + fixed(child->getLayoutBounds().getWidth()) + "x" + fixed(child->getLayoutBounds().getHeight()) + " at " + fixed(child->getLayoutX()) + "," +
                         fixed(child->getLayoutY());
        shown += "\n";
    }
    // textflowregion-fx.txt and textflowsize-fx.txt, without the names of the classes and their own sizes
    EXPECT_EQ(shown, R"(text, region 20.3x10.4: flow 29.00x24.00 pref 28.69x23.07 baseline 12.07; 21.00x11.00 at 8.00,1.00
text, region 20x30: flow 28.00x43.00 pref 27.69x42.07 baseline 12.07; 20.00x12.00 at 8.00,0.00
region 20x10.4 alone: flow 20.00x11.00 pref 20.00x11.00 baseline 0.00; 20.00x0.00 at 0.00,0.00
text, rect 10x40, region 20x10: flow 38.00x50.00 pref 37.69x50.00 baseline 40.00; 10.00x40.00 at 8.00,0.00 20.00x10.00 at 18.00,30.00
text, region 20x10, rect 10x40: flow 38.00x50.00 pref 37.69x50.00 baseline 40.00; 20.00x10.00 at 8.00,30.00 10.00x40.00 at 28.00,0.00
text, region 20x10 unbounded max: flow 28.00x23.00 pref 27.69x22.07 baseline 12.07; 20.00x12.00 at 8.00,0.00
text, button, text: flow 43.00x24.00 pref 42.39x24.00 baseline 17.00; 27.00x24.00 at 8.00,0.00
text, vertical separator: flow 14.00x23.00 pref 13.69x22.07 baseline 12.07; 6.00x12.00 at 8.00,0.00
plain: flow 107.00x16.00 pref 106.42x15.13 baseline 12.07;
)");
}
