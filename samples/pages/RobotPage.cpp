// SPDX-License-Identifier: MIT
// javafx.scene.robot: a Robot that clicks, types and reads pixels in the windows of the application.
#include <format>

#include <CNAUI/animation/PauseTransition.hpp>
#include <CNAUI/scene/control/CheckBox.hpp>
#include <CNAUI/scene/control/TextField.hpp>
#include <CNAUI/scene/image/ImageView.hpp>
#include <CNAUI/scene/input/KeyCode.hpp>
#include <CNAUI/scene/input/MouseButton.hpp>
#include <CNAUI/scene/paint/Color.hpp>
#include <CNAUI/scene/robot/Robot.hpp>
#include <CNAUI/scene/shape/Rectangle.hpp>

#include "Parts.hpp"
#include "Sample.hpp"

using namespace cnaui;
using namespace cnaui::scene;
using control::Label;
using input::KeyCode;
using input::MouseButton;
using paint::Color;
using samples::button;
using samples::group;
using samples::row;

CNAUI_SAMPLE("javafx.scene.robot", "Robot",
             "A Robot that works the page as a user would: it moves the mouse to the text field and clicks it, types a word key by key, clicks "
             "the check box, reads the color of a pixel of the swatch, and captures the form as a picture. Its events reach the windows of "
             "the application; the pointer of the desktop stays where it is.",
             [](samples::Context& context) -> NodePtr {
                 auto field = std::make_shared<control::TextField>();
                 field->setPromptText("the robot types here");
                 auto check = std::make_shared<control::CheckBox>("checked by the robot");
                 auto swatch = std::make_shared<shape::Rectangle>(60, 30, Color::web("#2f9e44"));
                 auto form = std::make_shared<layout::VBox>(8, field, check, row({std::make_shared<Label>("swatch"), swatch}));
                 form->setStyle("-fx-padding: 10; -fx-border-color: #ced4da;");
                 form->setMaxWidth(300);
                 auto picture = std::make_shared<image::ImageView>();
                 const auto centre = [](const NodePtr& node) {
                     const auto b = node->localToScreen(node->getLayoutBounds());
                     return geometry::Point2D(b.getCenterX(), b.getCenterY());
                 };
                 auto run = button("let the robot work", [field, check, swatch, form, picture, centre, &context] {
                     auto robot = std::make_shared<robot::Robot>();
                     robot->mouseMove(centre(field));
                     robot->mouseClick(MouseButton::PRIMARY);
                     for (const KeyCode key : {KeyCode::H, KeyCode::E, KeyCode::L, KeyCode::L, KeyCode::O})
                         robot->keyType(key);
                     context.log(std::format("typed; the field holds '{}'", field->getText()));
                     robot->mouseMove(centre(check));
                     robot->mouseClick(MouseButton::PRIMARY);
                     context.log(std::format("clicked; the check box is {}", check->isSelected() ? "checked" : "not checked"));
                     context.log(std::format("mouse at {}", robot->getMousePosition().toString()));
                     // The pixels come from what is drawn: wait for the next frame.
                     auto later = std::make_shared<animation::PauseTransition>(util::Duration::millis(100));
                     later->setOnFinished([robot, swatch, form, picture, centre, later, &context](auto&) {
                         context.log("the swatch reads " + robot->getPixelColor(centre(swatch)).toString());
                         const auto b = form->localToScreen(form->getLayoutBounds());
                         picture->setImage(robot->getScreenCapture(nullptr, b.getMinX(), b.getMinY(), b.getWidth(), b.getHeight()));
                         context.log(std::format("captured {:.0f} by {:.0f}", picture->getImage()->getWidth(), picture->getImage()->getHeight()));
                     });
                     later->play();
                 });
                 return std::make_shared<layout::VBox>(12, form, run, group("getScreenCapture", {picture}));
             })
