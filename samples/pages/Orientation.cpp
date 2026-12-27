// SPDX-License-Identifier: MIT
// javafx.geometry: the orientation of nodes (left to right, right to left, inherited) and bounds of nodes with what they answer.
#include <format>

#include <CNAUI/collections/FXCollections.hpp>
#include <CNAUI/scene/control/CheckBox.hpp>
#include <CNAUI/scene/control/ChoiceBox.hpp>
#include <CNAUI/scene/control/ProgressBar.hpp>
#include <CNAUI/scene/control/Slider.hpp>
#include <CNAUI/scene/control/TabPane.hpp>
#include <CNAUI/scene/control/TextField.hpp>
#include <CNAUI/scene/input/InputEvents.hpp>
#include <CNAUI/scene/layout/Pane.hpp>
#include <CNAUI/scene/paint/Color.hpp>
#include <CNAUI/scene/shape/Circle.hpp>
#include <CNAUI/scene/shape/Rectangle.hpp>

#include <algorithm>
#include <CNAUI/detail/EnumNames.hpp>
#include <CNAUI/geometry/Enums.hpp>
#include "Parts.hpp"
#include "Sample.hpp"

using namespace cnaui;
using namespace cnaui::scene;
using control::Label;
using geometry::NodeOrientation;
using paint::Color;
using samples::button;
using samples::group;
using samples::row;

CNAUI_SAMPLE("javafx.geometry", "NodeOrientation",
             "Right to left mirrors what lies inside a node: rows start at the right, sliders and progress bars grow to the left, a text field "
             "starts at the right, tabs come from the right; text itself is not mirrored. INHERIT takes the orientation of the parent; the "
             "last row keeps LEFT_TO_RIGHT whatever its parent says. Below, Bounds: click inside the frame to ask whether the point is in "
             "the bounds of the circle and the square, and whether they intersect.",
             [](samples::Context& context) -> NodePtr {
                 auto tabs = std::make_shared<control::TabPane>(std::make_shared<control::Tab>("first", std::make_shared<Label>("content of the first tab")),
                                                                std::make_shared<control::Tab>("second"));
                 tabs->setPrefHeight(70);
                 auto progress = std::make_shared<control::ProgressBar>(0.3);
                 auto fixed = row({std::make_shared<Label>("always LEFT_TO_RIGHT:"), std::make_shared<control::CheckBox>("check"), std::make_shared<control::Slider>(0, 10, 2)});
                 fixed->setNodeOrientation(NodeOrientation::LEFT_TO_RIGHT);
                 auto mirrored = std::make_shared<layout::VBox>(8, row({button("one", [] {}), button("two", [] {}), std::make_shared<control::CheckBox>("three")}),
                                                                row({std::make_shared<control::Slider>(0, 10, 3), progress, std::make_shared<control::TextField>("text starts here")}), tabs, fixed);
                 mirrored->setStyle("-fx-border-color: #adb5bd; -fx-padding: 8;");
                 auto choice = std::make_shared<control::ChoiceBox<std::string>>(collections::FXCollections::observableArrayList<std::string>("LEFT_TO_RIGHT", "RIGHT_TO_LEFT", "INHERIT"));
                 choice->setValue("INHERIT");
                 choice->valueProperty().addListener([mirrored, fixed, &context](const auto&, const std::string&, const std::string& now) {
                     mirrored->setNodeOrientation(now == "LEFT_TO_RIGHT" ? NodeOrientation::LEFT_TO_RIGHT : now == "RIGHT_TO_LEFT" ? NodeOrientation::RIGHT_TO_LEFT : NodeOrientation::INHERIT);
                     const auto name = [](NodeOrientation o) { return o == NodeOrientation::RIGHT_TO_LEFT ? "RIGHT_TO_LEFT" : "LEFT_TO_RIGHT"; };
                     context.log(std::format("effective: box {}, last row {}", name(mirrored->getEffectiveNodeOrientation()), name(fixed->getEffectiveNodeOrientation())));
                 });
                 auto circle = std::make_shared<shape::Circle>(90, 60, 40, Color::rgb(250, 82, 82, 0.6));
                 auto square = std::make_shared<shape::Rectangle>(110, 30, 90, 70);
                 square->setFill(Color::rgb(34, 139, 230, 0.5));
                 auto frame = std::make_shared<layout::Pane>(circle, square);
                 frame->setPrefSize(300, 120);
                 frame->setMaxSize(300, 120);
                 frame->setStyle("-fx-background-color: white; -fx-border-color: #ced4da;");
                 frame->setOnMouseClicked([circle, square, &context](input::MouseEvent& e) {
                     const auto c = circle->getBoundsInParent(), s = square->getBoundsInParent();
                     context.log(std::format("{:.0f},{:.0f}: in the circle's bounds {}, in the square's {}; the bounds intersect {}; circle bounds {}", e.getX(), e.getY(),
                                             c.contains(e.getX(), e.getY()), s.contains(e.getX(), e.getY()), c.intersects(s), c.toString()));
                 });
                 return std::make_shared<layout::VBox>(10, row({std::make_shared<Label>("nodeOrientation of the box"), choice}), mirrored, group("Bounds", {frame}));
             })

CNAUI_SAMPLE("javafx.geometry", "HorizontalDirection",
             "HorizontalDirection (LEFT, RIGHT) and VerticalDirection (UP, DOWN) name a way to go: each button moves the dot one step that "
             "way, inside the frame.",
             [](samples::Context& context) -> NodePtr {
                 auto dot = std::make_shared<shape::Circle>(110, 50, 8, Color::web("#e8590c"));
                 auto frame = std::make_shared<layout::Pane>(dot);
                 frame->setPrefSize(220, 100);
                 frame->setMaxSize(220, 100);
                 frame->setStyle("-fx-background-color: white; -fx-border-color: #ced4da;");
                 const auto across = [dot, &context](geometry::HorizontalDirection way) {
                     dot->setCenterX(std::clamp(dot->getCenterX() + (way == geometry::HorizontalDirection::LEFT ? -20 : 20), 10.0, 210.0));
                     context.log(std::format("{}: x {:.0f}", cnaui::detail::enumeratorNameOf(way), dot->getCenterX()));
                 };
                 const auto down = [dot, &context](geometry::VerticalDirection way) {
                     dot->setCenterY(std::clamp(dot->getCenterY() + (way == geometry::VerticalDirection::UP ? -20 : 20), 10.0, 90.0));
                     context.log(std::format("{}: y {:.0f}", cnaui::detail::enumeratorNameOf(way), dot->getCenterY()));
                 };
                 return std::make_shared<layout::VBox>(10, frame,
                                                       row({button("LEFT", [across] { across(geometry::HorizontalDirection::LEFT); }),
                                                            button("RIGHT", [across] { across(geometry::HorizontalDirection::RIGHT); }),
                                                            button("UP", [down] { down(geometry::VerticalDirection::UP); }),
                                                            button("DOWN", [down] { down(geometry::VerticalDirection::DOWN); })}));
             })
