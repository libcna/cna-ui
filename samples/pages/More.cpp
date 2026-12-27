// SPDX-License-Identifier: MIT
// 3D (shapes, materials, lights, cameras), javafx.scene.media (sound clips, music and its spectrum) and javafx.fxml.
#include <cmath>
#include <filesystem>
#include <format>
#include <fstream>
#include <numbers>
#include <sstream>

#include <CNAUI/fxml/FXMLLoader.hpp>
#include <CNAUI/scene/AmbientLight.hpp>
#include <CNAUI/scene/Group.hpp>
#include <CNAUI/scene/LightBase.hpp>
#include <CNAUI/scene/PerspectiveCamera.hpp>
#include <CNAUI/scene/SubScene.hpp>
#include <CNAUI/scene/control/CheckBox.hpp>
#include <CNAUI/scene/control/Slider.hpp>
#include <CNAUI/scene/control/TextField.hpp>
#include <CNAUI/scene/control/ToggleButton.hpp>
#include <CNAUI/detail/EnumNames.hpp>
#include <CNAUI/scene/media/AudioClip.hpp>
#include <CNAUI/scene/media/MediaException.hpp>
#include <CNAUI/scene/media/MediaPlayer.hpp>
#include <CNAUI/scene/paint/Color.hpp>
#include <CNAUI/scene/paint/PhongMaterial.hpp>
#include <CNAUI/scene/shape/Box.hpp>
#include <CNAUI/scene/shape/Cylinder.hpp>
#include <CNAUI/scene/shape/MeshView.hpp>
#include <CNAUI/scene/shape/Rectangle.hpp>
#include <CNAUI/scene/shape/Sphere.hpp>
#include <CNAUI/scene/shape/TriangleMesh.hpp>
#include <CNAUI/scene/transform/Transform.hpp>

#include "Parts.hpp"
#include "Sample.hpp"

using namespace cnaui;
using namespace cnaui::scene;
using control::Label;
using paint::Color;
using samples::button;
using samples::group;
using samples::row;

CNAUI_SAMPLE("javafx.scene", "SubScene",
             "Shapes in space in a SubScene with a depth buffer: a box, a sphere, a cylinder and a mesh of triangles, with Phong materials, lit "
             "by a point light and an ambient light, seen through a perspective camera; filled or as lines, turned with the sliders.",
             [](samples::Context& context) -> NodePtr {
                 const auto material = [](const Color& color) {
                     auto made = std::make_shared<paint::PhongMaterial>(color);
                     made->setSpecularColor(Color::WHITE);
                     made->setSpecularPower(24);
                     return made;
                 };
                 auto box = std::make_shared<shape::Box>(80, 80, 80);
                 box->setMaterial(material(Color::CORNFLOWERBLUE));
                 box->setTranslateX(-150);
                 auto sphere = std::make_shared<shape::Sphere>(50);
                 sphere->setMaterial(material(Color::TOMATO));
                 sphere->setTranslateX(-30);
                 auto cylinder = std::make_shared<shape::Cylinder>(35, 100);
                 cylinder->setMaterial(material(Color::MEDIUMSEAGREEN));
                 cylinder->setTranslateX(80);
                 auto mesh = std::make_shared<shape::TriangleMesh>();
                 mesh->getPoints().addAll(0, -50, 0, -45, 40, -45, 45, 40, -45, 45, 40, 45, -45, 40, 45);
                 mesh->getTexCoords().addAll(0, 0);
                 mesh->getFaces().addAll(0, 0, 2, 0, 1, 0, 0, 0, 3, 0, 2, 0, 0, 0, 4, 0, 3, 0, 0, 0, 1, 0, 4, 0, 1, 0, 2, 0, 3, 0, 1, 0, 3, 0, 4, 0);
                 auto pyramid = std::make_shared<shape::MeshView>(mesh);
                 pyramid->setMaterial(material(Color::GOLD));
                 pyramid->setTranslateX(190);
                 auto turnY = std::make_shared<transform::Rotate>(20, transform::Rotate::Y_AXIS), turnX = std::make_shared<transform::Rotate>(-20, transform::Rotate::X_AXIS);
                 auto shapes = std::make_shared<Group>(box, sphere, cylinder, pyramid);
                 shapes->getTransforms().addAll(turnX, turnY);
                 auto light = std::make_shared<PointLight>(Color::WHITE);
                 light->setTranslateX(-200);
                 light->setTranslateY(-200);
                 light->setTranslateZ(-300);
                 auto world = std::make_shared<Group>(shapes, light, std::make_shared<AmbientLight>(Color::rgb(70, 70, 70)));
                 auto camera = std::make_shared<PerspectiveCamera>(true);
                 camera->setTranslateZ(-600);
                 camera->setFarClip(2000);
                 auto view = std::make_shared<SubScene>(world, 620, 300, true, SceneAntialiasing::BALANCED);
                 view->setFill(Color::web("#20252b"));
                 view->setCamera(camera);
                 auto aroundY = std::make_shared<control::Slider>(-180, 180, 20), aroundX = std::make_shared<control::Slider>(-90, 90, -20);
                 turnY->angleProperty().bind(aroundY->valueProperty());
                 turnX->angleProperty().bind(aroundX->valueProperty());
                 auto lines = std::make_shared<control::CheckBox>("DrawMode.LINE");
                 lines->selectedProperty().addListener([shapes](const auto&, bool, bool now) {
                     for (const auto& child : shapes->getChildren())
                         if (auto* solid = dynamic_cast<shape::Shape3D*>(child.get()))
                             solid->setDrawMode(now ? shape::DrawMode::LINE : shape::DrawMode::FILL);
                 });
                 sphere->setOnMouseClicked([&context](auto&) { context.log("the sphere was clicked"); });
                 return std::make_shared<layout::VBox>(10, view, row({std::make_shared<Label>("around Y"), aroundY, std::make_shared<Label>("around X"), aroundX, lines}));
             })

namespace
{
    /// Writes a sound of one channel as a WAV file.
    std::string wave(const std::string& name, double seconds, const std::function<double(double)>& sample)
    {
        constexpr int RATE = 44100;
        const auto path = (std::filesystem::temp_directory_path() / name).string();
        std::ofstream file(path, std::ios::binary);
        const auto number = [&file](std::uint32_t value, int bytes) {
            for (int i = 0; i < bytes; ++i)
                file.put(static_cast<char>(value >> (8 * i)));
        };
        const auto count = static_cast<std::uint32_t>(RATE * seconds);
        file << "RIFF";
        number(36 + count * 2, 4);
        file << "WAVEfmt ";
        number(16, 4);
        number(1, 2);
        number(1, 2);
        number(RATE, 4);
        number(RATE * 2, 4);
        number(2, 2);
        number(16, 2);
        file << "data";
        number(count * 2, 4);
        for (std::uint32_t i = 0; i < count; ++i)
            number(static_cast<std::uint32_t>(static_cast<int>(12000 * sample(static_cast<double>(i) / RATE))), 2);
        return path;
    }
}

CNAUI_SAMPLE("javafx.scene.media", "MediaPlayer",
             "Sound: an AudioClip played at once, with its volume, balance and rate; a MediaPlayer that plays music again and again, pauses and "
             "stops, tells its time, and gives the spectrum of what it plays to an AudioSpectrumListener. A file that cannot be read ends in "
             "a MediaException that says what went wrong.",
             [](samples::Context& context) -> NodePtr {
                 struct State
                 {
                     std::shared_ptr<media::AudioClip> note;
                     std::shared_ptr<media::MediaPlayer> music;
                 };
                 auto root = std::make_shared<layout::VBox>(12);
                 auto state = samples::keep(*root, std::make_shared<State>());
                 state->note = std::make_shared<media::AudioClip>(wave("cnaui-samples-note.wav", 0.8, [](double t) {
                     return std::sin(2 * std::numbers::pi * 440 * t) * std::exp(-4 * t);
                 }));
                 state->music = std::make_shared<media::MediaPlayer>(std::make_shared<media::Media>(wave("cnaui-samples-tune.wav", 2, [](double t) {
                     const double pitch = 220.0 * std::pow(2.0, static_cast<int>(t * 4) % 4 * 3 / 12.0);
                     return 0.6 * std::sin(2 * std::numbers::pi * pitch * t);
                 })));
                 state->music->setCycleCount(media::MediaPlayer::INDEFINITE);
                 auto rate = std::make_shared<control::Slider>(0.5, 2, 1), balance = std::make_shared<control::Slider>(-1, 1, 0);
                 auto play = button("play the clip", [state, rate, balance] { state->note->play(0.8, balance->getValue(), rate->getValue(), 0, 0); });
                 auto bars = std::make_shared<layout::HBox>(2);
                 bars->setAlignment(geometry::Pos::BOTTOM_LEFT);
                 bars->setPrefHeight(60);
                 bars->setMinHeight(60);
                 std::vector<std::shared_ptr<shape::Rectangle>> heights;
                 for (int i = 0; i < 32; ++i)
                     bars->getChildren().add(heights.emplace_back(std::make_shared<shape::Rectangle>(12, 1, Color::web("#3a7bd5"))));
                 state->music->setAudioSpectrumNumBands(32);
                 state->music->setAudioSpectrumInterval(0.05);
                 state->music->setAudioSpectrumListener([heights, raw = state->music.get()](double, double, const std::vector<float>& magnitudes, const std::vector<float>&) {
                     const double threshold = raw->getAudioSpectrumThreshold();
                     for (std::size_t i = 0; i < heights.size() && i < magnitudes.size(); ++i)
                         heights[i]->setHeight(std::max(1.0, (magnitudes[i] - threshold) / -threshold * 60));
                 });
                 state->music->statusProperty().addListener([&context](const auto&, auto, auto now) {
                     static const char* const names[] = {"UNKNOWN", "READY", "PAUSED", "PLAYING", "STOPPED", "STALLED", "HALTED", "DISPOSED"};
                     context.log(std::string("status ") + names[static_cast<int>(now)]);
                 });
                 auto time = std::make_shared<Label>();
                 time->textProperty().bind(state->music->currentTimeProperty().asString());
                 root->getChildren().addAll(group("AudioClip", {row({play, std::make_shared<Label>("rate"), rate, std::make_shared<Label>("balance"), balance})}),
                                            group("MediaPlayer", {row({button("play", [state] { state->music->play(); }), button("pause", [state] { state->music->pause(); }),
                                                                       button("stop", [state] { state->music->stop(); }), time}),
                                                                  bars}));
                 root->getChildren().add(button("open a file that is not there", [&context] {
                     try
                     {
                         (void)std::make_shared<media::AudioClip>((std::filesystem::temp_directory_path() / "cnaui-samples-no-such-sound.wav").string());
                     }
                     catch (const media::MediaException& error)
                     {
                         context.log(std::format("MediaException {}: {}", cnaui::detail::enumeratorNameOf(error.getType()), error.what()));
                     }
                 }));
                 return root;
             })

CNAUI_SAMPLE("javafx.fxml", "FXMLLoader",
             "FXML describes a scene in XML: the loader makes the nodes, sets their properties, places them in their parents and gives the nodes "
             "with an fx:id in its namespace, where the code finds them.",
             [](samples::Context& context) -> NodePtr {
                 std::istringstream source(R"(<?xml version="1.0" encoding="UTF-8"?>
<?import javafx.geometry.Insets?>
<?import javafx.scene.control.*?>
<?import javafx.scene.layout.*?>
<VBox spacing="8" xmlns:fx="http://javafx.com/fxml/1">
    <padding><Insets top="10" right="10" bottom="10" left="10"/></padding>
    <Label text="This part of the page was loaded from FXML." style="-fx-font-weight: bold;"/>
    <GridPane hgap="8" vgap="6">
        <Label text="Name:" GridPane.rowIndex="0" GridPane.columnIndex="0"/>
        <TextField fx:id="name" promptText="your name" GridPane.rowIndex="0" GridPane.columnIndex="1"/>
        <Label text="Size:" GridPane.rowIndex="1" GridPane.columnIndex="0"/>
        <Slider fx:id="size" min="0" max="10" value="4" showTickLabels="true" GridPane.rowIndex="1" GridPane.columnIndex="1"/>
    </GridPane>
    <HBox spacing="8">
        <Button fx:id="greet" text="Greet" defaultButton="true"/>
        <CheckBox fx:id="polite" text="politely" selected="true"/>
    </HBox>
</VBox>)");
                 fxml::FXMLLoader loader;
                 auto root = loader.load<layout::VBox>(source);
                 auto& names = loader.getNamespace();
                 const auto find = [&names]<typename T>(const std::string& id) { return std::any_cast<reflect::Object>(*names.get(id)).as<T>(); };
                 auto name = find.template operator()<control::TextField>("name");
                 auto size = find.template operator()<control::Slider>("size");
                 auto polite = find.template operator()<control::CheckBox>("polite");
                 find.template operator()<control::Button>("greet")->setOnAction([&context, name, size, polite] {
                     context.log(std::format("{} {} (size {:.0f})", polite->isSelected() ? "Good day," : "Hi", name->getText().empty() ? "stranger" : name->getText(), size->getValue()));
                 });
                 return root;
             })
