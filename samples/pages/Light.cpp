// SPDX-License-Identifier: MIT
// More of javafx.scene.effect (blends of inputs, displacement, lights of the Lighting effect) and the lights and cameras of
// javafx.scene (spot and directional lights, the parallel camera, snapshots with parameters).
#include <cmath>
#include <format>

#include <CNAUI/scene/AmbientLight.hpp>
#include <CNAUI/scene/Group.hpp>
#include <CNAUI/scene/LightBase.hpp>
#include <CNAUI/scene/ParallelCamera.hpp>
#include <CNAUI/scene/PerspectiveCamera.hpp>
#include <CNAUI/scene/SnapshotParameters.hpp>
#include <CNAUI/scene/SubScene.hpp>
#include <CNAUI/scene/control/CheckBox.hpp>
#include <CNAUI/scene/control/ChoiceBox.hpp>
#include <CNAUI/scene/control/Slider.hpp>
#include <CNAUI/scene/effect/Effects.hpp>
#include <CNAUI/scene/image/ImageView.hpp>
#include <CNAUI/scene/image/WritableImage.hpp>
#include <CNAUI/scene/paint/Color.hpp>
#include <CNAUI/scene/paint/PhongMaterial.hpp>
#include <CNAUI/scene/shape/Box.hpp>
#include <CNAUI/scene/shape/Circle.hpp>
#include <CNAUI/scene/shape/Rectangle.hpp>
#include <CNAUI/scene/shape/Sphere.hpp>
#include <CNAUI/scene/text/Text.hpp>
#include <CNAUI/scene/transform/Transform.hpp>
#include <CNAUI/collections/FXCollections.hpp>

#include "Parts.hpp"
#include "Sample.hpp"

using namespace cnaui;
using namespace cnaui::scene;
using namespace cnaui::scene::effect;
using control::Label;
using paint::Color;
using samples::button;
using samples::group;
using samples::row;

namespace
{
    NodePtr framed(const NodePtr& node, const std::string& caption)
    {
        auto box = std::make_shared<layout::VBox>(6, std::make_shared<Group>(node), std::make_shared<Label>(caption));
        box->setAlignment(geometry::Pos::BOTTOM_CENTER);
        return box;
    }
    std::shared_ptr<image::WritableImage> stripes()
    {
        auto image = std::make_shared<image::WritableImage>(60, 60);
        for (int y = 0; y < 60; ++y)
            for (int x = 0; x < 60; ++x)
                image->getPixelWriter()->setColor(x, y, (x / 10) % 2 ? Color::DARKSLATEBLUE : Color::LIGHTSTEELBLUE);
        return image;
    }
}

CNAUI_SAMPLE("javafx.scene.effect", "Blend",
             "Effects made of inputs: a Blend of a color and an image in each mode; a DisplacementMap that moves the pixels of a text by a FloatMap "
             "of waves; a Shadow that is only the shadow; the Lighting effect with a distant, a point and a spot light.",
             [](samples::Context&) -> NodePtr {
                 auto modes = samples::flow({});
                 for (const auto& [name, mode] : {std::pair{"MULTIPLY", BlendMode::MULTIPLY}, std::pair{"SCREEN", BlendMode::SCREEN}, std::pair{"OVERLAY", BlendMode::OVERLAY},
                                                  std::pair{"DIFFERENCE", BlendMode::DIFFERENCE}, std::pair{"ADD", BlendMode::ADD}, std::pair{"LIGHTEN", BlendMode::LIGHTEN}})
                 {
                     auto rectangle = std::make_shared<shape::Rectangle>(60, 60);
                     rectangle->setEffect(std::make_shared<Blend>(mode, std::make_shared<ImageInput>(stripes()), std::make_shared<ColorInput>(0, 0, 60, 60, Color::rgb(230, 120, 40, 0.8))));
                     modes->getChildren().add(framed(rectangle, name));
                 }
                 auto map = std::make_shared<FloatMap>(220, 50);
                 for (int x = 0; x < 220; ++x)
                     for (int y = 0; y < 50; ++y)
                         map->setSamples(x, y, 0.0F, static_cast<float>(std::sin(x / 10.0) * 0.08));
                 auto waved = std::make_shared<text::Text>("Displaced text");
                 waved->setStyle("-fx-font-size: 28px; -fx-font-weight: bold; -fx-fill: #1c7ed6;");
                 waved->setEffect(std::make_shared<DisplacementMap>(map));
                 auto shadow = std::make_shared<shape::Circle>(30, Color::GOLD);
                 shadow->setEffect(std::make_shared<Shadow>(BlurType::GAUSSIAN, Color::rgb(0, 0, 0, 0.7), 12));
                 auto lights = samples::flow({});
                 const std::pair<const char*, std::shared_ptr<Light>> kinds[] = {
                     {"Light.Distant", std::make_shared<Light::Distant>(45, 45, Color::WHITE)},
                     {"Light.Point", std::make_shared<Light::Point>(20, 20, 40, Color::WHITE)},
                     {"Light.Spot", std::make_shared<Light::Spot>(30, 30, 80, 2, Color::WHITE)}};
                 for (const auto& [name, light] : kinds)
                 {
                     auto lit = std::make_shared<shape::Rectangle>(80, 60, Color::CORNFLOWERBLUE);
                     auto lighting = std::make_shared<Lighting>(light);
                     lighting->setSurfaceScale(4);
                     lit->setEffect(lighting);
                     lights->getChildren().add(framed(lit, name));
                 }
                 return std::make_shared<layout::VBox>(14, group("Blend of an ImageInput and a ColorInput", {modes}), group("DisplacementMap with a FloatMap", {waved}),
                                                       group("Shadow", {shadow}), group("Lighting", {lights}));
             })

CNAUI_SAMPLE("javafx.scene", "SpotLight",
             "The lights of a scene in space: a spot light with its direction, angles and falloff, a directional light, a point light with its "
             "attenuation and range; switch each on and off. A parallel camera instead of the perspective one, and a snapshot of the view with "
             "parameters (a fill and a viewport).",
             [](samples::Context& context) -> NodePtr {
                 auto floor = std::make_shared<shape::Box>(500, 10, 300);
                 floor->setTranslateY(60);
                 floor->setMaterial(std::make_shared<paint::PhongMaterial>(Color::LIGHTGRAY));
                 auto ball = std::make_shared<shape::Sphere>(50);
                 auto shiny = std::make_shared<paint::PhongMaterial>(Color::WHITE);
                 shiny->setSpecularColor(Color::WHITE);
                 ball->setMaterial(shiny);
                 auto cube = std::make_shared<shape::Box>(70, 70, 70);
                 cube->setTranslateX(-150);
                 cube->setMaterial(std::make_shared<paint::PhongMaterial>(Color::WHITE));
                 auto spot = std::make_shared<SpotLight>(Color::ORANGERED);
                 spot->setTranslateY(-250);
                 spot->setDirection(geometry::Point3D(0, 1, 0));
                 spot->setInnerAngle(15);
                 spot->setOuterAngle(35);
                 spot->setFalloff(1);
                 auto sun = std::make_shared<DirectionalLight>(Color::rgb(120, 160, 255));
                 sun->setDirection(geometry::Point3D(1, 1, 1));
                 auto bulb = std::make_shared<PointLight>(Color::LIMEGREEN);
                 bulb->setTranslateX(180);
                 bulb->setTranslateY(-40);
                 bulb->setTranslateZ(-80);
                 bulb->setMaxRange(400);
                 bulb->setLinearAttenuation(0.002);
                 auto ambient = std::make_shared<AmbientLight>(Color::rgb(40, 40, 40));
                 auto world = std::make_shared<Group>(floor, ball, cube, spot, sun, bulb, ambient);
                 world->getTransforms().add(std::make_shared<transform::Rotate>(20, transform::Rotate::X_AXIS));
                 auto perspective = std::make_shared<PerspectiveCamera>(true);
                 perspective->setTranslateZ(-700);
                 perspective->setFarClip(3000);
                 auto view = std::make_shared<SubScene>(world, 620, 280, true, SceneAntialiasing::BALANCED);
                 view->setFill(Color::web("#16191d"));
                 view->setCamera(perspective);
                 const auto toggle = [](const char* name, const std::shared_ptr<LightBase>& light) {
                     auto box = std::make_shared<control::CheckBox>(name);
                     box->setSelected(true);
                     light->lightOnProperty().bind(box->selectedProperty());
                     return box;
                 };
                 auto parallel = std::make_shared<control::CheckBox>("ParallelCamera");
                 parallel->selectedProperty().addListener([view, perspective](const auto&, bool, bool on) {
                     if (!on)
                         return view->setCamera(perspective);
                     auto camera = std::make_shared<ParallelCamera>();
                     camera->setTranslateX(-310);
                     camera->setTranslateY(-140);
                     view->setCamera(camera);
                 });
                 auto snapshot = std::make_shared<image::ImageView>();
                 auto take = button("snapshot with a fill and a viewport", [view, snapshot, &context] {
                     SnapshotParameters parameters;
                     parameters.setFill(Color::DARKRED);
                     parameters.setViewport(geometry::Rectangle2D(150, 50, 320, 180));
                     snapshot->setImage(view->snapshot(parameters));
                     snapshot->setFitWidth(160);
                     snapshot->setPreserveRatio(true);
                     context.log(std::format("snapshot {:.0f} by {:.0f}", snapshot->getImage()->getWidth(), snapshot->getImage()->getHeight()));
                 });
                 return std::make_shared<layout::VBox>(10, view, row({toggle("SpotLight", spot), toggle("DirectionalLight", sun), toggle("PointLight", bulb), toggle("AmbientLight", ambient), parallel}),
                                                       row({take, snapshot}));
             })
