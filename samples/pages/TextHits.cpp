// SPDX-License-Identifier: MIT
// javafx.scene.text: where a point falls in a text (HitInfo), the caret and range shapes, selection of a Text node, its bounds by
// TextBoundsType, and the smoothing of its glyphs.
#include <format>

#include <CNAUI/scene/control/ChoiceBox.hpp>
#include <CNAUI/scene/input/InputEvents.hpp>
#include <CNAUI/scene/layout/Pane.hpp>
#include <CNAUI/scene/paint/Color.hpp>
#include <CNAUI/scene/shape/Path.hpp>
#include <CNAUI/scene/shape/Rectangle.hpp>
#include <CNAUI/scene/text/Text.hpp>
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

CNAUI_SAMPLE("javafx.scene.text", "HitInfo",
             "Click in the text: hitTest gives the character under the point and where a caret would go (HitInfo), and caretShape draws that "
             "caret. Drag to select: rangeShape outlines the characters, and the Text node fills its own selection. The dashed box is the "
             "layoutBounds, whose height the TextBoundsType decides; the smoothing of glyphs is GRAY or LCD.",
             [](samples::Context& context) -> NodePtr {
                 auto text = std::make_shared<text::Text>("Hit me somewhere,\nthen drag over gyp words.");
                 text->setStyle("-fx-font-size: 26px;");
                 text->setTextOrigin(geometry::VPos::TOP);
                 text->relocate(20, 20);
                 text->setSelectionFill(Color::WHITE);
                 auto caret = std::make_shared<shape::Path>(), range = std::make_shared<shape::Path>();
                 caret->setStroke(Color::CRIMSON);
                 caret->setStrokeWidth(2);
                 range->setStroke(Color::DODGERBLUE);
                 range->setFill(Color::rgb(30, 144, 255, 0.25));
                 auto bounds = std::make_shared<shape::Rectangle>();
                 bounds->setFill(Color::TRANSPARENT);
                 bounds->setStroke(Color::GRAY);
                 bounds->getStrokeDashArray().addAll(std::vector<double>{4.0, 3.0});
                 for (const auto& shape : std::initializer_list<std::shared_ptr<shape::Shape>>{caret, range, bounds})
                 {
                     shape->setLayoutX(20);
                     shape->setLayoutY(20);
                     shape->setMouseTransparent(true);
                 }
                 const auto showBounds = [text, bounds] {
                     const auto b = text->getLayoutBounds();
                     bounds->setX(b.getMinX());
                     bounds->setY(b.getMinY());
                     bounds->setWidth(b.getWidth());
                     bounds->setHeight(b.getHeight());
                 };
                 auto pane = std::make_shared<layout::Pane>(range, text, caret, bounds);
                 pane->setPrefHeight(130);
                 pane->setStyle("-fx-background-color: white; -fx-border-color: #ced4da;");
                 auto anchor = std::make_shared<int>(0);
                 text->setOnMousePressed([text, caret, range, anchor, &context](input::MouseEvent& e) {
                     const auto hit = text->hitTest(geometry::Point2D(e.getX(), e.getY()));
                     *anchor = hit.getInsertionIndex();
                     caret->getElements().setAll(text->caretShape(hit.getCharIndex(), hit.isLeading()));
                     range->getElements().clear();
                     text->setSelectionStart(-1);
                     text->setSelectionEnd(-1);
                     context.log(std::format("char {}, insertion {}, leading {}", hit.getCharIndex(), hit.getInsertionIndex(), hit.isLeading()));
                 });
                 text->setOnMouseDragged([text, range, anchor](input::MouseEvent& e) {
                     const int at = text->hitTest(geometry::Point2D(e.getX(), e.getY())).getInsertionIndex();
                     const int from = std::min(at, *anchor), to = std::max(at, *anchor);
                     range->getElements().setAll(text->rangeShape(from, to));
                     text->setSelectionStart(from);
                     text->setSelectionEnd(to);
                 });
                 auto boundsType = std::make_shared<control::ChoiceBox<std::string>>(collections::FXCollections::observableArrayList<std::string>("LOGICAL", "VISUAL", "LOGICAL_VERTICAL_CENTER"));
                 boundsType->setValue("LOGICAL");
                 boundsType->valueProperty().addListener([text, showBounds, &context](const auto&, const std::string&, const std::string& now) {
                     text->setBoundsType(now == "VISUAL" ? text::TextBoundsType::VISUAL : now == "LOGICAL" ? text::TextBoundsType::LOGICAL : text::TextBoundsType::LOGICAL_VERTICAL_CENTER);
                     showBounds();
                     context.log("layoutBounds " + text->getLayoutBounds().toString());
                 });
                 auto smoothing = button("font smoothing GRAY / LCD", [text, &context] {
                     text->setFontSmoothingType(text->getFontSmoothingType() == text::FontSmoothingType::GRAY ? text::FontSmoothingType::LCD : text::FontSmoothingType::GRAY);
                     context.log(text->getFontSmoothingType() == text::FontSmoothingType::LCD ? "LCD" : "GRAY");
                 });
                 auto lines = button("underline and strikethrough", [text] {
                     text->setUnderline(!text->isUnderline());
                     text->setStrikethrough(text->isUnderline());
                 });
                 samples::keep(*pane, std::make_shared<util::ScopedSubscription>(text->layoutBoundsProperty().subscribe([showBounds] { showBounds(); })));
                 showBounds();
                 return std::make_shared<layout::VBox>(10, pane, row({std::make_shared<Label>("boundsType"), boundsType, smoothing, lines}));
             })
