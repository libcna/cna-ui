// SPDX-License-Identifier: MIT
// Many lit shapes in space, turning: how much 3D a machine carries. The same scene as
// tools/javafx-probes/ManyShapesBench.java, so that CNAUI and JavaFX can be compared on one machine.
//
//   many-shapes [count] [seconds] [boxes]
//
// count shapes (400 by default), half spheres with a highlight and half boxes, lit by a point light and an ambient
// light; with "boxes" all are small boxes, which cost the graphics device little, so that the cost of the shapes to
// the program shows. Every second the frames per second are written to the standard output; after seconds seconds (none: until the
// window is closed) the program ends with the mean.
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <string>

#include <CNAUI/animation/AnimationTimer.hpp>
#include <CNAUI/application/Application.hpp>
#include <CNAUI/application/Platform.hpp>
#include <CNAUI/scene/Group.hpp>
#include <CNAUI/scene/LightBase.hpp>
#include <CNAUI/scene/PerspectiveCamera.hpp>
#include <CNAUI/scene/Scene.hpp>
#include <CNAUI/scene/control/Label.hpp>
#include <CNAUI/scene/layout/StackPane.hpp>
#include <CNAUI/scene/paint/PhongMaterial.hpp>
#include <CNAUI/scene/shape/Box.hpp>
#include <CNAUI/scene/shape/Sphere.hpp>
#include <CNAUI/scene/SubScene.hpp>
#include <CNAUI/scene/transform/Rotate.hpp>
#include <CNAUI/stage/Stage.hpp>

using namespace cnaui::scene;
using cnaui::scene::paint::Color;

namespace
{
    int count = 400;
    double seconds = 0;
    bool boxesOnly = false;

    class Turner : public cnaui::animation::AnimationTimer
    {
    public:
        Turner(std::shared_ptr<transform::Rotate> turn, std::shared_ptr<control::Label> label) : turn_(std::move(turn)), label_(std::move(label)) {}
        void handle(long long now) override
        {
            if (start_ == 0)
                start_ = second_ = now;
            turn_->setAngle(static_cast<double>(now - start_) / 1e9 * 20);
            ++frames_;
            ++all_;
            if (now - second_ >= 1'000'000'000)
            {
                const double fps = frames_ * 1e9 / static_cast<double>(now - second_);
                label_->setText(std::to_string(count) + " shapes, " + std::to_string(static_cast<int>(std::lround(fps))) + " frames per second");
                std::printf("fps %.1f\n", fps);
                std::fflush(stdout);
                frames_ = 0;
                second_ = now;
            }
            if (seconds > 0 && static_cast<double>(now - start_) / 1e9 >= seconds)
            {
                std::printf("mean fps %.1f over %.0f s with %d shapes\n", all_ * 1e9 / static_cast<double>(now - start_), seconds, count);
                std::fflush(stdout);
                stop();
                cnaui::application::Platform::exit();
            }
        }

    private:
        std::shared_ptr<transform::Rotate> turn_;
        std::shared_ptr<control::Label> label_;
        long long start_ = 0, second_ = 0;
        long long frames_ = 0, all_ = 0;
    };

    class ManyShapes : public cnaui::application::Application
    {
    public:
        void start(cnaui::stage::Stage& stage) override
        {
            auto shapes = std::make_shared<Group>();
            const int side = static_cast<int>(std::ceil(std::cbrt(count)));
            auto shiny = std::make_shared<paint::PhongMaterial>(Color::CRIMSON);
            shiny->setSpecularColor(Color::WHITE);
            shiny->setSpecularPower(24);
            auto plain = std::make_shared<paint::PhongMaterial>(Color::CORNFLOWERBLUE);
            for (int i = 0; i < count; ++i)
            {
                std::shared_ptr<shape::Shape3D> s;
                if (i % 2 == 0 && !boxesOnly)
                    s = std::make_shared<shape::Sphere>(12);
                else
                    s = std::make_shared<shape::Box>(boxesOnly ? 8 : 18, boxesOnly ? 8 : 18, boxesOnly ? 8 : 18);
                s->setMaterial(i % 2 == 0 ? shiny : plain);
                s->setTranslateX((i % side - side / 2.0) * 40);
                s->setTranslateY((i / side % side - side / 2.0) * 40);
                s->setTranslateZ((i / (side * side) - side / 2.0) * 40);
                shapes->getChildren().add(s);
            }
            auto turn = std::make_shared<transform::Rotate>(0, transform::Rotate::Y_AXIS);
            shapes->getTransforms().add(turn);
            auto light = std::make_shared<PointLight>(Color::WHITE);
            light->setTranslateX(-300);
            light->setTranslateY(-300);
            light->setTranslateZ(-600);
            auto world = std::make_shared<Group>(shapes, light, std::make_shared<AmbientLight>(Color::gray(0.2)));
            world->setTranslateX(400);
            world->setTranslateY(300);
            world->setTranslateZ(side * 25.0);
            auto space = std::make_shared<SubScene>(world, 800, 600, true, SceneAntialiasing::DISABLED);
            space->setFill(Color::BLACK);
            space->setCamera(std::make_shared<PerspectiveCamera>());
            auto label = std::make_shared<control::Label>(std::to_string(count) + " shapes");
            label->setTextFill(Color::WHITE);
            auto root = std::make_shared<layout::StackPane>(space, label);
            layout::StackPane::setAlignment(label, cnaui::geometry::Pos::TOP_LEFT);
            stage.setScene(std::make_shared<Scene>(root, 800, 600));
            stage.setTitle("Many shapes");
            stage.show();
            timer_ = std::make_shared<Turner>(turn, label);
            timer_->start();
        }

    private:
        std::shared_ptr<Turner> timer_;
    };
}

int main(int argc, char** argv)
{
    if (argc > 1)
        count = std::max(1, std::atoi(argv[1]));
    if (argc > 2)
        seconds = std::atof(argv[2]);
    if (argc > 3)
        boxesOnly = std::string(argv[3]) == "boxes";
    return cnaui::application::Application::launch<ManyShapes>(argc, argv);
}
