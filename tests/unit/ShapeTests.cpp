// SPDX-License-Identifier: MIT
#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <format>
#include <tuple>

#include "CNAUI/scene/Scene.hpp"
#include "CNAUI/scene/canvas/Canvas.hpp"
#include "CNAUI/scene/image/ImageView.hpp"
#include "CNAUI/scene/shape/Arc.hpp"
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
    EXPECT_NEAR(p.getLayoutBounds().getMaxX(), 105.5, 1e-2); // half the width and, as in JavaFX, half a unit more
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

TEST(ImageViewTest, WithoutAPictureTheFitSizesCountLikeJavaFX)
{
    // tools/javafx-probes/EmptyImageViewLab (the book's ImageDragAndDrop)
    const std::tuple<double, double, bool, double, double> cases[] = {{0, 0, false, 0, 0}, {300, 300, true, 300, 300}, {300, 300, false, 300, 300}, {300, 0, true, 300, 0},
                                                                     {0, 200, true, 0, 200}, {120, 80, true, 120, 80}};
    for (const auto& [fw, fh, ratio, w, h] : cases)
    {
        image::ImageView view;
        view.setFitWidth(fw);
        view.setFitHeight(fh);
        view.setPreserveRatio(ratio);
        EXPECT_EQ(view.getLayoutBounds(), Bounds(0, 0, w, h)) << fw << "x" << fh << " " << ratio;
        EXPECT_EQ(view.prefWidth(-1), w);
        EXPECT_EQ(view.prefHeight(-1), h);
    }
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

#include "CNAUI/scene/Group.hpp"
#include "CNAUI/scene/shape/Arc.hpp"
#include "CNAUI/scene/shape/CubicCurve.hpp"
#include "CNAUI/scene/shape/Ellipse.hpp"
#include "CNAUI/scene/shape/Polyline.hpp"
#include "CNAUI/scene/shape/QuadCurve.hpp"
#include "CNAUI/scene/transform/Transform.hpp"

// The bounds of shapes with strokes and transforms, as JavaFX 21 gives them (tools/javafx-probes/ShapeLab.java).
namespace
{
    std::string number2(double value)
    {
        const double rounded = std::round(value * 100) / 100.0;
        std::string text = std::format("{}", rounded == 0 ? 0.0 : rounded);
        return text;
    }
    std::string boundsText(const Bounds& b) { return number2(b.getMinX()) + "," + number2(b.getMinY()) + " " + number2(b.getWidth()) + "x" + number2(b.getHeight()); }
    std::string both(Node& node) { return "layout " + boundsText(node.getLayoutBounds()) + " | parent " + boundsText(node.getBoundsInParent()); }
    /// For curves with a stroke, whose outline is made of short lines: a tenth of a unit may be missing or too much.
    testing::AssertionResult near(Node& node, double x, double y, double w, double h)
    {
        const Bounds b = node.getLayoutBounds();
        const bool same = std::abs(b.getMinX() - x) <= 0.1 && std::abs(b.getMinY() - y) <= 0.1 && std::abs(b.getWidth() - w) <= 0.1 && std::abs(b.getHeight() - h) <= 0.1;
        return same ? testing::AssertionSuccess() : testing::AssertionFailure() << boundsText(b);
    }
    template <typename T>
    T& stroked(T& shape, double width, StrokeType type)
    {
        shape.setStroke(Color::BLACK);
        shape.setStrokeWidth(width);
        shape.setStrokeType(type);
        return shape;
    }
}

TEST(ShapesLikeJavaFX, Strokes)
{
    Rectangle plain(10, 20, 100, 50), centered(10, 20, 100, 50), inside(10, 20, 100, 50), outside(10, 20, 100, 50);
    EXPECT_EQ(both(plain), "layout 10,20 100x50 | parent 10,20 100x50");
    EXPECT_EQ(both(stroked(centered, 4, StrokeType::CENTERED)), "layout 8,18 104x54 | parent 8,18 104x54");
    EXPECT_EQ(both(stroked(inside, 4, StrokeType::INSIDE)), "layout 10,20 100x50 | parent 10,20 100x50");
    EXPECT_EQ(both(stroked(outside, 4, StrokeType::OUTSIDE)), "layout 6,16 108x58 | parent 6,16 108x58");
    Circle circle(50, 60, 20);
    EXPECT_EQ(both(stroked(circle, 3, StrokeType::CENTERED)), "layout 28.5,38.5 43x43 | parent 28.5,38.5 43x43");
    Ellipse ellipse(50, 60, 30, 10);
    EXPECT_EQ(both(stroked(ellipse, 2, StrokeType::OUTSIDE)), "layout 18,48 64x24 | parent 18,48 64x24");
    const auto line = [](double x2, double y2, StrokeLineCap cap) {
        Line shape(10, 10, x2, y2);
        shape.setStrokeWidth(6);
        shape.setStrokeLineCap(cap);
        return both(shape);
    };
    EXPECT_EQ(line(60, 40, StrokeLineCap::SQUARE), "layout 5.76,5.76 58.49x38.49 | parent 5.76,5.76 58.49x38.49");
    EXPECT_EQ(line(60, 10, StrokeLineCap::SQUARE), "layout 7,7 56x6 | parent 7,7 56x6");
    EXPECT_EQ(line(10, 40, StrokeLineCap::SQUARE), "layout 7,7 6x36 | parent 7,7 6x36");
    EXPECT_EQ(line(60, 40, StrokeLineCap::BUTT), "layout 7,7 56x36 | parent 7,7 56x36");
    EXPECT_EQ(line(60, 10, StrokeLineCap::BUTT), "layout 10,7 50x6 | parent 10,7 50x6");
    EXPECT_EQ(line(10, 40, StrokeLineCap::BUTT), "layout 7,10 6x30 | parent 7,10 6x30");
    EXPECT_EQ(line(60, 40, StrokeLineCap::ROUND), "layout 7,7 56x36 | parent 7,7 56x36");
    EXPECT_EQ(line(60, 10, StrokeLineCap::ROUND), "layout 7,7 56x6 | parent 7,7 56x6");
    EXPECT_EQ(Line().getStrokeLineCap(), StrokeLineCap::SQUARE);
    Polygon miter(0, 0, 100, 0, 50, 20), bevel(0, 0, 100, 0, 50, 20), limited(0, 0, 100, 0, 50, 5);
    bevel.setStrokeLineJoin(StrokeLineJoin::BEVEL);
    limited.setStrokeMiterLimit(2);
    EXPECT_EQ(both(stroked(miter, 4, StrokeType::CENTERED)), "layout -10.89,-2.5 121.77x25.15 | parent -10.89,-2.5 121.77x25.15");
    EXPECT_EQ(both(stroked(bevel, 4, StrokeType::CENTERED)), "layout -1.24,-2.5 102.49x24.86 | parent -1.24,-2.5 102.49x24.86");
    EXPECT_EQ(both(stroked(limited, 4, StrokeType::CENTERED)), "layout -0.7,-2.5 101.4x10.01 | parent -0.7,-2.5 101.4x10.01");
    Polygon unstroked(0, 0, 100, 0, 50, 20), roundJoin(0, 0, 100, 0, 50, 20), inner(0, 0, 100, 0, 50, 20), outer(0, 0, 100, 0, 50, 20);
    roundJoin.setStrokeLineJoin(StrokeLineJoin::ROUND);
    EXPECT_EQ(both(unstroked), "layout 0,0 100x20 | parent 0,0 100x20");
    EXPECT_TRUE(near(stroked(roundJoin, 4, StrokeType::CENTERED), -2.5, -2.5, 105, 25));
    EXPECT_EQ(both(stroked(inner, 4, StrokeType::INSIDE)), "layout 0,0 100x20 | parent 0,0 100x20");
    EXPECT_EQ(both(stroked(outer, 4, StrokeType::OUTSIDE)), "layout -21.27,-4.5 142.54x29.31 | parent -21.27,-4.5 142.54x29.31");
    const auto polyline = [](StrokeLineCap cap) {
        Polyline shape(0, 0, 40, 30, 80, 0);
        shape.setStrokeWidth(2);
        shape.setStrokeLineCap(cap);
        return both(shape);
    };
    EXPECT_EQ(polyline(StrokeLineCap::SQUARE), "layout -1.9,-1.9 83.8x33.65 | parent -1.9,-1.9 83.8x33.65");
    EXPECT_EQ(polyline(StrokeLineCap::BUTT), "layout -1.1,-1.3 82.2x33.05 | parent -1.1,-1.3 82.2x33.05");
    EXPECT_EQ(polyline(StrokeLineCap::ROUND), "layout -1.5,-1.5 83x33.25 | parent -1.5,-1.5 83x33.25");
    Path open(std::make_shared<MoveTo>(10, 10), std::make_shared<LineTo>(60, 10), std::make_shared<LineTo>(60, 50));
    Path closed(std::make_shared<MoveTo>(10, 10), std::make_shared<LineTo>(60, 10), std::make_shared<LineTo>(60, 50), std::make_shared<ClosePath>());
    Path filled(std::make_shared<MoveTo>(10, 10), std::make_shared<LineTo>(60, 10), std::make_shared<LineTo>(60, 50), std::make_shared<ClosePath>());
    filled.setStroke(nullptr);
    filled.setFill(Color::RED);
    EXPECT_EQ(both(stroked(open, 4, StrokeType::CENTERED)), "layout 7.5,7.5 55x45 | parent 7.5,7.5 55x45");
    EXPECT_EQ(both(stroked(closed, 4, StrokeType::CENTERED)), "layout 3.8,7.5 58.7x47.16 | parent 3.8,7.5 58.7x47.16");
    EXPECT_EQ(both(filled), "layout 10,10 50x40 | parent 10,10 50x40");
    Arc arc(50, 50, 40, 20, 0, 90), chord(50, 50, 40, 20, 0, 90);
    chord.setType(ArcType::CHORD);
    EXPECT_TRUE(near(stroked(arc, 4, StrokeType::CENTERED), 47.5, 27.5, 45, 25));
    EXPECT_TRUE(near(stroked(chord, 4, StrokeType::CENTERED), 41.03, 27.5, 51.47, 26.24));
    QuadCurve quad(0, 0, 50, 100, 100, 0);
    EXPECT_TRUE(near(stroked(quad, 4, StrokeType::CENTERED), -3.18, -3.18, 106.37, 55.68));
    Rectangle roundRect(10, 20, 100, 50);
    roundRect.setArcWidth(20);
    roundRect.setArcHeight(20);
    EXPECT_EQ(both(stroked(roundRect, 4, StrokeType::CENTERED)), "layout 8,18 104x54 | parent 8,18 104x54");
}

TEST(ShapesLikeJavaFX, Curves)
{
    Arc open(50, 50, 40, 20, 0, 90), pie(50, 50, 40, 20, 45, 180);
    pie.setType(ArcType::ROUND);
    EXPECT_EQ(both(open), "layout 50,30 40x20 | parent 50,30 40x20");
    EXPECT_EQ(both(pie), "layout 10,30 68.28x34.14 | parent 10,30 68.28x34.14");
    QuadCurve quad(0, 0, 50, 100, 100, 0);
    EXPECT_EQ(both(quad), "layout 0,0 100x50 | parent 0,0 100x50");
    CubicCurve cubic(0, 0, 30, 90, 70, -40, 100, 0);
    EXPECT_EQ(both(cubic), "layout 0,-7.87 100x40.34 | parent 0,-7.87 100x40.34");
    Path path(std::make_shared<MoveTo>(10, 10), std::make_shared<LineTo>(60, 10), std::make_shared<QuadCurveTo>(80, 40, 60, 70), std::make_shared<ArcTo>(20, 20, 0, 10, 70, false, true),
              std::make_shared<ClosePath>());
    EXPECT_EQ(both(path), "layout 9,9 62x87 | parent 9,9 62x87");
    SVGPath svg;
    svg.setContent("M10 10 H 90 V 60 Q 50 100 10 60 Z");
    EXPECT_EQ(both(svg), "layout 10,10 80x70 | parent 10,10 80x70");
}

TEST(ShapesLikeJavaFX, Transforms)
{
    using namespace cnaui::scene::transform;
    Rectangle rotated(0, 0, 100, 50), scaled(10, 10, 100, 50), moved(10, 10, 100, 50), listed(0, 0, 100, 50), sheared(0, 0, 100, 50), pivot(0, 0, 100, 50), rounded(0, 0, 100, 50);
    rotated.setRotate(30);
    EXPECT_EQ(both(rotated), "layout 0,0 100x50 | parent -5.8,-21.65 111.6x93.3");
    scaled.setScaleX(2);
    scaled.setScaleY(0.5);
    EXPECT_EQ(both(scaled), "layout 10,10 100x50 | parent -40,22.5 200x25");
    moved.setTranslateX(7);
    moved.setLayoutX(20);
    moved.setLayoutY(5);
    EXPECT_EQ(both(moved), "layout 10,10 100x50 | parent 37,15 100x50");
    listed.getTransforms().addAll(std::make_shared<Rotate>(90, 0, 0), std::make_shared<Translate>(10, 20), std::make_shared<Scale>(2, 2));
    EXPECT_EQ(both(listed), "layout 0,0 100x50 | parent -120,10 100x200");
    sheared.getTransforms().add(std::make_shared<Shear>(0.5, 0));
    EXPECT_EQ(both(sheared), "layout 0,0 100x50 | parent 0,0 125x50");
    pivot.getTransforms().add(std::make_shared<Rotate>(45, 100, 50));
    EXPECT_EQ(both(pivot), "layout 0,0 100x50 | parent 29.29,-56.07 106.07x106.07");
    // JavaFX turns the outline itself, not the box around it.
    rounded.setArcWidth(20);
    rounded.setArcHeight(20);
    rounded.setRotate(45);
    EXPECT_EQ(both(rounded), "layout 0,0 100x50 | parent 1.11,-23.89 97.78x97.78");

    auto circle = std::make_shared<Circle>(100, 50, 10);
    stroked(*circle, 2, StrokeType::OUTSIDE);
    auto group = std::make_shared<Group>(std::make_shared<Rectangle>(10, 10, 20, 20), circle);
    group->setRotate(90);
    EXPECT_EQ(both(*group), "layout 10,10 102x52 | parent 35,-15 52x102");
    Rectangle clipped(0, 0, 100, 50);
    clipped.setClip(std::make_shared<Circle>(0, 0, 30));
    EXPECT_EQ(both(clipped), "layout 0,0 100x50 | parent 0,0 30x30");
}

TEST(Shapes, StrokedBoundsOfArcsAndLinesLikeJavaFX)
{
    // tools/javafx-probes/ShapeBoundsLab2, the shapes of the book's ArcTest and LineTest (JavaFX computes in floats).
    using cnaui::scene::shape::Arc;
    using cnaui::scene::shape::ArcType;
    using cnaui::scene::shape::Line;
    const auto near = [](const cnaui::geometry::Bounds& b, double x, double y, double w, double h, const char* what) {
        EXPECT_NEAR(b.getMinX(), x, 1e-5) << what;
        EXPECT_NEAR(b.getMinY(), y, 1e-5) << what;
        EXPECT_NEAR(b.getWidth(), w, 1e-5) << what;
        EXPECT_NEAR(b.getHeight(), h, 1e-5) << what;
    };
    for (const auto type : {ArcType::OPEN, ArcType::CHORD, ArcType::ROUND})
    {
        Arc arc(0, 0, 50, 100, 0, 90);
        arc.setType(type);
        near(arc.getLayoutBounds(), type == ArcType::ROUND ? 0 : 3.0616168932349032E-15, -100, 50, 100, "without a stroke");
        arc.setStroke(cnaui::scene::paint::Color::BLACK);
        if (type == ArcType::CHORD)
            near(arc.getLayoutBounds(), -1.30902099609375, -101, 52.30902099609375, 103.61803436279297, "CHORD");
        else
            near(arc.getLayoutBounds(), -1, -101, 52, 102, type == ArcType::OPEN ? "OPEN" : "ROUND");
    }
    near(Line().getLayoutBounds(), -0.7071067690849304, -0.7071067690849304, 1.4142135381698608, 1.4142135381698608, "a line of no length");
    Line level(0, 0, 50, 0);
    near(level.getLayoutBounds(), -0.5, -0.5, 51, 1, "a level line");
}

#include "CNAUI/scene/shape/CubicCurveTo.hpp"
#include "CNAUI/scene/shape/LineTo.hpp"
#include "CNAUI/scene/shape/MoveTo.hpp"
#include "CNAUI/scene/text/Text.hpp"

// Turned or sheared, a shape's bounds in its parent are those of its turned outline, as JavaFX 21 gives them
// (tools/javafx-probes/TurnedOutlineLab): not of its turned box. A stroke is turned with it and reaches half a unit
// farther; along curves JavaFX's stroke reaches up to a fifth of a unit farther still. A text is its box turned.
TEST(ShapeBounds, TurnedShapesHaveTheBoundsOfTheirTurnedOutlineLikeJavaFX)
{
    const auto arc = [](ArcType type) {
        auto a = std::make_shared<Arc>(50, 50, 60, 30, 20, 120);
        a->setType(type);
        return a;
    };
    const auto rounded = [] {
        auto r = std::make_shared<Rectangle>(10, 20, 100, 60);
        r->setArcWidth(40);
        r->setArcHeight(30);
        return r;
    };
    const auto svg = [] {
        auto s = std::make_shared<SVGPath>();
        s->setContent("M 0 0 Q 50 -60 100 0 L 50 50 Z");
        return s;
    };
    const auto path = [] { return std::make_shared<Path>(std::make_shared<MoveTo>(0, 0), std::make_shared<CubicCurveTo>(40, -60, 80, 60, 120, 0), std::make_shared<LineTo>(60, 40)); };
    struct Case
    {
        const char* name;
        std::shared_ptr<Shape> shape;
        bool stroked;
        std::array<double, 4> turned, sheared, rotated; // setRotate(30), a Shear(0.4, 0.2), a Rotate(-50, 10, 20)
    };
    const std::vector<Case> cases{
        {"open arc", arc(ArcType::OPEN), false, {10.469594, 5.011994, 84.121178, 58.991119}, {16.323883, 27.688992, 105.953430, 33.326714}, {14.376489, -41.202354, 72.697632, 72.658371}},
        {"round arc", arc(ArcType::ROUND), false, {13.034745, 5.699324, 84.121185, 58.991119}, {16.323883, 27.688992, 105.953430, 33.326714}, {14.376489, -41.202354, 72.697632, 72.658371}},
        {"quad curve", std::make_shared<QuadCurve>(0, 0, 60, -80, 120, 0), false, {-1.961524, -43.815701, 103.923050, 71.136208}, {0, -28.9, 120, 52.900002}, {-15.958949, -77.410545, 81.344696, 92.215240}},
        {"path", path(), false, {13.708349, -33.797264, 103.923050, 70.633003}, {0, -12.691879, 120, 64.691879}, {-14.102806, -77.120644, 81.842598, 91.925339}},
        {"polygon", std::make_shared<Polygon>(0, 0, 100, 20, 40, 70), false, {23.839746, -20.310888, 76.961525, 80.621780}, {0, 0, 108, 78}, {-11.748765, -48.944000, 79.599648, 78.102051}},
        {"rounded rectangle", rounded(), false, {7.639846, 5.615211, 104.720299, 88.769577}, {23.113890, 25.471983, 113.772217, 73.056030}, {17.103693, -49.746433, 96.034042, 101.455681}},
        {"svg path", svg(), false, {11.698730, -30.655083, 86.602539, 75.296097}, {0, -20.833334, 100, 80.833336}, {-13.827445, -61.800663, 72.520279, 76.605354}},
        {"text", std::make_shared<cnaui::scene::text::Text>(10, 30, "Hello"), false, {8.424074, 10.709141, 36.102531, 29.580742}, {17.173243, 19.933105, 39.003807, 21.722950}, {8.416667, -6.570262, 32.772697, 34.968872}},
        {"open arc, stroke 6", arc(ArcType::OPEN), true, {7.231521, 1.572234, 91.461838, 66.290710}, {11.294465, 24.129515, 115.937805, 41.445229}, {10.434991, -44.702457, 80.338547, 80.099976}},
        {"chord arc, stroke 6", arc(ArcType::CHORD), true, {0.576293, 2.350084, 98.120872, 69.234779}, {7.185225, 24.129515, 123.326965, 42.215500}, {9.429762, -44.702457, 84.931984, 85.339050}},
        {"round arc, stroke 6", arc(ArcType::ROUND), true, {6.482091, 2.558371, 94.594299, 67.424873}, {9.367296, 24.129515, 119.485168, 40.529800}, {9.963555, -44.702457, 82.582458, 82.047058}},
        {"polygon, stroke 6", std::make_shared<Polygon>(0, 0, 100, 20, 40, 70), true, {20.472170, -27.607454, 87.670059, 91.792038}, {-8.068664, -5.909374, 122.623962, 88.839523}, {-19.268816, -55.707134, 90.640968, 88.954453}},
        {"polyline, stroke 6", std::make_shared<Polyline>(0, 0, 100, 20, 40, 70), true, {19.853682, -25.800613, 88.529007, 89.322716}, {-4.265429, -4.500769, 118.820724, 87.149170}, {-16.465702, -55.707134, 87.837860, 88.375351}},
        {"line, stroke 6", std::make_shared<Line>(0, 0, 100, 40), true, {11.985947, -27.033291, 76.028107, 94.066589}, {-3.731099, -4.733854, 123.462204, 69.467712}, {-16.310297, -40.649780, 104.043602, 60.016006}},
        {"quad curve, stroke 6", std::make_shared<QuadCurve>(0, 0, 60, -80, 120, 0), true, {-6.098830, -47.331680, 112.197662, 78.569878}, {-4.46, -32.622017, 129.399994, 61.202019}, {-19.501465, -80.910324, 88.546547, 99.818077}},
        {"path, stroke 6", path(), true, {9.925398, -38.894344, 123.717773, 77.654411}, {-4.327432, -16.262108, 131.317429, 72.755951}, {-17.605669, -92.859489, 88.848320, 111.885948}},
        {"rounded rectangle, stroke 6", rounded(), true, {4.109341, 2.128439, 111.781311, 95.743126}, {19.355295, 21.927582, 121.289436, 80.144836}, {13.596702, -53.270969, 103.048027, 108.504753}},
        {"svg path, stroke 6", svg(), true, {7.902541, -34.160805, 94.632141, 83.059296}, {-4.484901, -24.563774, 109.117081, 89.306419}, {-17.358932, -65.300659, 79.801819, 83.832710}},
    };
    const auto check = [](const Case& c, const char* how, const Bounds& b, const std::array<double, 4>& expected) {
        // Within float precision; along curves with a stroke JavaFX's outline reaches up to a fifth of a unit farther.
        const bool curved = c.stroked && (std::string_view(c.name).find("curve") != std::string_view::npos || std::string_view(c.name).find("path") != std::string_view::npos ||
                                          std::string_view(c.name).find("rounded") != std::string_view::npos);
        const double within = curved ? 0.2 : 1e-3;
        const double got[] = {b.getMinX(), b.getMinY(), b.getWidth(), b.getHeight()};
        for (int k = 0; k < 4; ++k)
            EXPECT_NEAR(got[k], expected[static_cast<std::size_t>(k)], within) << c.name << ", " << how << ", value " << k;
    };
    for (const Case& c : cases)
    {
        Shape& s = *c.shape;
        s.setFill(Color::GRAY);
        if (c.stroked)
        {
            s.setStroke(Color::BLACK);
            s.setStrokeWidth(6);
        }
        else
            s.setStroke(cnaui::scene::paint::Paint());
        s.setRotate(30);
        check(c, "turned", s.getBoundsInParent(), c.turned);
        s.setRotate(0);
        s.getTransforms().setAll(transform::Transform::shear(0.4, 0.2));
        check(c, "sheared", s.getBoundsInParent(), c.sheared);
        s.getTransforms().setAll(transform::Transform::rotate(-50, 10, 20));
        check(c, "rotated", s.getBoundsInParent(), c.rotated);
    }
    // A line without a stroke draws nothing and has no bounds.
    Line line(0, 0, 100, 40);
    line.setStroke(cnaui::scene::paint::Paint());
    EXPECT_TRUE(line.getLayoutBounds().isEmpty());
    line.setRotate(30);
    EXPECT_TRUE(line.getBoundsInParent().isEmpty());
}

#include "CNAUI/scene/paint/LinearGradient.hpp"
#include "CNAUI/scene/shape/ArcTo.hpp"
#include "CNAUI/scene/shape/ClosePath.hpp"
#include "CNAUI/scene/shape/HLineTo.hpp"
#include "CNAUI/scene/shape/QuadCurveTo.hpp"
#include "CNAUI/scene/shape/VLineTo.hpp"

// Shapes, texts and the elements of paths are written as JavaFX 21 writes them (tools/javafx-probes/ShapeToStringLab).
TEST(ShapeText, ShapesAreWrittenLikeJavaFX)
{
    EXPECT_EQ(Rectangle(1, 2, 30, 40).toString(), "Rectangle[x=1.0, y=2.0, width=30.0, height=40.0, fill=0x000000ff]");
    Rectangle styled(1.5, 2.25, 30, 40);
    styled.setId("box");
    styled.getStyleClass().addAll("a", "b");
    styled.setArcWidth(5);
    styled.setArcHeight(6);
    styled.setStroke(Color::RED);
    styled.setStrokeWidth(3);
    styled.setFill(cnaui::scene::paint::Paint());
    EXPECT_EQ(styled.toString(), "Rectangle[id=box, x=1.5, y=2.25, width=30.0, height=40.0, fill=null, stroke=0xff0000ff, strokeWidth=3.0]");
    EXPECT_EQ(Rectangle().toString(), "Rectangle[x=0.0, y=0.0, width=0.0, height=0.0, fill=0x000000ff]");
    EXPECT_EQ(Circle(5, 6, 7).toString(), "Circle[centerX=5.0, centerY=6.0, radius=7.0, fill=0x000000ff]");
    Circle stroked(5, Color::GREEN);
    stroked.setStroke(Color::BLACK);
    EXPECT_EQ(stroked.toString(), "Circle[centerX=0.0, centerY=0.0, radius=5.0, fill=0x008000ff, stroke=0x000000ff, strokeWidth=1.0]");
    EXPECT_EQ(Ellipse(1, 2, 3, 4).toString(), "Ellipse[centerX=1.0, centerY=2.0, radiusX=3.0, radiusY=4.0, fill=0x000000ff]");
    EXPECT_EQ(Line(1, 2, 3, 4).toString(), "Line[startX=1.0, startY=2.0, endX=3.0, endY=4.0, stroke=0x000000ff, strokeWidth=1.0]");
    Arc arc(1, 2, 3, 4, 5, 6);
    arc.setType(ArcType::ROUND);
    EXPECT_EQ(arc.toString(), "Arc[centerX=1.0, centerY=2.0, radiusX=3.0, radiusY=4.0, startAngle=5.0, length=6.0, type=ROUND, fill=0x000000ff]");
    EXPECT_EQ(Polygon(1, 2, 3, 4, 5, 6).toString(), "Polygon[points=[1.0, 2.0, 3.0, 4.0, 5.0, 6.0], fill=0x000000ff]");
    EXPECT_EQ(Polyline(1, 2, 3, 4).toString(), "Polyline[points=[1.0, 2.0, 3.0, 4.0], fill=null, stroke=0x000000ff, strokeWidth=1.0]");
    EXPECT_EQ(Path(std::make_shared<MoveTo>(1, 2), std::make_shared<LineTo>(3, 4), std::make_shared<ClosePath>()).toString(),
              "Path[elements=[MoveTo[x=1.0, y=2.0], LineTo[x=3.0, y=4.0], ClosePath], fill=null, fillRule=NON_ZERO, stroke=0x000000ff, strokeWidth=1.0]");
    EXPECT_EQ(CubicCurve(1, 2, 3, 4, 5, 6, 7, 8).toString(),
              "CubicCurve[startX=1.0, startY=2.0, controlX1=3.0, controlY1=4.0, controlX2=5.0, controlY2=6.0, endX=7.0, endY=8.0, fill=0x000000ff]");
    EXPECT_EQ(QuadCurve(1, 2, 3, 4, 5, 6).toString(), "QuadCurve[startX=1.0, startY=2.0, controlX=3.0, controlY=4.0, endX=5.0, endY=6.0, fill=0x000000ff]");
    SVGPath svg;
    svg.setContent("M 0 0 L 1 1");
    EXPECT_EQ(svg.toString(), "SVGPath[content=\"M 0 0 L 1 1\", fill=0x000000ff, fillRule=NON_ZERO]");
    cnaui::scene::text::Text text(1, 2, "Hello");
    text.setFont(cnaui::scene::text::Font::font("System", 13));
    EXPECT_EQ(text.toString(), "Text[text=\"Hello\", x=1.0, y=2.0, alignment=LEFT, origin=BASELINE, boundsType=LOGICAL, font=Font[name=System Regular, family=System, "
                               "style=Regular, size=13.0], fontSmoothingType=GRAY, fill=0x000000ff]");
    text.setId("t");
    text.setStroke(Color::RED);
    EXPECT_EQ(text.toString(), "Text[id=t, text=\"Hello\", x=1.0, y=2.0, alignment=LEFT, origin=BASELINE, boundsType=LOGICAL, font=Font[name=System Regular, family=System, "
                               "style=Regular, size=13.0], fontSmoothingType=GRAY, fill=0x000000ff, stroke=0xff0000ff, strokeWidth=1.0]");
    // The elements of paths, with JavaFX's own names and spelling.
    EXPECT_EQ(HLineTo(3).toString(), "HLineTo[x=3.0]");
    EXPECT_EQ(VLineTo(4).toString(), "VLineTo[y=4.0]");
    EXPECT_EQ(CubicCurveTo(1, 2, 3, 4, 5, 6).toString(), "CubicCurveTo[x=5.0, y=6.0, controlX1=1.0, controlY1=2.0, controlX2=3.0, controlY2=4.0]");
    EXPECT_EQ(QuadCurveTo(1, 2, 3, 4).toString(), "CubicCurveTo[x=3.0, y=4.0, controlX=1.0, controlY=2.0]");
    EXPECT_EQ(ArcTo(1, 2, 3, 4, 5, true, false).toString(), "ArcTo[x=4.0, y=5.0, radiusX=1.0, radiusY=2.0, xAxisRotation=3.0, lartArcFlag]");
    EXPECT_EQ(ArcTo(1, 2, 3, 4, 5, true, true).toString(), "ArcTo[x=4.0, y=5.0, radiusX=1.0, radiusY=2.0, xAxisRotation=3.0, lartArcFlag, sweepFlag]");
    EXPECT_EQ(ClosePath().toString(), "ClosePath");
}
