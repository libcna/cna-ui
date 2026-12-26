// SPDX-License-Identifier: MIT
// What every node has (javafx.scene.Node), the public skins of the controls (javafx.scene.control.skin) and the platform
// (javafx.application.Platform).
#include <format>
#include <thread>

#include <CNAUI/application/Platform.hpp>
#include <CNAUI/scene/Cursor.hpp>
#include <CNAUI/scene/Group.hpp>
#include <CNAUI/scene/control/CheckBox.hpp>
#include <CNAUI/scene/control/ChoiceBox.hpp>
#include <CNAUI/scene/control/Slider.hpp>
#include <CNAUI/scene/control/skin/ButtonSkin.hpp>
#include <CNAUI/scene/control/skin/CheckBoxSkin.hpp>
#include <CNAUI/scene/control/CheckBox.hpp>
#include <CNAUI/scene/effect/Effects.hpp>
#include <CNAUI/scene/layout/Pane.hpp>
#include <CNAUI/scene/paint/Color.hpp>
#include <CNAUI/scene/shape/Circle.hpp>
#include <CNAUI/scene/shape/Rectangle.hpp>
#include <CNAUI/collections/FXCollections.hpp>

#include "Parts.hpp"
#include "Sample.hpp"

using namespace cnaui;
using namespace cnaui::scene;
using control::Label;
using paint::Color;
using samples::button;
using samples::group;
using samples::row;

CNAUI_SAMPLE("javafx.scene", "Node",
             "What every node has: opacity, visibility, whether it is managed by its parent's layout, disable, a clip, a cursor, a blend mode, "
             "its order among its siblings, an effect, whether the mouse reaches it, and its bounds in its own and its parent's coordinates.",
             [](samples::Context& context) -> NodePtr {
                 auto pane = std::make_shared<layout::Pane>();
                 pane->setPrefSize(400, 180);
                 pane->setMaxSize(400, 180);
                 pane->setStyle("-fx-background-color: white; -fx-border-color: #bbbbbb;");
                 auto back = std::make_shared<shape::Rectangle>(60, 30, 200, 110);
                 back->setFill(Color::LIGHTSKYBLUE);
                 auto front = std::make_shared<shape::Circle>(230, 90, 60, Color::TOMATO);
                 front->setOnMouseClicked([&context](auto&) { context.log("the circle was clicked"); });
                 back->setOnMouseClicked([&context](auto&) { context.log("the rectangle was clicked"); });
                 pane->getChildren().addAll(back, front);
                 auto opacity = std::make_shared<control::Slider>(0, 1, 1);
                 front->opacityProperty().bind(opacity->valueProperty());
                 const auto toggle = [](const std::string& text, bool selected, std::function<void(bool)> act) {
                     auto box = std::make_shared<control::CheckBox>(text);
                     box->setSelected(selected);
                     box->selectedProperty().addListener([act](const auto&, bool, bool now) { act(now); });
                     return box;
                 };
                 auto visible = toggle("visible", true, [front](bool on) { front->setVisible(on); });
                 auto clip = toggle("clip to a rectangle", false, [front](bool on) { front->setClip(on ? std::make_shared<shape::Rectangle>(170, 40, 120, 70) : nullptr); });
                 auto shadow = toggle("effect", false, [front](bool on) { front->setEffect(on ? std::make_shared<effect::DropShadow>(10, 4, 4, Color::rgb(0, 0, 0, 0.5)) : nullptr); });
                 auto transparent = toggle("mouseTransparent", false, [front](bool on) { front->setMouseTransparent(on); });
                 auto behind = toggle("viewOrder 1 (behind)", false, [front](bool on) { front->setViewOrder(on ? 1 : 0); });
                 auto blend = std::make_shared<control::ChoiceBox<std::string>>(collections::FXCollections::observableArrayList<std::string>("SRC_OVER", "MULTIPLY", "SCREEN", "DIFFERENCE"));
                 blend->getSelectionModel()->select(0);
                 blend->valueProperty().addListener([front](const auto&, const std::string&, const std::string& now) {
                     front->setBlendMode(now == "MULTIPLY" ? effect::BlendMode::MULTIPLY : now == "SCREEN" ? effect::BlendMode::SCREEN
                                                                                    : now == "DIFFERENCE" ? effect::BlendMode::DIFFERENCE : effect::BlendMode::SRC_OVER);
                 });
                 auto cursor = std::make_shared<control::ChoiceBox<std::string>>(collections::FXCollections::observableArrayList<std::string>("DEFAULT", "HAND", "CROSSHAIR", "MOVE", "WAIT"));
                 cursor->getSelectionModel()->select(0);
                 cursor->valueProperty().addListener([front](const auto&, const std::string&, const std::string& now) {
                     front->setCursor(now == "HAND" ? Cursor::HAND : now == "CROSSHAIR" ? Cursor::CROSSHAIR : now == "MOVE" ? Cursor::MOVE : now == "WAIT" ? Cursor::WAIT : Cursor::DEFAULT);
                 });
                 auto bounds = button("bounds of the circle", [front, &context] {
                     context.log("boundsInLocal " + front->getBoundsInLocal().toString());
                     context.log("boundsInParent " + front->getBoundsInParent().toString());
                     context.log("layoutBounds " + front->getLayoutBounds().toString());
                     context.log("center in the scene " + front->localToScene(geometry::Point2D(230, 90)).toString());
                 });
                 auto lookups = button("lookupAll(\"Circle\")", [pane, &context] { context.log(std::format("{} node(s) found", pane->lookupAll("Circle").size())); });
                 return std::make_shared<layout::VBox>(10, pane, row({std::make_shared<Label>("opacity"), opacity, visible, clip, shadow}),
                                                       row({transparent, behind, std::make_shared<Label>("blendMode"), blend, std::make_shared<Label>("cursor"), cursor}),
                                                       row({bounds, lookups, button("toBack()", [front] { front->toBack(); }), button("toFront()", [front] { front->toFront(); })}));
             })

CNAUI_SAMPLE("javafx.scene.control.skin", "ButtonSkin",
             "The skins of the controls are public classes, as in JavaFX: a control can be given a new instance of its skin, or of a skin of its "
             "own, and a skin knows its control.",
             [](samples::Context& context) -> NodePtr {
                 auto target = std::make_shared<control::Button>("A button");
                 auto check = std::make_shared<control::CheckBox>("A check box");
                 target->skinProperty().addListener([&context](const auto&, const auto&, const auto& now) { context.log(now ? "the button has a new skin" : "the button has no skin"); });
                 return std::make_shared<layout::VBox>(12, row({target, check}),
                                                       row({button("setSkin(new ButtonSkin)", [target] { target->setSkin(std::make_shared<control::skin::ButtonSkin>(*target)); }),
                                                            button("setSkin(new CheckBoxSkin)", [check] { check->setSkin(std::make_shared<control::skin::CheckBoxSkin>(*check)); }),
                                                            button("skin->getNode()", [target, &context] {
                                                                context.log(std::format("the skin's node is the button: {}", target->getSkin() && target->getSkin()->getNode() == target));
                                                            })}));
             })

CNAUI_SAMPLE("javafx.application", "Platform",
             "The platform: work given to the UI thread from another thread with runLater, the question whether a thread is the UI thread, and the "
             "parameters the application was started with.",
             [](samples::Context& context) -> NodePtr {
                 auto status = std::make_shared<Label>("press the button");
                 return std::make_shared<layout::VBox>(12, row({button("runLater from a thread", [status, &context] {
                                                                    context.log(std::format("pressed on the UI thread: {}", application::Platform::isFxApplicationThread()));
                                                                    std::thread([status, &context] {
                                                                        const bool onUi = application::Platform::isFxApplicationThread();
                                                                        application::Platform::runLater([status, onUi, &context] {
                                                                            status->setText("done on the UI thread, from a thread that was the UI thread: " + std::string(onUi ? "yes" : "no"));
                                                                            context.log(std::format("runLater: on the UI thread {}", application::Platform::isFxApplicationThread()));
                                                                        });
                                                                    }).detach();
                                                                })}),
                                                       status);
             })
