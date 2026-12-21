// SPDX-License-Identifier: MIT
// Time lines, transitions, and a timer that counts frames.
#include <CNAUI/animation/AnimationTimer.hpp>
#include <CNAUI/animation/FadeTransition.hpp>
#include <CNAUI/animation/FillTransition.hpp>
#include <CNAUI/animation/ParallelTransition.hpp>
#include <CNAUI/animation/PathTransition.hpp>
#include <CNAUI/animation/RotateTransition.hpp>
#include <CNAUI/animation/SequentialTransition.hpp>
#include <CNAUI/animation/Timeline.hpp>
#include <CNAUI/animation/TranslateTransition.hpp>
#include <CNAUI/application/Application.hpp>
#include <CNAUI/scene/Scene.hpp>
#include <CNAUI/scene/control/Button.hpp>
#include <CNAUI/scene/control/Label.hpp>
#include <CNAUI/scene/layout/HBox.hpp>
#include <CNAUI/scene/layout/Pane.hpp>
#include <CNAUI/scene/layout/VBox.hpp>
#include <CNAUI/scene/shape/Circle.hpp>
#include <CNAUI/scene/shape/Ellipse.hpp>
#include <CNAUI/scene/shape/Rectangle.hpp>
#include <CNAUI/stage/Stage.hpp>

using namespace cnaui::animation;
using namespace cnaui::scene;
using namespace cnaui::scene::control;
using namespace cnaui::scene::layout;
using namespace cnaui::scene::shape;
using cnaui::scene::paint::Color;
using cnaui::util::Duration;

class FrameCounter : public AnimationTimer
{
public:
    explicit FrameCounter(std::shared_ptr<Label> label) : label_(std::move(label)) {}
    void handle(long long now) override
    {
        ++frames_;
        if (now - since_ < 1'000'000'000)
            return;
        label_->setText(std::to_string(frames_) + " frames per second");
        frames_ = 0;
        since_ = now;
    }

private:
    std::shared_ptr<Label> label_;
    long long since_ = 0;
    int frames_ = 0;
};

class Animations : public cnaui::application::Application
{
public:
    void start(cnaui::stage::Stage& stage) override
    {
        auto pane = std::make_shared<Pane>();
        pane->setPrefSize(600, 300);
        const char* names[] = {"LINEAR", "EASE_BOTH", "EASE_IN", "EASE_OUT", "SPLINE"};
        const InterpolatorPtr curves[] = {Interpolator::LINEAR, Interpolator::EASE_BOTH, Interpolator::EASE_IN, Interpolator::EASE_OUT, Interpolator::SPLINE(0.9, 0, 0.1, 1)};
        auto race = std::make_shared<Timeline>();
        race->setCycleCount(Animation::INDEFINITE);
        race->setAutoReverse(true);
        for (int i = 0; i < 5; ++i)
        {
            auto label = std::make_shared<Label>(names[i]);
            label->relocate(10, 12 + i * 26);
            auto ball = std::make_shared<Circle>(110, 20 + i * 26, 9, Color::STEELBLUE);
            race->getKeyFrames().add(KeyFrame(Duration::seconds(2), KeyValue(ball->centerXProperty(), 580, curves[i])));
            pane->getChildren().addAll(label, ball);
        }

        auto track = std::make_shared<Ellipse>(150, 220, 120, 55);
        track->setFill(nullptr);
        track->setStroke(Color::LIGHTGRAY);
        auto car = std::make_shared<Rectangle>(24, 12, Color::TOMATO);
        auto lap = std::make_shared<PathTransition>(Duration::seconds(4), track, car);
        lap->setOrientation(PathTransition::OrientationType::ORTHOGONAL_TO_TANGENT);
        lap->setInterpolator(Interpolator::LINEAR);
        lap->setCycleCount(Animation::INDEFINITE);

        auto box = std::make_shared<Rectangle>(330, 190, 50, 50);
        box->setFill(Color::SEAGREEN);
        auto move = std::make_shared<TranslateTransition>(Duration::seconds(1));
        move->setByX(180);
        auto turn = std::make_shared<RotateTransition>(Duration::seconds(1));
        turn->setByAngle(180);
        auto fade = std::make_shared<FadeTransition>(Duration::millis(600));
        fade->setToValue(0.2);
        fade->setCycleCount(2);
        fade->setAutoReverse(true);
        auto dance = std::make_shared<SequentialTransition>(box, move, std::make_shared<ParallelTransition>(turn, std::make_shared<FillTransition>(Duration::seconds(1), Color::SEAGREEN, Color::GOLD)), fade);
        dance->setCycleCount(Animation::INDEFINITE);
        dance->setAutoReverse(true);
        pane->getChildren().addAll(track, car, box);

        auto pause = std::make_shared<Button>("Pause");
        pause->setOnAction([=, raw = pause.get()] {
            const bool running = race->getStatus() == Animation::Status::RUNNING;
            for (const std::shared_ptr<Animation>& each : {std::shared_ptr<Animation>(race), std::shared_ptr<Animation>(lap), std::shared_ptr<Animation>(dance)})
                running ? each->pause() : each->play();
            raw->setText(running ? "Play" : "Pause");
        });
        auto rate = std::make_shared<Label>();
        auto bar = std::make_shared<HBox>(10, pause, rate);
        bar->setPadding(cnaui::geometry::Insets(10));
        bar->setAlignment(cnaui::geometry::Pos::CENTER_LEFT);

        race->play();
        lap->play();
        dance->play();
        std::make_shared<FrameCounter>(rate)->start();
        stage.setTitle("CNAUI animation");
        stage.setScene(std::make_shared<Scene>(std::make_shared<VBox>(pane, bar), 600, 350));
        stage.show();
    }
};

int main(int argc, char** argv) { return cnaui::application::Application::launch<Animations>(argc, argv); }
