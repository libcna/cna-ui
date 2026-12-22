// SPDX-License-Identifier: MIT
// The expected colors were measured with JavaFX 21.
#include <gtest/gtest.h>

#include "CNAUI/scene/Group.hpp"
#include "CNAUI/scene/SnapshotParameters.hpp"
#include "CNAUI/scene/canvas/Canvas.hpp"
#include "CNAUI/scene/effect/Effects.hpp"
#include "CNAUI/scene/image/WritableImage.hpp"
#include "CNAUI/scene/shape/Rectangle.hpp"
#include "CNAUI/scene/text/Text.hpp"
#include "../support/UiFixture.hpp"

using namespace cnaui::scene;
using cnaui::scene::effect::BlendMode;
using cnaui::scene::paint::Color;
using cnaui::scene::shape::Rectangle;

namespace
{
    const Color base = Color::rgb(200, 100, 50), top = Color::rgb(100, 200, 150);

    std::uint32_t at(Node& node, int x, int y)
    {
        SnapshotParameters parameters;
        parameters.setFill(Color::WHITE);
        parameters.setViewport(cnaui::geometry::Rectangle2D(0, 0, 40, 40));
        return node.snapshot(parameters)->getPixelReader()->getArgb(x, y);
    }
    void expectColor(std::uint32_t actual, std::uint32_t expected, const std::string& what, int tolerance = 1)
    {
        for (const int shift : {0, 8, 16, 24})
            EXPECT_NEAR(static_cast<int>((actual >> shift) & 255), static_cast<int>((expected >> shift) & 255), tolerance) << what << std::hex << " " << actual << " instead of " << expected;
    }
    std::shared_ptr<Rectangle> box(double x, double y, double w, double h, const Color& color)
    {
        auto r = std::make_shared<Rectangle>(x, y, w, h);
        r->setFill(color);
        return r;
    }
    std::shared_ptr<Group> group(std::initializer_list<NodePtr> children)
    {
        auto g = std::make_shared<Group>();
        for (const auto& child : children)
            g->getChildren().add(child);
        return g;
    }

    using BlendTest = cnaui::test::UiTest;
}

TEST_F(BlendTest, ModesHaveTheColorsOfJavaFX)
{
    const std::tuple<BlendMode, std::uint32_t, std::uint32_t> expected[] = {
        {BlendMode::SRC_OVER, 0xff64c896, 0xff969563}, {BlendMode::ADD, 0xffffffc8, 0xffe3b17c}, {BlendMode::MULTIPLY, 0xff4e4e1d, 0xff8a5927},
        {BlendMode::SCREEN, 0xffddddaa, 0xffd2a06d}, {BlendMode::OVERLAY, 0xffbc9c3a, 0xffc17f36}, {BlendMode::DARKEN, 0xff646432, 0xff956432},
        {BlendMode::LIGHTEN, 0xffc8c896, 0xffc89563}, {BlendMode::COLOR_DODGE, 0xffffff79, 0xffe3b154}, {BlendMode::COLOR_BURN, 0xff723900, 0xff9c4e19},
        {BlendMode::HARD_LIGHT, 0xff9cbc56, 0xffb18f42}, {BlendMode::SOFT_LIGHT, 0xffbe853d, 0xffc37437}, {BlendMode::DIFFERENCE, 0xff646464, 0xff97634a},
        {BlendMode::EXCLUSION, 0xff8f8f8d, 0xffac795e}, {BlendMode::RED, 0xff646432, 0xff956432}, {BlendMode::GREEN, 0xffc8c832, 0xffc89532}, {BlendMode::BLUE, 0xffc86496, 0xffc86463}};
    for (const auto& [mode, whole, half] : expected)
    {
        const std::string name = "mode " + std::to_string(static_cast<int>(mode));
        const auto a = box(10, 10, 20, 20, top), b = box(10, 10, 20, 20, Color(top.getRed(), top.getGreen(), top.getBlue(), 0.5));
        a->setBlendMode(mode);
        b->setBlendMode(mode);
        expectColor(at(*group({box(0, 0, 40, 40, base), a}), 20, 20), whole, name);
        expectColor(at(*group({box(0, 0, 40, 40, base), b}), 20, 20), half, name + " half", 2); // rounding
    }
}

TEST_F(BlendTest, GroupsWithAModeBlendAsOne)
{
    const auto inner = box(10, 10, 20, 20, top);
    inner->setBlendMode(BlendMode::DIFFERENCE);
    const auto g = group({inner});
    const auto all = group({box(0, 0, 40, 40, base), g});
    expectColor(at(*all, 20, 20), 0xff646464, "through the group");
    g->setBlendMode(BlendMode::SRC_OVER);
    expectColor(at(*all, 20, 20), 0xff64c896, "isolated");

    const auto pair = group({box(10, 10, 20, 20, top), box(20, 20, 10, 10, Color::rgb(50, 50, 50))});
    pair->setBlendMode(BlendMode::MULTIPLY);
    const auto second = group({box(0, 0, 40, 40, base), pair});
    expectColor(at(*second, 15, 15), 0xff4e4e1d, "first child");
    expectColor(at(*second, 25, 25), 0xff271309, "second child covers the first");
}

TEST_F(BlendTest, StyleSheetsSetTheMode)
{
    const auto r = box(10, 10, 20, 20, top);
    r->setStyle("-fx-blend-mode: soft-light;");
    show(group({box(0, 0, 40, 40, base), r}), 40, 40);
    EXPECT_EQ(r->getBlendMode(), BlendMode::SOFT_LIGHT);
    expectColor(scene->snapshot()->getPixelReader()->getArgb(20, 20), 0xffbe853d, "scene");
    r->setStyle("");
    frame();
    EXPECT_FALSE(r->getBlendMode().has_value());
}

TEST_F(BlendTest, CanvasBlendsWithinItself)
{
    const auto c = std::make_shared<canvas::Canvas>(40, 40);
    auto& gc = c->getGraphicsContext2D();
    gc.setFill(base);
    gc.fillRect(0, 0, 30, 30);
    gc.setGlobalBlendMode(BlendMode::ADD);
    gc.setFill(top);
    gc.fillRect(20, 20, 20, 20);
    const auto all = group({box(0, 0, 40, 40, Color::BLUE), c});
    expectColor(at(*all, 25, 25), 0xffffffc8, "over the first rectangle");
    expectColor(at(*all, 35, 35), 0xff64c896, "over nothing");
    gc.setGlobalBlendMode(BlendMode::SRC_OVER);
    gc.applyEffect(std::make_shared<effect::ColorAdjust>(0, -1, 0, 0));
    EXPECT_EQ(gc.commandCount(), 1u);
    expectColor(at(*all, 5, 5), 0xffc8c8c8, "gray");
}

TEST_F(BlendTest, CanvasDrawsWithEffects)
{
    const auto c = std::make_shared<canvas::Canvas>(60, 40);
    auto& gc = c->getGraphicsContext2D();
    gc.scale(2, 2);
    const auto shadow = std::make_shared<effect::DropShadow>(effect::BlurType::ONE_PASS_BOX, Color::RED, 0, 0, 5, 5);
    gc.setEffect(shadow);
    gc.setFill(Color::BLUE);
    gc.fillRect(2, 2, 8, 6);
    shadow->setOffsetX(12); // too late
    expectColor(at(*c, 10, 10), 0xff0000ff, "figure");
    expectColor(at(*c, 22, 19), 0xffff0000, "the offset is not scaled");
    expectColor(at(*c, 28, 15), 0xffffffff, "behind the shadow");
    expectColor(at(*c, 6, 10), 0xff0000ff, "left");
    expectColor(at(*c, 6, 19), 0xffffffff, "below");

    // The clip cuts the shadow as well.
    const auto d = std::make_shared<canvas::Canvas>(40, 40);
    auto& other = d->getGraphicsContext2D();
    other.rect(0, 0, 30, 40);
    other.clip();
    other.setEffect(std::make_shared<effect::DropShadow>(effect::BlurType::ONE_PASS_BOX, Color::RED, 0, 0, 12, 5));
    other.fillRect(10, 4, 12, 12);
    expectColor(at(*d, 28, 12), 0xffff0000, "shadow");
    expectColor(at(*d, 32, 12), 0xffffffff, "clipped");
}

TEST_F(BlendTest, CanvasPixelsCanBeReplaced)
{
    const auto c = std::make_shared<canvas::Canvas>(40, 40);
    auto& gc = c->getGraphicsContext2D();
    gc.setFill(Color::LIME);
    gc.fillRect(0, 0, 40, 40);
    gc.setGlobalAlpha(0.5);
    gc.translate(7, 7);
    const auto writer = gc.getPixelWriter();
    writer->setColor(3, 3, Color::TRANSPARENT);
    writer->setColor(4, 4, Color::YELLOW);
    writer->setArgb(400, -3, 0xffffffff); // ignored
    EXPECT_EQ(gc.commandCount(), 1u);
    expectColor(at(*c, 3, 3), 0xffffffff, "hole");
    expectColor(at(*c, 4, 4), 0xffffff00, "pixel");
    expectColor(at(*c, 5, 5), 0xff00ff00, "the rest");
    gc.setGlobalAlpha(1);
    gc.setFill(Color::RED);
    gc.fillRect(3, 3, 5, 5);
    writer->setColor(12, 12, Color::BLUE);
    expectColor(at(*c, 11, 11), 0xffff0000, "drawn between");
    expectColor(at(*c, 12, 12), 0xff0000ff, "written after");
}

TEST_F(BlendTest, CanvasPathContainsPointsOfTheCanvas)
{
    canvas::Canvas c(40, 40);
    auto& gc = c.getGraphicsContext2D();
    gc.rect(0, 0, 10, 10);
    gc.translate(20, 20);
    EXPECT_TRUE(gc.isPointInPath(5, 5));
    EXPECT_FALSE(gc.isPointInPath(25, 25));
    gc.rect(0, 0, 5, 5);
    EXPECT_TRUE(gc.isPointInPath(22, 22));
}

TEST_F(BlendTest, MagnifiedImagesShowTheirPixelsWithoutSmoothing)
{
    const auto image = std::make_shared<image::WritableImage>(2, 1);
    image->getPixelWriter()->setColor(0, 0, Color::BLACK);
    image->getPixelWriter()->setColor(1, 0, Color::WHITE);
    const auto c = std::make_shared<canvas::Canvas>(40, 40);
    auto& gc = c->getGraphicsContext2D();
    gc.setImageSmoothing(false);
    gc.drawImage(image, 0, 0, 40, 20);
    gc.setImageSmoothing(true);
    gc.drawImage(image, 0, 20, 40, 20);
    expectColor(at(*c, 18, 10), 0xff000000, "sharp");
    expectColor(at(*c, 21, 10), 0xffffffff, "sharp");
    const auto between = at(*c, 18, 30) & 255;
    EXPECT_GT(between, 60u);
    EXPECT_LT(between, 180u);
}

TEST_F(BlendTest, TextIsStroked)
{
    const auto c = std::make_shared<canvas::Canvas>(100, 60);
    auto& gc = c->getGraphicsContext2D();
    gc.setFont(text::Font(40));
    gc.setStroke(Color::RED);
    gc.setLineWidth(3);
    gc.strokeText("H", 0, 35);
    // The left stem of the H is about four pixels wide, with an outline on both sides.
    int red = 0, white = 0;
    for (int x = 0; x < 14; ++x)
        (at(*c, x, 12) & 0xff) < 128 ? ++red : ++white;
    EXPECT_GE(red, 5);
    EXPECT_GE(white, 5);

    text::Text t("H");
    t.setFont(text::Font(40));
    const auto before = t.getBoundsInLocal(), layout = t.getLayoutBounds();
    t.setStroke(Color::RED);
    t.setStrokeWidth(40);
    EXPECT_EQ(t.getLayoutBounds(), layout);
    EXPECT_GT(t.getBoundsInLocal().getHeight(), before.getHeight());
}

TEST_F(BlendTest, TextBoundsCanBeThoseOfTheLetters)
{
    text::Text t("Hxg"); // DejaVu Sans, as measured
    t.setFont(text::Font("DejaVu Sans", 40));
    t.setBoundsType(text::TextBoundsType::VISUAL);
    const auto b = t.getLayoutBounds();
    EXPECT_NEAR(b.getMinX(), 3.93, 0.1);
    EXPECT_NEAR(b.getMinY(), -29.16, 0.1);
    EXPECT_NEAR(b.getWidth(), 71.58, 0.3);
    EXPECT_NEAR(b.getHeight(), 37.48, 0.1);
    t.setTextOrigin(cnaui::geometry::VPos::TOP);
    EXPECT_NEAR(t.getLayoutBounds().getMinY(), 0, 1e-6);
    EXPECT_NEAR(t.getLayoutBounds().getHeight(), 37.48, 0.1);
}

TEST_F(BlendTest, TextHasPropertiesForItsShapes)
{
    text::Text t("one");
    EXPECT_TRUE(t.caretShapeProperty().getValue().empty());
    t.setCaretPosition(1);
    EXPECT_EQ(t.caretShapeProperty().getValue().size(), 2u);
    t.setSelectionStart(0);
    t.setSelectionEnd(2);
    EXPECT_EQ(t.selectionShapeProperty().getValue().size(), 5u);
    const double small = t.baselineOffsetProperty().getValue();
    t.setFont(text::Font(50));
    EXPECT_GT(t.baselineOffsetProperty().getValue(), small);
}
