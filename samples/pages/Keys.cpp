// SPDX-License-Identifier: MIT
// More of javafx.scene.input: key combinations as accelerators and mnemonics, the context menu request, a full press-drag-release
// gesture across nodes, what a pick finds, and the events of touch screens and gestures.
#include <format>

#include <CNAUI/scene/Scene.hpp>
#include <CNAUI/scene/control/TextField.hpp>
#include <CNAUI/scene/input/InputEvents.hpp>
#include <CNAUI/scene/input/KeyCombination.hpp>
#include <CNAUI/scene/input/Mnemonic.hpp>
#include <CNAUI/scene/input/MouseDragEvent.hpp>
#include <CNAUI/scene/input/PickResult.hpp>
#include <CNAUI/scene/input/RotateEvent.hpp>
#include <CNAUI/scene/input/SwipeEvent.hpp>
#include <CNAUI/scene/input/TouchEvent.hpp>
#include <CNAUI/scene/input/TouchPoint.hpp>
#include <CNAUI/scene/input/ZoomEvent.hpp>
#include <CNAUI/scene/layout/Pane.hpp>
#include <CNAUI/scene/layout/StackPane.hpp>
#include <CNAUI/scene/paint/Color.hpp>
#include <CNAUI/scene/shape/Circle.hpp>
#include <CNAUI/scene/shape/Rectangle.hpp>

#include "Parts.hpp"
#include "Sample.hpp"

using namespace cnaui;
using namespace cnaui::scene;
using namespace cnaui::scene::input;
using control::Label;
using paint::Color;
using samples::button;
using samples::group;
using samples::row;

CNAUI_SAMPLE("javafx.scene.input", "KeyCombination",
             "Key combinations: made from a key code and modifiers, from a character, or parsed from a name; their names and display texts; whether "
             "they match a key event; as accelerators of the scene (here Ctrl+Shift+K while this page is shown) and as mnemonics.",
             [](samples::Context& context) -> NodePtr {
                 const KeyCodeCombination save(KeyCode::S, KeyCombination::SHORTCUT_DOWN);
                 const KeyCharacterCombination plus("+", KeyCombination::CONTROL_DOWN);
                 const auto parsed = KeyCombination::valueOf("Ctrl+Shift+K");
                 for (const auto* combination : {static_cast<const KeyCombination*>(&save), static_cast<const KeyCombination*>(&plus), &parsed})
                     context.log(std::format("{}: shown as '{}'", combination->getName(), combination->getDisplayText()));
                 auto field = std::make_shared<control::TextField>();
                 field->setPromptText("press keys here: does the event match Ctrl+Shift+K?");
                 field->setOnKeyPressed([&context, parsed](KeyEvent& e) {
                     if (parsed.match(e))
                         context.log("the event matches " + parsed.getName());
                 });
                 auto root = std::make_shared<layout::VBox>(10, field, std::make_shared<Label>("Ctrl+Shift+K is an accelerator of the scene while this page is shown."));
                 struct Accelerator
                 {
                     Scene* scene = nullptr;
                     KeyCombination combination;
                     util::ScopedSubscription watching;
                     ~Accelerator()
                     {
                         if (scene != nullptr)
                             scene->getAccelerators().remove(combination);
                     }
                 };
                 auto accelerator = samples::keep(*root, std::make_shared<Accelerator>());
                 accelerator->combination = parsed;
                 accelerator->watching = root->sceneProperty().subscribe([accelerator, &context](Scene* scene) {
                     if (accelerator->scene != nullptr)
                         accelerator->scene->getAccelerators().remove(accelerator->combination);
                     accelerator->scene = scene;
                     if (scene != nullptr)
                         scene->getAccelerators().put(accelerator->combination, [&context] { context.log("the accelerator Ctrl+Shift+K ran"); });
                 });
                 return root;
             })

CNAUI_SAMPLE("javafx.scene.input", "MouseDragEvent",
             "A full press-drag-release gesture: startFullDrag on the source lets the targets under the mouse hear MOUSE_DRAG_ENTERED, OVER, "
             "EXITED and RELEASED; a ContextMenuEvent comes on the secondary button; the PickResult of an event names the node and point found. "
             "Touch, zoom, rotate and swipe events reach the same handlers on screens that send them.",
             [](samples::Context& context) -> NodePtr {
                 auto source = std::make_shared<shape::Circle>(25, Color::ORANGE);
                 source->setOnDragDetected([raw = source.get(), &context](MouseEvent&) {
                     raw->startFullDrag();
                     context.log("startFullDrag");
                 });
                 auto targets = row({}, 16);
                 for (const char* name : {"one", "two", "three"})
                 {
                     auto target = std::make_shared<layout::StackPane>(std::make_shared<Label>(name));
                     target->setPrefSize(100, 70);
                     target->setStyle("-fx-background-color: #e9ecef; -fx-border-color: #868e96;");
                     target->setOnMouseDragEntered([raw = target.get(), &context, name](MouseDragEvent&) {
                         raw->setStyle("-fx-background-color: #d3f9d8; -fx-border-color: #2b8a3e;");
                         context.log(std::string("drag entered ") + name);
                     });
                     target->setOnMouseDragExited([raw = target.get()](MouseDragEvent&) { raw->setStyle("-fx-background-color: #e9ecef; -fx-border-color: #868e96;"); });
                     target->setOnMouseDragReleased([&context, name](MouseDragEvent&) { context.log(std::string("released over ") + name); });
                     targets->getChildren().add(target);
                 }
                 auto picker = std::make_shared<layout::Pane>(std::make_shared<shape::Rectangle>(20, 10, 120, 60), std::make_shared<shape::Circle>(200, 40, 30, Color::SEAGREEN));
                 picker->setPrefSize(300, 90);
                 picker->setMaxSize(300, 90);
                 picker->setStyle("-fx-border-color: #bbbbbb;");
                 picker->setOnMouseClicked([&context](MouseEvent& e) {
                     const auto result = e.getPickResult();
                     context.log(std::format("picked {} at {}", result.getIntersectedNode() ? result.getIntersectedNode()->getTypeSelector() : std::string("nothing"),
                                             result.getIntersectedPoint().toString()));
                 });
                 picker->setOnContextMenuRequested([&context](ContextMenuEvent& e) {
                     context.log(std::format("context menu requested at {:.0f},{:.0f}, by the keyboard: {}", e.getX(), e.getY(), e.isKeyboardTrigger()));
                 });
                 picker->setOnZoom([&context](ZoomEvent& e) { context.log(std::format("zoom by {:.2f}", e.getZoomFactor())); });
                 picker->setOnRotate([&context](RotateEvent& e) { context.log(std::format("rotate by {:.1f}", e.getAngle())); });
                 picker->setOnSwipeLeft([&context](SwipeEvent&) { context.log("swipe left"); });
                 picker->setOnTouchPressed([&context](TouchEvent& e) {
                     context.log(std::format("touch pressed, {} points", e.getTouchCount()));
                     for (const TouchPoint& point : e.getTouchPoints())
                         context.log(std::format("  TouchPoint {} at {:.0f},{:.0f}{}", point.getId(), point.getX(), point.getY(), point.getState() == TouchPoint::State::PRESSED ? ", pressed" : ""));
                 });
                 return std::make_shared<layout::VBox>(14, group("drag the orange circle over the boxes", {row({source, targets}, 30)}),
                                                       group("click (PickResult) or press the secondary button (ContextMenuEvent)", {picker}));
             })
