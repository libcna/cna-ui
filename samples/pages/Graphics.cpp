// SPDX-License-Identifier: MIT
// javafx.scene.effect, javafx.scene.transform, javafx.animation and javafx.scene.canvas.
#include <cmath>
#include <format>

#include <CNAUI/animation/FadeTransition.hpp>
#include <CNAUI/animation/FillTransition.hpp>
#include <CNAUI/animation/Interpolatable.hpp>
#include <CNAUI/animation/Interpolator.hpp>
#include <CNAUI/animation/ParallelTransition.hpp>
#include <CNAUI/animation/PathTransition.hpp>
#include <CNAUI/animation/PauseTransition.hpp>
#include <CNAUI/animation/RotateTransition.hpp>
#include <CNAUI/animation/ScaleTransition.hpp>
#include <CNAUI/animation/SequentialTransition.hpp>
#include <CNAUI/animation/StrokeTransition.hpp>
#include <CNAUI/animation/Timeline.hpp>
#include <CNAUI/animation/Transition.hpp>
#include <CNAUI/animation/TranslateTransition.hpp>
#include <CNAUI/scene/Group.hpp>
#include <CNAUI/scene/canvas/Canvas.hpp>
#include <CNAUI/beans/property/Properties.hpp>
#include <CNAUI/scene/control/Slider.hpp>
#include <CNAUI/scene/effect/Effects.hpp>
#include <CNAUI/scene/layout/Pane.hpp>
#include <CNAUI/scene/paint/Color.hpp>
#include <CNAUI/scene/shape/Circle.hpp>
#include <CNAUI/scene/shape/Ellipse.hpp>
#include <CNAUI/scene/shape/Rectangle.hpp>
#include <CNAUI/scene/text/Text.hpp>
#include <CNAUI/scene/transform/Transform.hpp>

#include "Parts.hpp"
#include "Sample.hpp"

using namespace cnaui;
using namespace cnaui::scene;
using namespace cnaui::animation;
using control::Label;
using paint::Color;
using samples::button;
using samples::group;
using samples::row;
using util::Duration;

namespace
{
    NodePtr tile(const std::string& name, const std::shared_ptr<effect::Effect>& effect)
    {
        auto shapes = std::make_shared<Group>(std::make_shared<shape::Rectangle>(70, 50, Color::CORNFLOWERBLUE), std::make_shared<shape::Circle>(55, 40, 22, Color::GOLD));
        auto caption = std::make_shared<text::Text>("CNAUI");
        caption->setX(6);
        caption->setY(30);
        caption->setStyle("-fx-font-size: 16px; -fx-font-weight: bold; -fx-fill: white;");
        shapes->getChildren().add(caption);
        shapes->setEffect(effect);
        auto box = std::make_shared<layout::VBox>(8, std::make_shared<Group>(shapes), std::make_shared<Label>(name));
        box->setAlignment(geometry::Pos::BOTTOM_CENTER);
        box->setPrefSize(140, 130);
        return box;
    }
}

CNAUI_SAMPLE("javafx.scene.effect", "Effect",
             "Effects change how a node is drawn: blurs, shadows inside and outside, a reflection, color adjustments, sepia, glow and bloom, "
             "lighting from a distant light, a perspective, and effects chained by their input.",
             [](samples::Context&) -> NodePtr {
                 using namespace cnaui::scene::effect;
                 auto chained = std::make_shared<DropShadow>(6, 4, 4, Color::rgb(0, 0, 0, 0.5));
                 chained->setInput(std::make_shared<SepiaTone>(0.8));
                 return samples::flow({tile("GaussianBlur", std::make_shared<GaussianBlur>(4)), tile("BoxBlur", std::make_shared<BoxBlur>(6, 6, 2)),
                                       tile("MotionBlur", std::make_shared<MotionBlur>(20, 12)), tile("DropShadow", std::make_shared<DropShadow>(8, 5, 5, Color::rgb(0, 0, 0, 0.6))),
                                       tile("InnerShadow", std::make_shared<InnerShadow>(8, 3, 3, Color::BLACK)), tile("Reflection", std::make_shared<Reflection>(2, 0.5, 0.5, 0)),
                                       tile("ColorAdjust", std::make_shared<ColorAdjust>(0.4, 0, 0, 0)), tile("SepiaTone", std::make_shared<SepiaTone>()), tile("Glow", std::make_shared<Glow>(0.8)),
                                       tile("Bloom", std::make_shared<Bloom>(0.3)), tile("Lighting", std::make_shared<Lighting>(std::make_shared<Light::Distant>(-135, 50, Color::WHITE))),
                                       tile("PerspectiveTransform", std::make_shared<PerspectiveTransform>(0, 10, 75, 0, 75, 65, 0, 50)), tile("SepiaTone, then DropShadow", chained)});
             })

CNAUI_SAMPLE("javafx.scene.transform", "Transform",
             "Transforms move, turn, scale and shear a node about a pivot: as properties of the node (rotate, scaleX, translateX) or as a list of "
             "Translate, Rotate, Scale, Shear and Affine objects applied in order.",
             [](samples::Context&) -> NodePtr {
                 auto angle = std::make_shared<control::Slider>(-180, 180, 30);
                 auto scale = std::make_shared<control::Slider>(0.3, 2, 1);
                 auto shear = std::make_shared<control::Slider>(-1, 1, 0);
                 auto pane = std::make_shared<layout::Pane>();
                 pane->setPrefSize(600, 220);
                 pane->setStyle("-fx-border-color: #bbbbbb;");
                 auto byProperties = std::make_shared<shape::Rectangle>(80, 50, Color::CORNFLOWERBLUE);
                 byProperties->relocate(60, 80);
                 byProperties->rotateProperty().bind(angle->valueProperty());
                 byProperties->scaleXProperty().bind(scale->valueProperty());
                 byProperties->scaleYProperty().bind(scale->valueProperty());
                 auto byList = std::make_shared<shape::Rectangle>(80, 50, Color::LIGHTCORAL);
                 auto turn = std::make_shared<transform::Rotate>(30, 40, 25);
                 auto grow = std::make_shared<transform::Scale>(1, 1, 40, 25);
                 auto lean = std::make_shared<transform::Shear>(0, 0);
                 turn->angleProperty().bind(angle->valueProperty());
                 grow->xProperty().bind(scale->valueProperty());
                 grow->yProperty().bind(scale->valueProperty());
                 lean->xProperty().bind(shear->valueProperty());
                 byList->getTransforms().addAll(std::make_shared<transform::Translate>(280, 80), turn, grow, lean);
                 auto affine = std::make_shared<shape::Rectangle>(80, 50, Color::MEDIUMSEAGREEN);
                 affine->getTransforms().add(std::make_shared<transform::Affine>(1, 0.4, 460, 0.2, 1, 70));
                 pane->getChildren().addAll(byProperties, byList, affine, std::make_shared<Label>("  properties          Translate, Rotate, Scale, Shear          Affine"));
                 return std::make_shared<layout::VBox>(10, row({std::make_shared<Label>("angle"), angle, std::make_shared<Label>("scale"), scale, std::make_shared<Label>("shear"), shear}), pane);
             })

CNAUI_SAMPLE("javafx.animation", "Timeline",
             "Animations: a Timeline of key frames with interpolators, the transitions (translate, rotate, scale, fade, fill, stroke, path, pause) "
             "and their sequences and parallels; played, paused and stopped, repeated and reversed; onFinished when a cycle count ends.",
             [](samples::Context& context) -> NodePtr {
                 auto pane = std::make_shared<layout::Pane>();
                 pane->setPrefSize(620, 300);
                 const char* names[] = {"LINEAR", "EASE_BOTH", "EASE_IN", "EASE_OUT", "SPLINE"};
                 const InterpolatorPtr curves[] = {Interpolator::LINEAR, Interpolator::EASE_BOTH, Interpolator::EASE_IN, Interpolator::EASE_OUT, Interpolator::SPLINE(0.9, 0, 0.1, 1)};
                 auto race = std::make_shared<Timeline>();
                 race->setCycleCount(Animation::INDEFINITE);
                 race->setAutoReverse(true);
                 for (int i = 0; i < 5; ++i)
                 {
                     auto label = std::make_shared<Label>(names[i]);
                     label->relocate(0, 4 + i * 24);
                     auto ball = std::make_shared<shape::Circle>(100, 14 + i * 24, 8, Color::STEELBLUE);
                     race->getKeyFrames().add(KeyFrame(Duration::seconds(2), KeyValue(ball->centerXProperty(), 600, curves[i])));
                     pane->getChildren().addAll(label, ball);
                 }
                 auto track = std::make_shared<shape::Ellipse>(110, 220, 90, 45);
                 track->setFill(nullptr);
                 track->setStroke(Color::LIGHTGRAY);
                 auto car = std::make_shared<shape::Rectangle>(20, 10, Color::TOMATO);
                 auto lap = std::make_shared<PathTransition>(Duration::seconds(4), track, car);
                 lap->setOrientation(PathTransition::OrientationType::ORTHOGONAL_TO_TANGENT);
                 lap->setInterpolator(Interpolator::LINEAR);
                 lap->setCycleCount(Animation::INDEFINITE);
                 auto box = std::make_shared<shape::Rectangle>(250.0, 190.0, 50.0, 50.0);
                 box->setFill(Color::SEAGREEN);
                 box->setStroke(Color::BLACK);
                 auto move = std::make_shared<TranslateTransition>(Duration::seconds(1));
                 move->setByX(200);
                 auto turn = std::make_shared<RotateTransition>(Duration::seconds(1));
                 turn->setByAngle(180);
                 auto grow = std::make_shared<ScaleTransition>(Duration::seconds(1));
                 grow->setToX(1.4);
                 grow->setToY(1.4);
                 auto fade = std::make_shared<FadeTransition>(Duration::millis(600));
                 fade->setToValue(0.2);
                 fade->setCycleCount(2);
                 fade->setAutoReverse(true);
                 auto dance = std::make_shared<SequentialTransition>(
                     box, move, std::make_shared<ParallelTransition>(turn, grow, std::make_shared<FillTransition>(Duration::seconds(1), Color::SEAGREEN, Color::GOLD),
                                                                     std::make_shared<StrokeTransition>(Duration::seconds(1), Color::BLACK, Color::RED)),
                     std::make_shared<PauseTransition>(Duration::millis(300)), fade);
                 dance->setCycleCount(Animation::INDEFINITE);
                 dance->setAutoReverse(true);
                 pane->getChildren().addAll(track, car, box);
                 samples::whileShown(*pane, race);
                 samples::whileShown(*pane, lap);
                 samples::whileShown(*pane, dance);
                 auto once = std::make_shared<TranslateTransition>(Duration::seconds(1), box);
                 once->setByY(-40);
                 once->setCycleCount(2);
                 once->setAutoReverse(true);
                 once->setOnFinished([&context](auto&) { context.log("onFinished after two cycles"); });
                 samples::keep(*pane, once);
                 const auto all = [=](const char* what) {
                     for (const std::shared_ptr<Animation>& each : {std::shared_ptr<Animation>(race), std::shared_ptr<Animation>(lap), std::shared_ptr<Animation>(dance)})
                         std::string(what) == "pause" ? each->pause() : std::string(what) == "play" ? each->play() : each->stop();
                 };
                 auto rate = std::make_shared<control::Slider>(0.25, 3, 1);
                 race->rateProperty().bind(rate->valueProperty());
                 race->statusProperty().addListener([&context](const auto&, Animation::Status, Animation::Status now) {
                     context.log(std::format("race status {}", now == Animation::Status::RUNNING ? "RUNNING" : now == Animation::Status::PAUSED ? "PAUSED" : "STOPPED"));
                 });
                 return std::make_shared<layout::VBox>(10, pane,
                                                       row({button("play", [all] { all("play"); }), button("pause", [all] { all("pause"); }), button("stop", [all] { all("stop"); }),
                                                            button("up and down twice", [once] { once->playFromStart(); }), std::make_shared<Label>("rate of the race"), rate}));
             })

namespace
{
    /// A transition of one's own: types its text letter by letter. It sets its cycle duration and shows each fraction in
    /// interpolate().
    class Typewriter : public Transition
    {
    public:
        Typewriter(std::shared_ptr<text::Text> target, std::string words) : target_(std::move(target)), words_(std::move(words))
        {
            setCycleDuration(Duration::millis(60.0 * static_cast<double>(words_.size())));
            setInterpolator(Interpolator::LINEAR);
        }

    protected:
        void interpolate(double fraction) override { target_->setText(words_.substr(0, static_cast<std::size_t>(std::lround(fraction * static_cast<double>(words_.size()))))); }

    private:
        std::shared_ptr<text::Text> target_;
        std::string words_;
    };

    /// A value of one's own that a Timeline can animate: a place and a size, Interpolatable towards another one.
    struct Spot : Interpolatable<Spot>
    {
        double x = 0, y = 0, radius = 10;
        Spot() = default;
        Spot(double x_, double y_, double r) : x(x_), y(y_), radius(r) {}
        [[nodiscard]] Spot interpolate(const Spot& end, double t) const override { return {x + (end.x - x) * t, y + (end.y - y) * t, radius + (end.radius - radius) * t}; }
        bool operator==(const Spot& other) const { return x == other.x && y == other.y && radius == other.radius; }
    };
}

CNAUI_SAMPLE("javafx.animation", "Transition",
             "Animations of one's own: a Transition subclass that types its text in interpolate(), and a Timeline that animates a property of a "
             "value type of one's own because it is Interpolatable (a place and a size together).",
             [](samples::Context& context) -> NodePtr {
                 auto typed = std::make_shared<text::Text>();
                 typed->setFont(text::Font(18));
                 auto writer = std::make_shared<Typewriter>(typed, "Every transition of one's own is a Transition with an interpolate().");
                 writer->setOnFinished([&context] { context.log("typed"); });
                 struct State
                 {
                     beans::property::ObjectProperty<Spot> spot{Spot(40, 60, 10)};
                     util::ScopedSubscription moving;
                 };
                 auto pane = std::make_shared<layout::Pane>();
                 pane->setPrefSize(600, 140);
                 auto state = samples::keep(*pane, std::make_shared<State>());
                 auto ball = std::make_shared<shape::Circle>(40, 60, 10, Color::MEDIUMPURPLE);
                 pane->getChildren().add(ball);
                 state->moving = state->spot.subscribe([state, ball] {
                     const Spot& now = state->spot.get();
                     ball->setCenterX(now.x);
                     ball->setCenterY(now.y);
                     ball->setRadius(now.radius);
                 });
                 auto travel = std::make_shared<Timeline>(KeyFrame(Duration::seconds(1.5), KeyValue(state->spot, Spot(540, 70, 40), Interpolator::EASE_BOTH)));
                 travel->setAutoReverse(true);
                 travel->setCycleCount(2);
                 samples::keep(*pane, travel);
                 return std::make_shared<layout::VBox>(10, typed, row({button("type", [writer] { writer->playFromStart(); })}), pane,
                                                       row({button("move the Interpolatable spot", [travel] { travel->playFromStart(); })}));
             })

CNAUI_SAMPLE("javafx.scene.canvas", "Canvas",
             "A canvas is drawn on with a GraphicsContext: rectangles, ovals, arcs, lines and paths, filled and stroked, with dashes, caps and "
             "joins; text aligned to a point; transforms saved and restored; global alpha and blend modes; and the pixels it holds.",
             [](samples::Context&) -> NodePtr {
                 auto canvas = std::make_shared<canvas::Canvas>(620, 300);
                 auto& g = canvas->getGraphicsContext2D();
                 g.setFill(Color::web("#f8f9fa"));
                 g.fillRect(0, 0, 620, 300);
                 g.setFill(Color::CORNFLOWERBLUE);
                 g.fillRect(10, 10, 80, 50);
                 g.setStroke(Color::NAVY);
                 g.setLineWidth(3);
                 g.strokeRect(10, 10, 80, 50);
                 g.setFill(Color::GOLD);
                 g.fillOval(110, 10, 80, 50);
                 g.setFill(Color::LIGHTCORAL);
                 g.fillRoundRect(210, 10, 80, 50, 20, 20);
                 g.setFill(Color::MEDIUMSEAGREEN);
                 g.fillArc(310, 10, 60, 60, 30, 270, shape::ArcType::ROUND);
                 g.setLineDashes({10.0, 5.0});
                 g.strokeLine(390, 20, 600, 20);
                 g.setLineDashes({});
                 g.setLineWidth(10);
                 g.setLineCap(shape::StrokeLineCap::ROUND);
                 g.setLineJoin(shape::StrokeLineJoin::ROUND);
                 g.strokePolyline(std::vector<double>{400, 450, 500, 550}, std::vector<double>{70, 40, 70, 40});
                 g.setLineWidth(2);
                 g.beginPath();
                 g.moveTo(10, 120);
                 g.bezierCurveTo(60, 70, 110, 170, 160, 120);
                 g.quadraticCurveTo(200, 80, 240, 120);
                 g.arcTo(280, 160, 320, 120, 30);
                 g.closePath();
                 g.setFill(Color::rgb(100, 149, 237, 0.4));
                 g.fill();
                 g.stroke();
                 g.setFill(Color::BLACK);
                 g.setFont(text::Font::font("DejaVu Sans", text::FontWeight::BOLD, 16));
                 for (const auto& [x, align] : {std::pair{400.0, text::TextAlignment::LEFT}, std::pair{500.0, text::TextAlignment::CENTER}, std::pair{600.0, text::TextAlignment::RIGHT}})
                 {
                     g.setTextAlign(align);
                     g.fillText("text", x, 120);
                     g.setFill(Color::RED);
                     g.fillOval(x - 2, 118, 4, 4);
                     g.setFill(Color::BLACK);
                 }
                 g.setTextAlign(text::TextAlignment::LEFT);
                 for (int i = 0; i < 12; ++i)
                 {
                     g.save();
                     g.translate(90, 230);
                     g.rotate(i * 30);
                     g.setFill(Color::hsb(i * 30.0, 0.7, 0.9));
                     g.fillRect(20, -5, 40, 10);
                     g.restore();
                 }
                 g.setGlobalAlpha(0.6);
                 g.setFill(Color::RED);
                 g.fillOval(240, 180, 90, 90);
                 g.setGlobalBlendMode(effect::BlendMode::MULTIPLY);
                 g.setFill(Color::LIME);
                 g.fillOval(290, 180, 90, 90);
                 g.setFill(Color::BLUE);
                 g.fillOval(265, 210, 90, 90);
                 g.setGlobalBlendMode(std::nullopt);
                 g.setGlobalAlpha(1);
                 g.strokeText("strokeText", 420, 240);
                 return canvas;
             })
