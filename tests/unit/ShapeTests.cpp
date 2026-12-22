// SPDX-License-Identifier: MIT
#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <format>

#include "CNAUI/scene/Scene.hpp"
#include "CNAUI/scene/canvas/Canvas.hpp"
#include "CNAUI/scene/image/ImageView.hpp"
#include "CNAUI/scene/shape/Circle.hpp"
#include "CNAUI/scene/shape/Line.hpp"
#include "CNAUI/scene/shape/Path.hpp"
#include "CNAUI/scene/shape/Polygon.hpp"
#include "CNAUI/scene/shape/Rectangle.hpp"
#include "CNAUI/scene/shape/SVGPath.hpp"
#include "CNAUI/scene/text/TextFlow.hpp"

using namespace cnaui::scene;
using namespace cnaui::scene::shape;
using cnaui::geometry::Bounds;
using cnaui::scene::paint::Color;

TEST(Shapes, StrokeCountsForBounds) // JavaFX 21: -12..12
{
    Circle c(10);
    EXPECT_NEAR(c.getLayoutBounds().getWidth(), 20, 1e-6);
    c.setStroke(Color::RED);
    c.setStrokeWidth(4);
    EXPECT_NEAR(c.getLayoutBounds().getMinX(), -12, 1e-6);
    EXPECT_NEAR(c.getLayoutBounds().getMaxY(), 12, 1e-6);
    c.setStrokeType(StrokeType::INSIDE);
    EXPECT_NEAR(c.getLayoutBounds().getMinX(), -10, 1e-6);
}

TEST(Shapes, SharpCornersReachFurther)
{
    Polygon p(0.0, 0.0, 100.0, 20.0, 0.0, 40.0);
    p.setStroke(Color::BLACK);
    p.setStrokeWidth(10);
    EXPECT_GT(p.getLayoutBounds().getMaxX(), 120);
    p.setStrokeLineJoin(StrokeLineJoin::ROUND);
    EXPECT_NEAR(p.getLayoutBounds().getMaxX(), 105, 1e-6);
}

TEST(Shapes, Picking)
{
    Circle c(10);
    EXPECT_TRUE(c.contains(0, 0));
    EXPECT_FALSE(c.contains(9, 9));
    c.setFill({});
    EXPECT_FALSE(c.contains(0, 0));
    c.setStroke(Color::BLACK);
    c.setStrokeWidth(2);
    EXPECT_TRUE(c.contains(10.5, 0));
    EXPECT_FALSE(c.contains(5, 0));
    const Line line(0, 0, 10, 10);
    EXPECT_TRUE(line.contains(5, 5.3));
    EXPECT_FALSE(line.contains(8, 2));
}

TEST(Shapes, PathElementsUpdateTheShape)
{
    auto end = std::make_shared<LineTo>(10, 0);
    auto down = std::make_shared<VLineTo>(5);
    down->setAbsolute(false);
    Path path(std::make_shared<MoveTo>(0, 0), end, down);
    path.setStroke({});
    EXPECT_EQ(path.getLayoutBounds(), Bounds(0, 0, 10, 5));
    end->setX(30);
    EXPECT_EQ(path.getLayoutBounds(), Bounds(0, 0, 30, 5));
    SVGPath svg;
    svg.setContent("M10,10 h20 v10 q0 5 -5 5 L 10 25z");
    EXPECT_EQ(svg.getLayoutBounds(), Bounds(10, 10, 20, 15));
}

TEST(TextNode, OriginAndWrapping)
{
    text::Text t(5, 50, "Hello");
    const double ascent = t.getBaselineOffset();
    EXPECT_NEAR(t.getLayoutBounds().getMinY(), 50 - ascent, 1e-9);
    t.setTextOrigin(cnaui::geometry::VPos::TOP);
    EXPECT_EQ(t.getLayoutBounds().getMinY(), 50);
    const double line = t.getLayoutBounds().getHeight();
    t.setText("one two three four five");
    t.setWrappingWidth(60);
    EXPECT_GT(t.getLayoutBounds().getHeight(), 2 * line);
    EXPECT_EQ(t.getLayoutBounds().getWidth(), 60);
    EXPECT_EQ(t.hitTest({5, 51}).getCharIndex(), 0);
}

TEST(TextNode, FlowWrapsTogether)
{
    auto a = std::make_shared<text::Text>("Some plain text and "), b = std::make_shared<text::Text>("big words at the end");
    b->setFont(text::Font(20));
    auto flow = std::make_shared<text::TextFlow>(a, b);
    Scene scene(flow, 150, 300);
    scene.pulse();
    const double narrow = flow->prefHeight(150);
    EXPECT_GT(narrow, flow->prefHeight(1000));
    EXPECT_GT(b->getBoundsInParent().getMaxY(), a->getBoundsInParent().getMaxY());
    a->setText("x");
    scene.pulse();
    EXPECT_LT(flow->prefHeight(150), narrow);
    flow->getChildren().remove(b);
    EXPECT_EQ(b->getLayoutBounds().getMinX(), 0);
    scene.pulse();
}

TEST(ImageViewTest, FitsAndKeepsRatio)
{
    const std::vector<unsigned char> pixels(40 * 20 * 4, 255);
    image::ImageView view(std::make_shared<image::Image>(40, 20, pixels));
    EXPECT_EQ(view.getLayoutBounds(), Bounds(0, 0, 40, 20));
    view.setFitWidth(80);
    EXPECT_EQ(view.getLayoutBounds(), Bounds(0, 0, 80, 20));
    view.setPreserveRatio(true);
    EXPECT_EQ(view.getLayoutBounds(), Bounds(0, 0, 80, 40));
}

TEST(CanvasTest, ClearedCommandsAreForgotten)
{
    canvas::Canvas c(100, 100);
    auto& g = c.getGraphicsContext2D();
    for (int i = 0; i < 10; ++i)
    {
        g.clearRect(0, 0, 100, 100);
        g.fillRect(10, 10, 20, 20);
        g.fillOval(50, 50, 10, 10);
    }
    EXPECT_EQ(g.commandCount(), 2U);
    g.setFill(Color::WHITE);
    g.fillRect(0, 0, 100, 100);
    EXPECT_EQ(g.commandCount(), 1U);
    g.save();
    g.setLineWidth(5);
    g.restore();
    EXPECT_EQ(g.getLineWidth(), 1);
}

namespace
{
    /// The corners of all figures, "x,y x,y; ...", starting with the smallest of each.
    std::string corners(const Path& path)
    {
        std::vector<std::vector<std::pair<double, double>>> figures;
        for (const auto& element : const_cast<Path&>(path).getElements())
            if (const auto* move = dynamic_cast<const MoveTo*>(element.get()))
                figures.push_back({{move->getX(), move->getY()}});
            else if (const auto* line = dynamic_cast<const LineTo*>(element.get()))
                figures.back().push_back({line->getX(), line->getY()});
        std::string result;
        for (auto& figure : figures)
        {
            std::ranges::rotate(figure, std::ranges::min_element(figure));
            result += result.empty() ? "" : "; ";
            for (const auto& [x, y] : figure)
                result += std::format("{:g},{:g} ", x, y);
            result.pop_back();
        }
        return result;
    }
    double areaOf(const Path& path)
    {
        double sum = 0;
        std::vector<std::pair<double, double>> figure;
        for (const auto& element : const_cast<Path&>(path).getElements())
            if (const auto* move = dynamic_cast<const MoveTo*>(element.get()))
                figure = {{move->getX(), move->getY()}};
            else if (const auto* line = dynamic_cast<const LineTo*>(element.get()))
                figure.push_back({line->getX(), line->getY()});
            else
                for (std::size_t i = 0; i < figure.size(); ++i)
                    sum += (figure[i].first * figure[(i + 1) % figure.size()].second - figure[(i + 1) % figure.size()].first * figure[i].second) / 2;
        return std::abs(sum);
    }
}

TEST(Shapes, CombinedShapes) // the corners of JavaFX 21
{
    const Rectangle a(0, 0, 10, 10), b(5, 5, 10, 10);
    const auto both = Shape::union_(a, b);
    EXPECT_EQ(both->getFill(), paint::Paint(Color::BLACK));
    EXPECT_TRUE(both->getStroke().isNull());
    EXPECT_EQ(corners(*both), "0,0 0,10 5,10 5,15 15,15 15,5 10,5 10,0");
    EXPECT_EQ(corners(*Shape::subtract(a, b)), "0,0 0,10 5,10 5,5 10,5 10,0");
    EXPECT_EQ(corners(*Shape::intersect(a, b)), "5,5 5,10 10,10 10,5");
    EXPECT_EQ(corners(*Shape::intersect(Rectangle(0, 0, 1, 1), Rectangle(5, 5, 1, 1))), "");
    // Equal, touching and nested shapes.
    EXPECT_EQ(corners(*Shape::union_(a, a)), "0,0 0,10 10,10 10,0");
    EXPECT_EQ(corners(*Shape::subtract(a, a)), "");
    EXPECT_EQ(corners(*Shape::union_(a, Rectangle(10, 0, 5, 10))), "0,0 0,10 15,10 15,0");
    EXPECT_EQ(corners(*Shape::union_(a, Rectangle(10, 10, 5, 5))), "0,0 0,10 10,10 10,0; 10,10 10,15 15,15 15,10");
    const auto ring = Shape::subtract(a, Rectangle(2, 2, 6, 6));
    EXPECT_EQ(ring->getElements().size(), 10);
    EXPECT_DOUBLE_EQ(areaOf(*ring), 64);
    EXPECT_FALSE(ring->contains(5, 5));
    EXPECT_TRUE(ring->contains(1, 5));
}

TEST(Shapes, CombinedCurvesOutlinesAndTransforms)
{
    const double pi = 3.14159265358979;
    const Circle circle(0, 0, 50), other(50, 0, 50);
    const double lens = 2500 * (2 * pi / 3 - std::sqrt(3) / 2);
    EXPECT_NEAR(areaOf(*Shape::intersect(circle, other)), lens, 5);
    EXPECT_NEAR(areaOf(*Shape::union_(circle, other)), 2 * 2500 * pi - lens, 10);
    EXPECT_NEAR(areaOf(*Shape::subtract(circle, other)), 2500 * pi - lens, 10);

    const auto frame = std::make_shared<Rectangle>(0, 0, 10, 10); // only an outline, moved
    frame->setFill(nullptr);
    frame->setStroke(Color::RED);
    frame->setStrokeWidth(2);
    frame->setTranslateX(100);
    const auto joined = Shape::union_(frame, std::make_shared<Rectangle>(0, 0, 1, 1));
    EXPECT_NEAR(areaOf(*joined), 12 * 12 - 8 * 8 + 1, 0.01);
    EXPECT_EQ(joined->getLayoutBounds(), cnaui::geometry::BoundingBox(0, -1, 111, 12));
    frame->setStrokeType(StrokeType::INSIDE);
    EXPECT_NEAR(areaOf(*Shape::union_(frame, frame)), 100 - 36, 0.01);
    frame->setStrokeType(StrokeType::OUTSIDE);
    EXPECT_NEAR(areaOf(*Shape::union_(frame, frame)), 14 * 14 - 100, 0.01);
    frame->setRotate(45);
    EXPECT_NEAR(areaOf(*Shape::union_(frame, frame)), 14 * 14 - 100, 0.1);
}

TEST(Shapes, CombinedStarsOverlapThemselves)
{
    const Polygon star(50, 0, 80, 95, 0, 35, 100, 35, 20, 95);
    const Rectangle all(-10, -10, 200, 200);
    const double filled = areaOf(*Shape::intersect(star, all)), rest = areaOf(*Shape::subtract(all, star));
    EXPECT_NEAR(filled + rest, 40000, 0.1);
    EXPECT_TRUE(Shape::intersect(star, all)->contains(50, 50)); // JavaFX fills polygons with the non-zero rule
}

TEST(Enums, HaveTheMethodsOfJavaFx)
{
    using namespace cnaui::scene;
    using text::FontPosture;
    using text::FontWeight;
    EXPECT_EQ(cnaui::geometry::Pos::BASELINE_RIGHT.getHpos(), cnaui::geometry::HPos::RIGHT);
    EXPECT_EQ(cnaui::geometry::Pos::BASELINE_RIGHT.getVpos(), cnaui::geometry::VPos::BASELINE);
    EXPECT_EQ(layout::Priority::max(layout::Priority::SOMETIMES, layout::Priority::ALWAYS), layout::Priority::ALWAYS);
    EXPECT_EQ(layout::Priority::min(layout::Priority::SOMETIMES, layout::Priority::ALWAYS), layout::Priority::SOMETIMES);
    EXPECT_EQ(input::KeyCode::getKeyCode("Page Up"), input::KeyCode::PAGE_UP);
    EXPECT_TRUE(input::KeyCode::F5.isFunctionKey());
    EXPECT_EQ(FontWeight::findByName("demi bold"), FontWeight::SEMI_BOLD);
    EXPECT_EQ(FontWeight::findByName("Heavy"), FontWeight::BLACK);
    EXPECT_FALSE(FontWeight::findByName("SemiBold"));
    EXPECT_EQ(FontPosture::findByName(""), FontPosture::REGULAR);
    EXPECT_EQ(FontPosture::findByName("ITALIC"), FontPosture::ITALIC);
    EXPECT_FALSE(FontPosture::findByName("oblique"));
    EXPECT_EQ(FontWeight::BLACK.getWeight(), 900);
    const std::pair<int, FontWeight> weights[] = {{-5, FontWeight::THIN}, {150, FontWeight::THIN}, {151, FontWeight::EXTRA_LIGHT}, {250, FontWeight::EXTRA_LIGHT}, {349, FontWeight::LIGHT},
                                                  {350, FontWeight::NORMAL}, {450, FontWeight::NORMAL}, {550, FontWeight::MEDIUM}, {649, FontWeight::SEMI_BOLD}, {650, FontWeight::BOLD},
                                                  {850, FontWeight::EXTRA_BOLD}, {1500, FontWeight::BLACK}};
    for (const auto& [number, weight] : weights)
        EXPECT_EQ(FontWeight::findByWeight(number), weight) << number;
    // They work like enumerations.
    const cnaui::geometry::Side side = cnaui::geometry::Side::LEFT;
    switch (side)
    {
    case cnaui::geometry::Side::LEFT: break;
    default: FAIL();
    }
}

TEST(Paints, KnowWhetherTheyAreOpaque)
{
    using namespace cnaui::scene::paint;
    EXPECT_EQ(Color::grayRgb(100), Color::rgb(100, 100, 100));
    EXPECT_TRUE(Paint(Color::RED).isOpaque());
    EXPECT_FALSE(Paint(Color::TRANSPARENT).isOpaque());
    EXPECT_FALSE(Paint().isOpaque());
    EXPECT_TRUE(LinearGradient(0, 0, 1, 1, true, CycleMethod::NO_CYCLE, {Stop(0, Color::RED), Stop(1, Color::BLUE)}).isOpaque());
    EXPECT_FALSE(LinearGradient(0, 0, 1, 1, true, CycleMethod::NO_CYCLE, {Stop(0, Color::RED), Stop(1, Color::color(1, 0, 0, 0.5))}).isOpaque());
}
