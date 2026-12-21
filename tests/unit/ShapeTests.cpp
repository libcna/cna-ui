// SPDX-License-Identifier: MIT
#include <gtest/gtest.h>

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
