// SPDX-License-Identifier: MIT
// What a graphics context tells of its state, next to JavaFX 21 (~/deps/cnaui-javafx-probes/CanvasStateLab.java): the
// defaults, the values that it refuses, and what save() and restore() keep. The output of JavaFX stands below.
#include "UiFixture.hpp"

#include <cmath>
#include <format>
#include <limits>

#include "CNAUI/detail/JavaFormat.hpp"
#include "CNAUI/reflect/EnumNames.hpp"
#include "CNAUI/scene/canvas/Canvas.hpp"
#include "CNAUI/scene/transform/Affine.hpp"

using namespace cnaui::scene;
using cnaui::detail::javaText;
using cnaui::scene::canvas::Canvas;
using cnaui::scene::canvas::GraphicsContext;
using cnaui::scene::paint::Color;

namespace
{
    const char* const JAVAFX = R"fx(
new: fill 0x000000ff stroke 0x000000ff width 1.0 cap SQUARE join MITER miter 10.0 dashes null offset 0.0 alpha 1.0 blend SRC_OVER align LEFT baseline BASELINE rule NON_ZERO smoothing true font smoothing GRAY font System Regular 13.0 effect null | 1.000 0.000 0.000 / 0.000 1.000 0.000
canvas: 100.0 x 50.0 same context true of canvas true resizable false pref 100.0 min 100.0 max 100.0
set everything: fill 0xff0000ff stroke 0x0000ffff width 3.0 cap ROUND join BEVEL miter 4.0 dashes [5.0 2.0] offset 1.5 alpha 0.5 blend MULTIPLY align CENTER baseline TOP rule EVEN_ODD smoothing false font smoothing LCD font System Regular 20.0 effect null | 1.000 0.000 0.000 / 0.000 1.000 0.000
line width 0: fill 0xff0000ff stroke 0x0000ffff width 3.0 cap ROUND join BEVEL miter 4.0 dashes [5.0 2.0] offset 1.5 alpha 0.5 blend MULTIPLY align CENTER baseline TOP rule EVEN_ODD smoothing false font smoothing LCD font System Regular 20.0 effect null | 1.000 0.000 0.000 / 0.000 1.000 0.000
line width -1: fill 0xff0000ff stroke 0x0000ffff width 3.0 cap ROUND join BEVEL miter 4.0 dashes [5.0 2.0] offset 1.5 alpha 0.5 blend MULTIPLY align CENTER baseline TOP rule EVEN_ODD smoothing false font smoothing LCD font System Regular 20.0 effect null | 1.000 0.000 0.000 / 0.000 1.000 0.000
line width NaN: fill 0xff0000ff stroke 0x0000ffff width 3.0 cap ROUND join BEVEL miter 4.0 dashes [5.0 2.0] offset 1.5 alpha 0.5 blend MULTIPLY align CENTER baseline TOP rule EVEN_ODD smoothing false font smoothing LCD font System Regular 20.0 effect null | 1.000 0.000 0.000 / 0.000 1.000 0.000
line width infinite: fill 0xff0000ff stroke 0x0000ffff width 3.0 cap ROUND join BEVEL miter 4.0 dashes [5.0 2.0] offset 1.5 alpha 0.5 blend MULTIPLY align CENTER baseline TOP rule EVEN_ODD smoothing false font smoothing LCD font System Regular 20.0 effect null | 1.000 0.000 0.000 / 0.000 1.000 0.000
miter 0: fill 0xff0000ff stroke 0x0000ffff width 3.0 cap ROUND join BEVEL miter 4.0 dashes [5.0 2.0] offset 1.5 alpha 0.5 blend MULTIPLY align CENTER baseline TOP rule EVEN_ODD smoothing false font smoothing LCD font System Regular 20.0 effect null | 1.000 0.000 0.000 / 0.000 1.000 0.000
miter -1: fill 0xff0000ff stroke 0x0000ffff width 3.0 cap ROUND join BEVEL miter 4.0 dashes [5.0 2.0] offset 1.5 alpha 0.5 blend MULTIPLY align CENTER baseline TOP rule EVEN_ODD smoothing false font smoothing LCD font System Regular 20.0 effect null | 1.000 0.000 0.000 / 0.000 1.000 0.000
alpha 2: fill 0xff0000ff stroke 0x0000ffff width 3.0 cap ROUND join BEVEL miter 4.0 dashes [5.0 2.0] offset 1.5 alpha 2.0 blend MULTIPLY align CENTER baseline TOP rule EVEN_ODD smoothing false font smoothing LCD font System Regular 20.0 effect null | 1.000 0.000 0.000 / 0.000 1.000 0.000
alpha -1: fill 0xff0000ff stroke 0x0000ffff width 3.0 cap ROUND join BEVEL miter 4.0 dashes [5.0 2.0] offset 1.5 alpha -1.0 blend MULTIPLY align CENTER baseline TOP rule EVEN_ODD smoothing false font smoothing LCD font System Regular 20.0 effect null | 1.000 0.000 0.000 / 0.000 1.000 0.000
alpha NaN: fill 0xff0000ff stroke 0x0000ffff width 3.0 cap ROUND join BEVEL miter 4.0 dashes [5.0 2.0] offset 1.5 alpha NaN blend MULTIPLY align CENTER baseline TOP rule EVEN_ODD smoothing false font smoothing LCD font System Regular 20.0 effect null | 1.000 0.000 0.000 / 0.000 1.000 0.000
fill null: fill 0xff0000ff stroke 0x0000ffff width 3.0 cap ROUND join BEVEL miter 4.0 dashes [5.0 2.0] offset 1.5 alpha NaN blend MULTIPLY align CENTER baseline TOP rule EVEN_ODD smoothing false font smoothing LCD font System Regular 20.0 effect null | 1.000 0.000 0.000 / 0.000 1.000 0.000
stroke null: fill 0xff0000ff stroke 0x0000ffff width 3.0 cap ROUND join BEVEL miter 4.0 dashes [5.0 2.0] offset 1.5 alpha NaN blend MULTIPLY align CENTER baseline TOP rule EVEN_ODD smoothing false font smoothing LCD font System Regular 20.0 effect null | 1.000 0.000 0.000 / 0.000 1.000 0.000
font null: fill 0xff0000ff stroke 0x0000ffff width 3.0 cap ROUND join BEVEL miter 4.0 dashes [5.0 2.0] offset 1.5 alpha NaN blend MULTIPLY align CENTER baseline TOP rule EVEN_ODD smoothing false font smoothing LCD font System Regular 20.0 effect null | 1.000 0.000 0.000 / 0.000 1.000 0.000
cap null: fill 0xff0000ff stroke 0x0000ffff width 3.0 cap ROUND join BEVEL miter 4.0 dashes [5.0 2.0] offset 1.5 alpha NaN blend MULTIPLY align CENTER baseline TOP rule EVEN_ODD smoothing false font smoothing LCD font System Regular 20.0 effect null | 1.000 0.000 0.000 / 0.000 1.000 0.000
blend null: fill 0xff0000ff stroke 0x0000ffff width 3.0 cap ROUND join BEVEL miter 4.0 dashes [5.0 2.0] offset 1.5 alpha NaN blend MULTIPLY align CENTER baseline TOP rule EVEN_ODD smoothing false font smoothing LCD font System Regular 20.0 effect null | 1.000 0.000 0.000 / 0.000 1.000 0.000
align null: fill 0xff0000ff stroke 0x0000ffff width 3.0 cap ROUND join BEVEL miter 4.0 dashes [5.0 2.0] offset 1.5 alpha NaN blend MULTIPLY align CENTER baseline TOP rule EVEN_ODD smoothing false font smoothing LCD font System Regular 20.0 effect null | 1.000 0.000 0.000 / 0.000 1.000 0.000
baseline null: fill 0xff0000ff stroke 0x0000ffff width 3.0 cap ROUND join BEVEL miter 4.0 dashes [5.0 2.0] offset 1.5 alpha NaN blend MULTIPLY align CENTER baseline TOP rule EVEN_ODD smoothing false font smoothing LCD font System Regular 20.0 effect null | 1.000 0.000 0.000 / 0.000 1.000 0.000
rule null: fill 0xff0000ff stroke 0x0000ffff width 3.0 cap ROUND join BEVEL miter 4.0 dashes [5.0 2.0] offset 1.5 alpha NaN blend MULTIPLY align CENTER baseline TOP rule EVEN_ODD smoothing false font smoothing LCD font System Regular 20.0 effect null | 1.000 0.000 0.000 / 0.000 1.000 0.000
dashes with a negative: fill 0xff0000ff stroke 0x0000ffff width 3.0 cap ROUND join BEVEL miter 4.0 dashes [5.0 2.0] offset 1.5 alpha NaN blend MULTIPLY align CENTER baseline TOP rule EVEN_ODD smoothing false font smoothing LCD font System Regular 20.0 effect null | 1.000 0.000 0.000 / 0.000 1.000 0.000
dashes of zeros: fill 0xff0000ff stroke 0x0000ffff width 3.0 cap ROUND join BEVEL miter 4.0 dashes null offset 1.5 alpha NaN blend MULTIPLY align CENTER baseline TOP rule EVEN_ODD smoothing false font smoothing LCD font System Regular 20.0 effect null | 1.000 0.000 0.000 / 0.000 1.000 0.000
dashes odd: fill 0xff0000ff stroke 0x0000ffff width 3.0 cap ROUND join BEVEL miter 4.0 dashes [1.0 2.0 3.0 1.0 2.0 3.0] offset 1.5 alpha NaN blend MULTIPLY align CENTER baseline TOP rule EVEN_ODD smoothing false font smoothing LCD font System Regular 20.0 effect null | 1.000 0.000 0.000 / 0.000 1.000 0.000
dashes none: fill 0xff0000ff stroke 0x0000ffff width 3.0 cap ROUND join BEVEL miter 4.0 dashes null offset 1.5 alpha NaN blend MULTIPLY align CENTER baseline TOP rule EVEN_ODD smoothing false font smoothing LCD font System Regular 20.0 effect null | 1.000 0.000 0.000 / 0.000 1.000 0.000
dashes null: fill 0xff0000ff stroke 0x0000ffff width 3.0 cap ROUND join BEVEL miter 4.0 dashes null offset 1.5 alpha NaN blend MULTIPLY align CENTER baseline TOP rule EVEN_ODD smoothing false font smoothing LCD font System Regular 20.0 effect null | 1.000 0.000 0.000 / 0.000 1.000 0.000
dash offset NaN: fill 0xff0000ff stroke 0x0000ffff width 3.0 cap ROUND join BEVEL miter 4.0 dashes null offset 1.5 alpha NaN blend MULTIPLY align CENTER baseline TOP rule EVEN_ODD smoothing false font smoothing LCD font System Regular 20.0 effect null | 1.000 0.000 0.000 / 0.000 1.000 0.000
save: fill 0xff0000ff stroke 0x0000ffff width 3.0 cap ROUND join BEVEL miter 4.0 dashes null offset 1.5 alpha NaN blend MULTIPLY align CENTER baseline TOP rule EVEN_ODD smoothing false font smoothing LCD font System Regular 20.0 effect null | 1.000 0.000 0.000 / 0.000 1.000 0.000
change after save: fill 0x008000ff stroke 0x0000ffff width 9.0 cap ROUND join BEVEL miter 4.0 dashes [7.0 7.0] offset 1.5 alpha 1.0 blend MULTIPLY align CENTER baseline TOP rule EVEN_ODD smoothing false font smoothing LCD font System Regular 8.0 effect null | 2.000 0.000 10.000 / 0.000 3.000 20.000
save again: fill 0x008000ff stroke 0x0000ffff width 9.0 cap ROUND join BEVEL miter 4.0 dashes [7.0 7.0] offset 1.5 alpha 1.0 blend MULTIPLY align CENTER baseline TOP rule EVEN_ODD smoothing false font smoothing LCD font System Regular 8.0 effect null | 2.000 0.000 10.000 / 0.000 3.000 20.000
rotate: fill 0x008000ff stroke 0x0000ffff width 9.0 cap ROUND join BEVEL miter 4.0 dashes [7.0 7.0] offset 1.5 alpha 1.0 blend MULTIPLY align CENTER baseline TOP rule EVEN_ODD smoothing false font smoothing LCD font System Regular 8.0 effect null | 0.000 -2.000 10.000 / 3.000 -0.000 20.000
restore: fill 0x008000ff stroke 0x0000ffff width 9.0 cap ROUND join BEVEL miter 4.0 dashes [7.0 7.0] offset 1.5 alpha 1.0 blend MULTIPLY align CENTER baseline TOP rule EVEN_ODD smoothing false font smoothing LCD font System Regular 8.0 effect null | 2.000 0.000 10.000 / 0.000 3.000 20.000
restore again: fill 0xff0000ff stroke 0x0000ffff width 3.0 cap ROUND join BEVEL miter 4.0 dashes null offset 1.5 alpha NaN blend MULTIPLY align CENTER baseline TOP rule EVEN_ODD smoothing false font smoothing LCD font System Regular 20.0 effect null | 1.000 0.000 0.000 / 0.000 1.000 0.000
restore with nothing saved: fill 0xff0000ff stroke 0x0000ffff width 3.0 cap ROUND join BEVEL miter 4.0 dashes null offset 1.5 alpha NaN blend MULTIPLY align CENTER baseline TOP rule EVEN_ODD smoothing false font smoothing LCD font System Regular 20.0 effect null | 1.000 0.000 0.000 / 0.000 1.000 0.000
transform: fill 0xff0000ff stroke 0x0000ffff width 3.0 cap ROUND join BEVEL miter 4.0 dashes null offset 1.5 alpha NaN blend MULTIPLY align CENTER baseline TOP rule EVEN_ODD smoothing false font smoothing LCD font System Regular 20.0 effect null | 1.000 0.000 5.000 / 0.000 1.000 6.000
setTransform: fill 0xff0000ff stroke 0x0000ffff width 3.0 cap ROUND join BEVEL miter 4.0 dashes null offset 1.5 alpha NaN blend MULTIPLY align CENTER baseline TOP rule EVEN_ODD smoothing false font smoothing LCD font System Regular 20.0 effect null | 2.000 0.000 1.000 / 0.000 2.000 1.000
setTransform(Affine): fill 0xff0000ff stroke 0x0000ffff width 3.0 cap ROUND join BEVEL miter 4.0 dashes null offset 1.5 alpha NaN blend MULTIPLY align CENTER baseline TOP rule EVEN_ODD smoothing false font smoothing LCD font System Regular 20.0 effect null | 1.000 0.000 0.000 / 0.000 1.000 0.000
scale 0: fill 0xff0000ff stroke 0x0000ffff width 3.0 cap ROUND join BEVEL miter 4.0 dashes null offset 1.5 alpha NaN blend MULTIPLY align CENTER baseline TOP rule EVEN_ODD smoothing false font smoothing LCD font System Regular 20.0 effect null | 0.000 0.000 0.000 / 0.000 0.000 0.000
identity again: fill 0xff0000ff stroke 0x0000ffff width 3.0 cap ROUND join BEVEL miter 4.0 dashes null offset 1.5 alpha NaN blend MULTIPLY align CENTER baseline TOP rule EVEN_ODD smoothing false font smoothing LCD font System Regular 20.0 effect null | 1.000 0.000 0.000 / 0.000 1.000 0.000
clearRect: fill 0xff0000ff stroke 0x0000ffff width 3.0 cap ROUND join BEVEL miter 4.0 dashes null offset 1.5 alpha NaN blend MULTIPLY align CENTER baseline TOP rule EVEN_ODD smoothing false font smoothing LCD font System Regular 20.0 effect null | 1.000 0.000 0.000 / 0.000 1.000 0.000
resize the canvas: fill 0xff0000ff stroke 0x0000ffff width 3.0 cap ROUND join BEVEL miter 4.0 dashes null offset 1.5 alpha NaN blend MULTIPLY align CENTER baseline TOP rule EVEN_ODD smoothing false font smoothing LCD font System Regular 20.0 effect null | 1.000 0.000 0.000 / 0.000 1.000 0.000
path: fill 0xff0000ff stroke 0x0000ffff width 3.0 cap ROUND join BEVEL miter 4.0 dashes null offset 1.5 alpha NaN blend MULTIPLY align CENTER baseline TOP rule EVEN_ODD smoothing false font smoothing LCD font System Regular 20.0 effect null | 1.000 0.000 0.000 / 0.000 1.000 0.000
point in path: true false true false
translate, same path: fill 0xff0000ff stroke 0x0000ffff width 3.0 cap ROUND join BEVEL miter 4.0 dashes null offset 1.5 alpha NaN blend MULTIPLY align CENTER baseline TOP rule EVEN_ODD smoothing false font smoothing LCD font System Regular 20.0 effect null | 1.000 0.000 100.000 / 0.000 1.000 0.000
point in path after translate: true false
begin a new path: fill 0xff0000ff stroke 0x0000ffff width 3.0 cap ROUND join BEVEL miter 4.0 dashes null offset 1.5 alpha NaN blend MULTIPLY align CENTER baseline TOP rule EVEN_ODD smoothing false font smoothing LCD font System Regular 20.0 effect null | 1.000 0.000 100.000 / 0.000 1.000 0.000
point in an empty path: false
)fx";

    std::string javafx(const std::string& name)
    {
        const std::string all = JAVAFX;
        const auto at = all.find("\n" + name + ": ");
        if (at == std::string::npos)
            return "(JavaFX has no line " + name + ")";
        const auto from = at + name.size() + 3;
        return all.substr(from, all.find('\n', from) - from);
    }
    std::string n(double v)
    {
        const auto text = std::format("{:.3f}", v);
        return text == "-0.000" ? "0.000" : text; // the sign of a zero is nothing to compare
    }
    template <typename E>
    std::string enumerator(E value)
    {
        static constexpr auto names = []<std::size_t... I>(std::index_sequence<I...>) { return std::array{cnaui::detail::enumeratorName<static_cast<E>(I)>()...}; }(std::make_index_sequence<32>());
        return std::string(names[static_cast<std::size_t>(value)]);
    }
}

class CanvasStateLikeJavaFX : public cnaui::test::UiTest
{
protected:
    std::shared_ptr<Canvas> canvas = std::make_shared<Canvas>(100, 50);
    GraphicsContext& g = canvas->getGraphicsContext2D();
    std::string state() const
    {
        std::string dashes = "null";
        if (!g.getLineDashes().empty())
        {
            dashes = "[";
            for (const double d : g.getLineDashes())
                dashes += (dashes.size() > 1 ? " " : "") + javaText(d);
            dashes += "]";
        }
        const auto& m = g.getTransform();
        return "fill " + g.getFill().toString() + " stroke " + g.getStroke().toString() + " width " + javaText(g.getLineWidth()) + " cap " + enumerator(g.getLineCap()) + " join " +
               enumerator(g.getLineJoin()) + " miter " + javaText(g.getMiterLimit()) + " dashes " + dashes + " offset " + javaText(g.getLineDashOffset()) + " alpha " + javaText(g.getGlobalAlpha()) +
               " blend " + enumerator(g.getGlobalBlendMode()) + " align " + enumerator(g.getTextAlign()) + " baseline " + enumerator(g.getTextBaseline()) + " rule " + enumerator(g.getFillRule()) +
               " smoothing " + (g.isImageSmoothing() ? "true" : "false") + " font smoothing " + enumerator(g.getFontSmoothingType()) + " font " + g.getFont().getName() + " " +
               javaText(g.getFont().getSize()) + " effect " + (g.getEffect() ? "set" : "null") + " | " + n(m.getMxx()) + " " + n(m.getMxy()) + " " + n(m.getTx()) + " / " + n(m.getMyx()) + " " +
               n(m.getMyy()) + " " + n(m.getTy());
    }
    void step(const std::string& name, const std::function<void()>& action)
    {
        action();
        std::string expected = javafx(name);
        for (auto at = expected.find("-0.000"); at != std::string::npos; at = expected.find("-0.000"))
            expected.erase(at, 1);
        EXPECT_EQ(state(), expected) << name;
    }
};

TEST_F(CanvasStateLikeJavaFX, WhatAContextTells)
{
    using namespace cnaui::scene::shape;
    step("new", [] {});
    EXPECT_EQ(&canvas->getGraphicsContext2D(), &g);
    EXPECT_EQ(&g.getCanvas(), canvas.get());
    EXPECT_FALSE(canvas->isResizable());
    EXPECT_EQ(canvas->prefWidth(-1), 100);
    EXPECT_EQ(canvas->minWidth(-1), 100);
    EXPECT_EQ(canvas->maxWidth(-1), 100);
    step("set everything", [&] {
        g.setFill(Color::RED);
        g.setStroke(Color::BLUE);
        g.setLineWidth(3);
        g.setLineCap(StrokeLineCap::ROUND);
        g.setLineJoin(StrokeLineJoin::BEVEL);
        g.setMiterLimit(4);
        g.setLineDashes(5, 2);
        g.setLineDashOffset(1.5);
        g.setGlobalAlpha(0.5);
        g.setGlobalBlendMode(effect::BlendMode::MULTIPLY);
        g.setTextAlign(text::TextAlignment::CENTER);
        g.setTextBaseline(cnaui::geometry::VPos::TOP);
        g.setFillRule(FillRule::EVEN_ODD);
        g.setImageSmoothing(false);
        g.setFontSmoothingType(text::FontSmoothingType::LCD);
        g.setFont(text::Font::font(20));
    });
    const double nan = std::numeric_limits<double>::quiet_NaN();
    step("line width 0", [&] { g.setLineWidth(0); });
    step("line width -1", [&] { g.setLineWidth(-1); });
    step("line width NaN", [&] { g.setLineWidth(nan); });
    step("line width infinite", [&] { g.setLineWidth(std::numeric_limits<double>::infinity()); });
    step("miter 0", [&] { g.setMiterLimit(0); });
    step("miter -1", [&] { g.setMiterLimit(-1); });
    step("alpha 2", [&] { g.setGlobalAlpha(2); });
    step("alpha -1", [&] { g.setGlobalAlpha(-1); });
    step("alpha NaN", [&] { g.setGlobalAlpha(nan); });
    step("dashes with a negative", [&] { g.setLineDashes(4, -1); });
    step("dashes of zeros", [&] { g.setLineDashes(0, 0); });
    step("dashes odd", [&] { g.setLineDashes(1, 2, 3); });
    step("dashes none", [&] { g.setLineDashes(std::vector<double>()); });
    step("dash offset NaN", [&] { g.setLineDashOffset(nan); });
    step("save", [&] { g.save(); });
    step("change after save", [&] {
        g.setFill(Color::GREEN);
        g.setLineWidth(9);
        g.setGlobalAlpha(1);
        g.translate(10, 20);
        g.scale(2, 3);
        g.setLineDashes(7);
        g.setFont(text::Font::font(8));
    });
    step("save again", [&] { g.save(); });
    step("rotate", [&] { g.rotate(90); });
    step("restore", [&] { g.restore(); });
    step("restore again", [&] { g.restore(); });
    step("restore with nothing saved", [&] { g.restore(); });
    step("transform", [&] { g.transform(1, 0, 0, 1, 5, 6); });
    step("setTransform", [&] { g.setTransform(2, 0, 0, 2, 1, 1); });
    step("setTransform(Affine)", [&] { g.setTransform(transform::Affine()); });
    step("scale 0", [&] { g.scale(0, 0); });
    step("identity again", [&] { g.setTransform(transform::Affine()); });
    step("clearRect", [&] { g.clearRect(0, 0, 100, 50); });
    step("resize the canvas", [&] {
        canvas->setWidth(200);
        canvas->setHeight(80);
    });
    step("path", [&] {
        g.beginPath();
        g.moveTo(10, 10);
        g.lineTo(60, 10);
        g.lineTo(60, 40);
        g.closePath();
    });
    EXPECT_TRUE(g.isPointInPath(50, 15));
    EXPECT_FALSE(g.isPointInPath(15, 35));
    EXPECT_TRUE(g.isPointInPath(10, 10));
    EXPECT_FALSE(g.isPointInPath(200, 200));
    // The path lies where it was made: moving the context afterwards does not move it.
    step("translate, same path", [&] { g.translate(100, 0); });
    EXPECT_TRUE(g.isPointInPath(50, 15));
    EXPECT_FALSE(g.isPointInPath(150, 15));
    step("begin a new path", [&] { g.beginPath(); });
    EXPECT_FALSE(g.isPointInPath(50, 15));
}
