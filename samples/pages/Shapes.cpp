// SPDX-License-Identifier: MIT
// javafx.scene.shape, javafx.scene.paint and javafx.scene.text: the shapes and their strokes, colors and gradients, texts.
#include <format>

#include <CNAUI/scene/Group.hpp>
#include <CNAUI/scene/control/Slider.hpp>
#include <CNAUI/scene/image/WritableImage.hpp>
#include <CNAUI/scene/layout/FlowPane.hpp>
#include <CNAUI/scene/paint/Color.hpp>
#include <CNAUI/scene/paint/Paint.hpp>
#include <CNAUI/scene/shape/Arc.hpp>
#include <CNAUI/scene/shape/Circle.hpp>
#include <CNAUI/scene/shape/CubicCurve.hpp>
#include <CNAUI/scene/shape/Ellipse.hpp>
#include <CNAUI/scene/shape/Line.hpp>
#include <CNAUI/scene/shape/Path.hpp>
#include <CNAUI/scene/shape/Polygon.hpp>
#include <CNAUI/scene/shape/Polyline.hpp>
#include <CNAUI/scene/shape/QuadCurve.hpp>
#include <CNAUI/scene/shape/Rectangle.hpp>
#include <CNAUI/scene/shape/SVGPath.hpp>
#include <CNAUI/scene/text/Font.hpp>
#include <CNAUI/scene/text/Text.hpp>
#include <CNAUI/scene/text/TextFlow.hpp>

#include "Parts.hpp"
#include "Sample.hpp"

using namespace cnaui;
using namespace cnaui::scene;
using namespace cnaui::scene::shape;
using control::Label;
using paint::Color;
using samples::group;
using samples::row;

namespace
{
    /// A shape with a caption under it.
    NodePtr captioned(const NodePtr& shape, const std::string& caption)
    {
        auto box = std::make_shared<layout::VBox>(4, std::make_shared<Group>(shape), std::make_shared<Label>(caption));
        box->setAlignment(geometry::Pos::BOTTOM_CENTER);
        return box;
    }
    template <typename S>
    std::shared_ptr<S> painted(std::shared_ptr<S> shape, const Color& fill = Color::LIGHTSKYBLUE)
    {
        shape->setFill(fill);
        shape->setStroke(Color::STEELBLUE);
        shape->setStrokeWidth(2);
        return shape;
    }
}

CNAUI_SAMPLE("javafx.scene.shape", "Rectangle",
             "The shapes of JavaFX: rectangles (also with round corners), circles, ellipses, lines, polygons, polylines, arcs of the three types, "
             "quadratic and cubic curves, paths of elements and SVG paths.",
             [](samples::Context&) -> NodePtr {
                 auto rounded = painted(std::make_shared<Rectangle>(80, 50));
                 rounded->setArcWidth(20);
                 rounded->setArcHeight(20);
                 auto open = painted(std::make_shared<Arc>(40, 40, 40, 30, 30, 240), Color::TRANSPARENT);
                 open->setType(ArcType::OPEN);
                 auto chord = painted(std::make_shared<Arc>(40, 40, 40, 30, 30, 240));
                 chord->setType(ArcType::CHORD);
                 auto round = painted(std::make_shared<Arc>(40, 40, 40, 30, 30, 240));
                 round->setType(ArcType::ROUND);
                 auto polyline = painted(std::make_shared<Polyline>(0.0, 40.0, 20.0, 0.0, 40.0, 40.0, 60.0, 0.0, 80.0, 40.0), Color::TRANSPARENT);
                 auto path = painted(std::make_shared<Path>(std::make_shared<MoveTo>(0, 40), std::make_shared<LineTo>(20, 0), std::make_shared<HLineTo>(50), std::make_shared<QuadCurveTo>(80, 0, 70, 40),
                                                            std::make_shared<ArcTo>(20, 20, 0, 30, 40, false, true), std::make_shared<ClosePath>()));
                 auto svg = painted(std::make_shared<SVGPath>());
                 svg->setContent("M 10 30 C 10 0 50 0 50 30 C 50 0 90 0 90 30 Q 90 60 50 80 Q 10 60 10 30 Z");
                 return samples::flow({captioned(painted(std::make_shared<Rectangle>(80, 50)), "Rectangle"), captioned(rounded, "arcWidth, arcHeight"),
                                       captioned(painted(std::make_shared<Circle>(30)), "Circle"), captioned(painted(std::make_shared<Ellipse>(45, 25)), "Ellipse"),
                                       captioned(painted(std::make_shared<Line>(0, 0, 80, 40)), "Line"),
                                       captioned(painted(std::make_shared<Polygon>(40.0, 0.0, 80.0, 30.0, 65.0, 70.0, 15.0, 70.0, 0.0, 30.0)), "Polygon"), captioned(polyline, "Polyline"),
                                       captioned(open, "Arc OPEN"), captioned(chord, "Arc CHORD"), captioned(round, "Arc ROUND"),
                                       captioned(painted(std::make_shared<QuadCurve>(0, 50, 40, -20, 80, 50)), "QuadCurve"),
                                       captioned(painted(std::make_shared<CubicCurve>(0, 40, 20, -30, 60, 110, 80, 40), Color::TRANSPARENT), "CubicCurve"), captioned(path, "Path"),
                                       captioned(svg, "SVGPath")});
             })

CNAUI_SAMPLE("javafx.scene.shape", "Shape",
             "The stroke of a shape: its width; centered, inside or outside the outline; the caps of its ends and the joins of its corners; "
             "dashes with an offset; and the fill rules of a path that crosses itself.",
             [](samples::Context&) -> NodePtr {
                 auto types = row({}, 20);
                 for (const auto& [name, type] : {std::pair{"CENTERED", StrokeType::CENTERED}, std::pair{"INSIDE", StrokeType::INSIDE}, std::pair{"OUTSIDE", StrokeType::OUTSIDE}})
                 {
                     auto shape = std::make_shared<Rectangle>(60, 40, Color::LIGHTYELLOW);
                     shape->setStroke(Color::color(0.2, 0.4, 0.8, 0.6));
                     shape->setStrokeWidth(10);
                     shape->setStrokeType(type);
                     types->getChildren().add(captioned(shape, name));
                 }
                 auto ends = row({}, 20);
                 for (const auto& [name, cap, join] : {std::tuple{"BUTT, MITER", StrokeLineCap::BUTT, StrokeLineJoin::MITER}, std::tuple{"ROUND, ROUND", StrokeLineCap::ROUND, StrokeLineJoin::ROUND},
                                                       std::tuple{"SQUARE, BEVEL", StrokeLineCap::SQUARE, StrokeLineJoin::BEVEL}})
                 {
                     auto shape = std::make_shared<Polyline>(0.0, 40.0, 30.0, 0.0, 60.0, 40.0);
                     shape->setStroke(Color::DARKSLATEBLUE);
                     shape->setStrokeWidth(12);
                     shape->setStrokeLineCap(cap);
                     shape->setStrokeLineJoin(join);
                     ends->getChildren().add(captioned(shape, name));
                 }
                 auto dashed = std::make_shared<Line>(0, 0, 260, 0);
                 dashed->setStrokeWidth(4);
                 dashed->getStrokeDashArray().addAll(20.0, 8.0, 4.0, 8.0);
                 auto offset = std::make_shared<control::Slider>(0, 40, 0);
                 dashed->strokeDashOffsetProperty().bind(offset->valueProperty());
                 auto rules = row({}, 20);
                 for (const auto& [name, rule] : {std::pair{"NON_ZERO", FillRule::NON_ZERO}, std::pair{"EVEN_ODD", FillRule::EVEN_ODD}})
                 {
                     auto star = painted(std::make_shared<Path>(std::make_shared<MoveTo>(40, 0), std::make_shared<LineTo>(64, 72), std::make_shared<LineTo>(2, 27), std::make_shared<LineTo>(78, 27),
                                                                std::make_shared<LineTo>(16, 72), std::make_shared<ClosePath>()),
                                        Color::GOLD);
                     star->setFillRule(rule);
                     rules->getChildren().add(captioned(star, name));
                 }
                 return std::make_shared<layout::VBox>(14, group("strokeType", {types}), group("strokeLineCap and strokeLineJoin", {ends}),
                                                       group("strokeDashArray and strokeDashOffset", {dashed, offset}), group("fillRule", {rules}));
             })

CNAUI_SAMPLE("javafx.scene.paint", "LinearGradient",
             "Paints: named and made colors with opacity and derived ones; linear and radial gradients that pad, reflect or repeat; an image "
             "pattern made of pixels.",
             [](samples::Context&) -> NodePtr {
                 auto colors = row({}, 6);
                 const Color base = Color::web("#3a7bd5");
                 for (const Color& color : {base, base.brighter(), base.darker(), base.saturate(), base.desaturate(), base.grayscale(), base.invert(), Color::color(0.9, 0.3, 0.2, 0.5),
                                            Color::hsb(120, 0.6, 0.8), Color::rgb(255, 200, 0)})
                     colors->getChildren().add(std::make_shared<Rectangle>(40, 40, color));
                 auto cycles = row({}, 12);
                 for (const auto& [name, cycle] : {std::pair{"NO_CYCLE", paint::CycleMethod::NO_CYCLE}, std::pair{"REFLECT", paint::CycleMethod::REFLECT}, std::pair{"REPEAT", paint::CycleMethod::REPEAT}})
                 {
                     auto linear = std::make_shared<Rectangle>(140, 50, paint::LinearGradient(0, 0, 0.3, 0, true, cycle, paint::Stop(0, Color::CRIMSON), paint::Stop(1, Color::GOLD)));
                     cycles->getChildren().add(captioned(linear, std::string("linear ") + name));
                 }
                 auto radial = std::make_shared<Circle>(50, paint::RadialGradient(30, 0.4, 0.5, 0.5, 0.6, true, paint::CycleMethod::NO_CYCLE, paint::Stop(0, Color::WHITE), paint::Stop(0.6, Color::DEEPSKYBLUE),
                                                                                  paint::Stop(1, Color::NAVY)));
                 auto repeated = std::make_shared<Circle>(50, paint::RadialGradient(0, 0, 50, 50, 15, false, paint::CycleMethod::REPEAT, paint::Stop(0, Color::ORANGE), paint::Stop(1, Color::PURPLE)));
                 auto checker = std::make_shared<image::WritableImage>(16, 16);
                 for (int y = 0; y < 16; ++y)
                     for (int x = 0; x < 16; ++x)
                         checker->getPixelWriter()->setColor(x, y, (x / 8 + y / 8) % 2 ? Color::DARKGRAY : Color::WHITE);
                 auto pattern = std::make_shared<Rectangle>(140, 100, paint::ImagePattern(checker, 0, 0, 16, 16, false));
                 return std::make_shared<layout::VBox>(14, group("Color: base, brighter, darker, saturate, desaturate, grayscale, invert, with opacity, hsb, rgb", {colors}),
                                                       group("LinearGradient", {cycles}),
                                                       group("RadialGradient with a focus; repeating; ImagePattern", {row({radial, repeated, pattern}, 16)}));
             })

CNAUI_SAMPLE("javafx.scene.text", "Text",
             "A text node: fonts of families, weights, postures and sizes; wrapped at a width and aligned; underlined and struck through; "
             "placed by its baseline, top or bottom; and a TextFlow that lays out texts of several styles and other nodes as one paragraph.",
             [](samples::Context&) -> NodePtr {
                 auto fonts = std::make_shared<layout::VBox>(4);
                 for (const auto& font : {text::Font::font("DejaVu Sans", text::FontWeight::NORMAL, 14), text::Font::font("DejaVu Sans", text::FontWeight::BOLD, 14),
                                          text::Font::font("DejaVu Sans", text::FontWeight::NORMAL, text::FontPosture::ITALIC, 14), text::Font::font("DejaVu Serif", text::FontWeight::NORMAL, 18),
                                          text::Font::font("DejaVu Sans Mono", text::FontWeight::NORMAL, 14)})
                 {
                     auto sample = std::make_shared<text::Text>(font.getFamily() + " " + font.getStyle() + " " + std::format("{:.0f}", font.getSize()));
                     sample->setFont(font);
                     fonts->getChildren().add(sample);
                 }
                 auto wrapped = std::make_shared<text::Text>("A text wrapped at 260 pixels and centered: each line is placed in the middle of the wrapping width.");
                 wrapped->setWrappingWidth(260);
                 wrapped->setTextAlignment(text::TextAlignment::CENTER);
                 auto marked = std::make_shared<text::Text>("underline and strikethrough");
                 marked->setUnderline(true);
                 marked->setStrikethrough(true);
                 marked->setFill(Color::FIREBRICK);
                 auto flow = std::make_shared<text::TextFlow>();
                 auto bold = std::make_shared<text::Text>("bold, ");
                 bold->setStyle("-fx-font-weight: bold;");
                 auto big = std::make_shared<text::Text>("large, ");
                 big->setStyle("-fx-font-size: 22px; -fx-fill: #2a9d8f;");
                 flow->getChildren().addAll(std::make_shared<text::Text>("A TextFlow holds texts of different styles: "), bold, big,
                                            std::make_shared<text::Text>("and nodes inside the line, as this circle "), std::make_shared<Circle>(7, Color::ORANGE),
                                            std::make_shared<text::Text>(", and wraps them all as one paragraph."));
                 flow->setMaxWidth(380);
                 return std::make_shared<layout::VBox>(14, group("Font", {fonts}), group("wrappingWidth, textAlignment", {wrapped}), group("underline, strikethrough, fill", {marked}),
                                                       group("TextFlow", {flow}));
             })
