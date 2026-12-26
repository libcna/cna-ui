// SPDX-License-Identifier: MIT
// javafx.scene.control: text input (TextField, PasswordField, TextArea, TextFormatter) and controls that hold a number
// (Slider, Spinner, ScrollBar, ProgressBar, ProgressIndicator).
#include <format>

#include <CNAUI/collections/FXCollections.hpp>
#include <CNAUI/scene/control/CheckBox.hpp>
#include <CNAUI/scene/control/PasswordField.hpp>
#include <CNAUI/scene/control/ProgressBar.hpp>
#include <CNAUI/scene/control/ProgressIndicator.hpp>
#include <CNAUI/scene/control/ScrollBar.hpp>
#include <CNAUI/scene/control/Slider.hpp>
#include <CNAUI/scene/control/Spinner.hpp>
#include <CNAUI/scene/control/TextArea.hpp>
#include <CNAUI/scene/control/TextField.hpp>
#include <CNAUI/scene/control/TextFormatter.hpp>
#include <CNAUI/util/converter/IntegerStringConverter.hpp>

#include "Parts.hpp"
#include "Sample.hpp"

using namespace cnaui;
using namespace cnaui::scene;
using namespace cnaui::scene::control;
using samples::button;
using samples::flow;
using samples::group;
using samples::row;

CNAUI_SAMPLE("javafx.scene.control", "TextField",
             "A line of text to type in: a prompt while it is empty, onAction on Enter, the caret and the selection as properties, editing by "
             "methods (insert, delete, replace the selection, undo, redo, cut, copy, paste) and not editable at all.",
             [](samples::Context& context) -> NodePtr {
                 auto field = std::make_shared<TextField>();
                 field->setPromptText("type, then press Enter");
                 field->setPrefColumnCount(24);
                 field->setOnAction([&context, raw = field.get()] { context.log("onAction: '" + raw->getText() + "'"); });
                 auto where = std::make_shared<Label>();
                 const auto show = [raw = field.get(), where] {
                     where->setText(std::format("length {}, caret {}, anchor {}, selected '{}'", raw->getLength(), raw->getCaretPosition(), raw->getAnchor(), raw->getSelectedText()));
                 };
                 show();
                 field->caretPositionProperty().addListener([show](const auto&, int, int) { show(); });
                 field->anchorProperty().addListener([show](const auto&, int, int) { show(); });
                 field->textProperty().addListener([show](const auto&, const std::string&, const std::string&) { show(); });
                 auto readOnly = std::make_shared<TextField>("not editable, but selectable");
                 readOnly->setEditable(false);
                 auto right = std::make_shared<TextField>("aligned to the right");
                 right->setAlignment(geometry::Pos::CENTER_RIGHT);
                 TextField* raw = field.get();
                 return std::make_shared<layout::VBox>(
                     12, group("typing", {field, where}),
                     group("methods", {flow({button("appendText(\"!\")", [raw] { raw->appendText("!"); }), button("insertText(0, \">\")", [raw] { raw->insertText(0, ">"); }),
                                             button("selectAll", [raw] { raw->requestFocus(); raw->selectAll(); }), button("selectRange(1, 3)", [raw] { raw->requestFocus(); raw->selectRange(1, 3); }),
                                             button("replaceSelection(\"#\")", [raw] { raw->replaceSelection("#"); }), button("deleteText(0, 1)", [raw] { if (raw->getLength() > 0) raw->deleteText(0, 1); }),
                                             button("undo", [raw, &context] { context.log(std::format("undoable {}", raw->isUndoable())); raw->undo(); }),
                                             button("redo", [raw, &context] { context.log(std::format("redoable {}", raw->isRedoable())); raw->redo(); }),
                                             button("copy", [raw] { raw->copy(); }), button("cut", [raw] { raw->cut(); }), button("paste", [raw] { raw->paste(); }),
                                             button("clear", [raw] { raw->clear(); })})}),
                     group("editable false, alignment", {readOnly, right}));
             })

CNAUI_SAMPLE("javafx.scene.control", "PasswordField",
             "A text field that shows a dot for each character and lets nothing be copied or cut out of it.",
             [](samples::Context& context) -> NodePtr {
                 auto password = std::make_shared<PasswordField>();
                 password->setPromptText("password");
                 auto strength = std::make_shared<Label>();
                 password->textProperty().addListener([strength](const auto&, const std::string&, const std::string& now) {
                     strength->setText(now.size() < 6 ? "too short" : now.size() < 10 ? "fair" : "strong");
                 });
                 password->setOnAction([&context, raw = password.get()] { context.log(std::format("onAction: {} characters", raw->getLength())); });
                 return std::make_shared<layout::VBox>(10, password, strength, button("copy (does nothing)", [raw = password.get()] { raw->selectAll(); raw->copy(); }));
             })

CNAUI_SAMPLE("javafx.scene.control", "TextArea",
             "Several lines of text: wrapped at the width or scrolled sideways, with a preferred number of rows and columns, and scrolled by "
             "scrollTop and scrollLeft.",
             [](samples::Context& context) -> NodePtr {
                 std::string text;
                 for (int i = 1; i <= 30; ++i)
                     text += std::format("Line {}: a sentence long enough to need wrapping when the area is narrow.\n", i);
                 auto area = std::make_shared<TextArea>(text);
                 area->setPrefRowCount(8);
                 area->setPrefColumnCount(40);
                 auto wrap = std::make_shared<CheckBox>("wrapText");
                 area->wrapTextProperty().bind(wrap->selectedProperty());
                 area->scrollTopProperty().addListener([&context](const auto&, double, double now) { context.log(std::format("scrollTop {:.0f}", now)); });
                 TextArea* raw = area.get();
                 return std::make_shared<layout::VBox>(10, wrap, area, row({button("scrollTop 0", [raw] { raw->setScrollTop(0); }), button("scrollTop 200", [raw] { raw->setScrollTop(200); }),
                                                                            button("appendText", [raw] { raw->appendText("One more line.\n"); })}));
             })

CNAUI_SAMPLE("javafx.scene.control", "TextFormatter",
             "A TextFormatter filters every change before it is made and converts the text to a value: here only digits get in, at most six, "
             "and the value follows the text when Enter is pressed or the field loses the focus.",
             [](samples::Context& context) -> NodePtr {
                 auto field = std::make_shared<TextField>("42");
                 auto formatter = std::make_shared<TextFormatter<int>>(std::make_shared<util::converter::IntegerStringConverter>(), 42, [&context](TextFormatterBase::Change& change) -> TextFormatterBase::Change* {
                     const std::string next = change.getControlNewText();
                     if (next.size() > 6 || next.find_first_not_of("0123456789") != std::string::npos)
                     {
                         context.log("refused: '" + change.getText() + "'");
                         return nullptr;
                     }
                     return &change;
                 });
                 field->setTextFormatter(formatter);
                 auto value = std::make_shared<Label>();
                 value->textProperty().bind(formatter->valueProperty().asString("value %d"));
                 return std::make_shared<layout::VBox>(10, field, value, button("setValue(7)", [formatter] { formatter->setValue(7); }));
             })

CNAUI_SAMPLE("javafx.scene.control", "Slider",
             "A slider picks a number between min and max: with tick marks and labels, snapping to the ticks, vertical, moved by the keys in "
             "blockIncrement steps; valueChanging is true while the thumb is dragged.",
             [](samples::Context& context) -> NodePtr {
                 auto plain = std::make_shared<Slider>(0, 100, 30);
                 auto ticks = std::make_shared<Slider>(0, 100, 50);
                 ticks->setShowTickMarks(true);
                 ticks->setShowTickLabels(true);
                 ticks->setMajorTickUnit(25);
                 ticks->setMinorTickCount(4);
                 ticks->setSnapToTicks(true);
                 ticks->setBlockIncrement(5);
                 auto vertical = std::make_shared<Slider>(0, 10, 7);
                 vertical->setOrientation(geometry::Orientation::VERTICAL);
                 vertical->setShowTickMarks(true);
                 vertical->setMajorTickUnit(5);
                 vertical->setPrefHeight(140);
                 auto shown = std::make_shared<Label>();
                 shown->textProperty().bind(ticks->valueProperty().asString("snapped value %.1f"));
                 ticks->valueChangingProperty().addListener([&context](const auto&, bool, bool now) { context.log(std::format("valueChanging {}", now)); });
                 return row({std::make_shared<layout::VBox>(12, group("plain", {plain}), group("ticks, labels, snapToTicks", {ticks, shown}),
                                                            row({button("increment", [raw = ticks.get()] { raw->increment(); }), button("decrement", [raw = ticks.get()] { raw->decrement(); }),
                                                                 button("adjustValue(62)", [raw = ticks.get()] { raw->adjustValue(62); })})),
                             group("vertical", {vertical})},
                            30);
             })

CNAUI_SAMPLE("javafx.scene.control", "Spinner",
             "A spinner steps through values with its arrows, the arrow keys or the mouse held down: integers, decimals or a list, wrapping "
             "around at the ends if asked to, editable or not, with the arrows in each of their places.",
             [](samples::Context& context) -> NodePtr {
                 auto integers = std::make_shared<Spinner<int>>(0, 10, 5);
                 integers->valueProperty().addListener([&context](const auto&, int, int now) { context.log(std::format("integer {}", now)); });
                 auto decimals = std::make_shared<Spinner<double>>(0.0, 1.0, 0.5, 0.1);
                 decimals->setEditable(true);
                 auto words = std::make_shared<Spinner<std::string>>(collections::FXCollections::observableArrayList<std::string>("north", "east", "south", "west"));
                 words->getValueFactory()->setWrapAround(true);
                 auto styles = flow({});
                 for (const char* style : {"", Spinner<int>::STYLE_CLASS_ARROWS_ON_RIGHT_HORIZONTAL, Spinner<int>::STYLE_CLASS_ARROWS_ON_LEFT_VERTICAL, Spinner<int>::STYLE_CLASS_ARROWS_ON_LEFT_HORIZONTAL,
                                           Spinner<int>::STYLE_CLASS_SPLIT_ARROWS_VERTICAL, Spinner<int>::STYLE_CLASS_SPLIT_ARROWS_HORIZONTAL})
                 {
                     auto spinner = std::make_shared<Spinner<int>>(0, 99, 7);
                     spinner->setPrefWidth(110);
                     if (*style)
                         spinner->getStyleClass().add(style);
                     styles->getChildren().add(spinner);
                 }
                 return std::make_shared<layout::VBox>(12, group("integers 0 to 10", {integers}), group("decimals, editable", {decimals}), group("a list that wraps around", {words}),
                                                       group("places of the arrows", {styles}),
                                                       row({button("increment(2)", [raw = integers.get()] { raw->increment(2); }), button("decrement()", [raw = integers.get()] { raw->decrement(); })}));
             })

CNAUI_SAMPLE("javafx.scene.control", "ProgressBar",
             "Progress bars and indicators show a share from 0 to 1; with a negative progress they are indeterminate and move to show that work "
             "goes on.",
             [](samples::Context& context) -> NodePtr {
                 auto bar = std::make_shared<ProgressBar>(0.3), unknownBar = std::make_shared<ProgressBar>();
                 auto indicator = std::make_shared<ProgressIndicator>(0.3), unknown = std::make_shared<ProgressIndicator>();
                 auto amount = std::make_shared<Slider>(0, 1, 0.3);
                 bar->progressProperty().bind(amount->valueProperty());
                 indicator->progressProperty().bind(amount->valueProperty());
                 unknown->indeterminateProperty().addListener([&context](const auto&, bool, bool now) { context.log(std::format("indeterminate {}", now)); });
                 return std::make_shared<layout::VBox>(12, group("progress from the slider", {amount, row({bar, indicator}, 20)}), group("indeterminate", {row({unknownBar, unknown}, 20)}),
                                                       button("set the indicator to 1 (done)", [raw = unknown.get()] { raw->setProgress(1); }));
             })

CNAUI_SAMPLE("javafx.scene.control", "ScrollBar",
             "A scroll bar: its thumb is visibleAmount long in a track from min to max, the arrows move by unitIncrement, a click in the track "
             "by blockIncrement.",
             [](samples::Context& context) -> NodePtr {
                 auto horizontal = std::make_shared<ScrollBar>(), vertical = std::make_shared<ScrollBar>();
                 horizontal->setMax(100);
                 horizontal->setVisibleAmount(20);
                 horizontal->setUnitIncrement(1);
                 horizontal->setBlockIncrement(20);
                 horizontal->setPrefWidth(300);
                 vertical->setOrientation(geometry::Orientation::VERTICAL);
                 vertical->setPrefHeight(150);
                 horizontal->valueProperty().addListener([&context](const auto&, double, double now) { context.log(std::format("value {:.1f}", now)); });
                 return row({horizontal, vertical, button("increment", [raw = horizontal.get()] { raw->increment(); })}, 20);
             })
