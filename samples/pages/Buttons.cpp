// SPDX-License-Identifier: MIT
// javafx.scene.control: buttons, toggles, check boxes, radio buttons, hyperlinks, labels and tooltips.
#include <format>

#include <CNAUI/scene/control/CheckBox.hpp>
#include <CNAUI/scene/control/Hyperlink.hpp>
#include <CNAUI/scene/control/RadioButton.hpp>
#include <CNAUI/scene/control/Slider.hpp>
#include <CNAUI/scene/control/TextField.hpp>
#include <CNAUI/scene/control/ToggleButton.hpp>
#include <CNAUI/scene/control/ToggleGroup.hpp>
#include <CNAUI/scene/control/Tooltip.hpp>
#include <CNAUI/scene/paint/Color.hpp>
#include <CNAUI/scene/shape/Circle.hpp>
#include <CNAUI/scene/shape/Rectangle.hpp>

#include "Parts.hpp"
#include "Sample.hpp"

using namespace cnaui;
using namespace cnaui::scene;
using namespace cnaui::scene::control;
using samples::button;
using samples::flow;
using samples::group;
using samples::row;

namespace
{
    NodePtr dot(const paint::Color& color) { return std::make_shared<shape::Circle>(6, color); }
}

CNAUI_SAMPLE("javafx.scene.control", "Button",
             "A button fires an action when it is clicked, or pressed with the space key while it has the focus. The default button fires on Enter "
             "anywhere in the window, the cancel button on Escape. A mnemonic (Alt and the underlined letter) fires it too.",
             [](samples::Context& context) -> NodePtr {
                 auto plain = button("Plain", [&context] { context.log("Plain: onAction"); });
                 auto ok = button("Default (Enter)", [&context] { context.log("Default: onAction"); });
                 ok->setDefaultButton(true);
                 auto cancel = button("Cancel (Escape)", [&context] { context.log("Cancel: onAction"); });
                 cancel->setCancelButton(true);
                 auto mnemonic = button("_Mnemonic (Alt+M)", [&context] { context.log("Mnemonic: onAction"); });
                 mnemonic->setMnemonicParsing(true);
                 auto disabled = button("Disabled", [&context] { context.log("never"); });
                 disabled->setDisable(true);
                 auto graphics = flow({});
                 for (const auto display : {ContentDisplay::LEFT, ContentDisplay::RIGHT, ContentDisplay::TOP, ContentDisplay::BOTTOM, ContentDisplay::GRAPHIC_ONLY, ContentDisplay::TEXT_ONLY})
                 {
                     static const char* const names[] = {"TOP", "RIGHT", "BOTTOM", "LEFT", "CENTER", "GRAPHIC_ONLY", "TEXT_ONLY"};
                     auto made = std::make_shared<Button>(names[static_cast<int>(display)], dot(paint::Color::CORNFLOWERBLUE));
                     made->setContentDisplay(display);
                     made->setMnemonicParsing(false); // the _ of the names is a letter here, not the mark of a mnemonic
                     graphics->getChildren().add(made);
                 }
                 auto field = std::make_shared<TextField>();
                 field->setPromptText("Enter here fires the default button");
                 auto armed = button("Watch armed", [] {});
                 armed->armedProperty().addListener([&context](const auto&, bool, bool now) { context.log(std::format("armed: {}", now)); });
                 auto wide = std::make_shared<Button>("A long text that does not fit");
                 wide->setPrefWidth(120);
                 return std::make_shared<layout::VBox>(14, group("onAction, default and cancel buttons, mnemonic, disable", {flow({plain, ok, cancel, mnemonic, disabled}), field}),
                                                       group("graphic and contentDisplay", {graphics}), group("armed while the mouse is pressed on it", {armed}),
                                                       group("text cut to its width with an ellipsis", {wide}));
             })

CNAUI_SAMPLE("javafx.scene.control", "ToggleButton",
             "A toggle button stays selected until it is clicked again. In a ToggleGroup at most one is selected, and clicking the selected one "
             "leaves none selected.",
             [](samples::Context& context) -> NodePtr {
                 auto alone = std::make_shared<ToggleButton>("On its own");
                 alone->selectedProperty().addListener([&context](const auto&, bool, bool now) { context.log(std::format("On its own: selected {}", now)); });
                 auto group1 = std::make_shared<ToggleGroup>();
                 auto left = std::make_shared<ToggleButton>("Left"), middle = std::make_shared<ToggleButton>("Middle"), right = std::make_shared<ToggleButton>("Right");
                 for (const auto& toggle : {left, middle, right})
                 {
                     toggle->setToggleGroup(group1);
                     toggle->setUserData(toggle->getText());
                 }
                 middle->setSelected(true);
                 group1->selectedToggleProperty().addListener([&context](const auto&, Toggle*, Toggle* now) {
                     context.log(now ? "selectedToggle: " + std::any_cast<std::string>(now->getUserData()) : std::string("selectedToggle: none"));
                 });
                 auto keep = std::make_shared<layout::VBox>(14, group("selected", {alone}), group("in a ToggleGroup", {row({left, middle, right}, 0)}),
                                                            row({button("selectToggle(Right)", [group1, right] { group1->selectToggle(right.get()); }),
                                                                 button("none", [group1] { group1->selectToggle(nullptr); })}));
                 samples::keep(*keep, group1);
                 return keep;
             })

CNAUI_SAMPLE("javafx.scene.control", "CheckBox",
             "A check box is selected or not; with allowIndeterminate it also has a third state, undefined, and clicking goes through the three.",
             [](samples::Context& context) -> NodePtr {
                 auto two = std::make_shared<CheckBox>("Two states");
                 auto three = std::make_shared<CheckBox>("Three states (allowIndeterminate)");
                 three->setAllowIndeterminate(true);
                 three->setIndeterminate(true);
                 for (const auto& box : {two, three})
                 {
                     const auto report = [&context, raw = box.get()] {
                         context.log(std::format("{}: selected {}, indeterminate {}", raw->getText(), raw->isSelected(), raw->isIndeterminate()));
                     };
                     box->selectedProperty().addListener([report](const auto&, bool, bool) { report(); });
                     box->indeterminateProperty().addListener([report](const auto&, bool, bool) { report(); });
                 }
                 auto disabled = std::make_shared<CheckBox>("Disabled and selected");
                 disabled->setSelected(true);
                 disabled->setDisable(true);
                 return std::make_shared<layout::VBox>(10, two, three, disabled, button("fire() the three-state box", [three] { three->fire(); }));
             })

CNAUI_SAMPLE("javafx.scene.control", "RadioButton",
             "Radio buttons in a group: selecting one deselects the others, and clicking the selected one keeps it selected. The arrow keys move "
             "between them.",
             [](samples::Context& context) -> NodePtr {
                 auto choices = std::make_shared<ToggleGroup>();
                 auto root = std::make_shared<layout::VBox>(8);
                 samples::keep(*root, choices);
                 for (const char* name : {"Small", "Medium", "Large"})
                 {
                     auto radio = std::make_shared<RadioButton>(name);
                     radio->setToggleGroup(choices);
                     radio->selectedProperty().addListener([&context, name](const auto&, bool, bool now) { context.log(std::format("{}: selected {}", name, now)); });
                     root->getChildren().add(radio);
                 }
                 return root;
             })

CNAUI_SAMPLE("javafx.scene.control", "Hyperlink",
             "A hyperlink looks like a link in a web page; once fired it is visited and shows so, until visited is set back.",
             [](samples::Context& context) -> NodePtr {
                 auto link = std::make_shared<Hyperlink>("Read more");
                 link->setOnAction([&context, raw = link.get()] { context.log(std::format("onAction, visited {}", raw->isVisited())); });
                 auto withGraphic = std::make_shared<Hyperlink>("With a graphic", dot(paint::Color::SEAGREEN));
                 return std::make_shared<layout::VBox>(10, link, withGraphic, button("setVisited(false)", [link] { link->setVisited(false); }));
             })

CNAUI_SAMPLE("javafx.scene.control", "Label",
             "A label shows a text and a graphic: aligned in its room, wrapped over lines or cut with an ellipsis in the chosen place, "
             "underlined, with a mnemonic that moves the focus to the node it labels.",
             [](samples::Context& context) -> NodePtr {
                 const std::string text = "The quick brown fox jumps over the lazy dog";
                 auto cases = std::make_shared<layout::VBox>(6);
                 static const char* const overruns[] = {"CLIP", "ELLIPSIS", "WORD_ELLIPSIS", "CENTER_ELLIPSIS", "CENTER_WORD_ELLIPSIS", "LEADING_ELLIPSIS", "LEADING_WORD_ELLIPSIS"};
                 for (int i = 0; i < 7; ++i)
                 {
                     auto label = std::make_shared<Label>(text);
                     label->setTextOverrun(static_cast<OverrunStyle>(i));
                     label->setPrefWidth(190);
                     label->setStyle("-fx-border-color: #bbbbbb;");
                     cases->getChildren().add(row({label, std::make_shared<Label>(overruns[i])}));
                 }
                 auto wrapped = std::make_shared<Label>(text + ", and again: " + text);
                 wrapped->setWrapText(true);
                 wrapped->setMaxWidth(260);
                 wrapped->setUnderline(true);
                 auto aligned = std::make_shared<Label>("bottom right");
                 aligned->setPrefSize(200, 50);
                 aligned->setAlignment(geometry::Pos::BOTTOM_RIGHT);
                 aligned->setStyle("-fx-border-color: #bbbbbb;");
                 auto colored = std::make_shared<Label>("textFill and graphic", std::make_shared<shape::Rectangle>(12, 12, paint::Color::ORANGE));
                 colored->setTextFill(paint::Color::FIREBRICK);
                 auto field = std::make_shared<TextField>();
                 auto mnemonic = std::make_shared<Label>("_Name (Alt+N focuses the field):");
                 mnemonic->setMnemonicParsing(true);
                 mnemonic->setLabelFor(field);
                 field->focusedProperty().addListener([&context](const auto&, bool, bool now) { context.log(std::format("field focused: {}", now)); });
                 auto truncated = std::make_shared<Label>(text);
                 auto width = std::make_shared<Slider>(40, 320, 320);
                 truncated->prefWidthProperty().bind(width->valueProperty());
                 truncated->textTruncatedProperty().addListener([&context](const auto&, bool, bool now) { context.log(std::format("textTruncated: {}", now)); });
                 return std::make_shared<layout::VBox>(14, group("textOverrun", {cases}), group("wrapText, underline, alignment", {wrapped, aligned}), group("textFill, graphic", {colored}),
                                                       group("mnemonic and labelFor", {row({mnemonic, field})}), group("textTruncated", {width, truncated}));
             })

CNAUI_SAMPLE("javafx.scene.control", "Tooltip",
             "A tooltip appears when the pointer rests over a node, after showDelay, stays for showDuration, and goes after hideDelay once the "
             "pointer has left. It can hold a graphic and wrap its text.",
             [](samples::Context& context) -> NodePtr {
                 auto quick = std::make_shared<Button>("Quick tooltip");
                 auto tip = std::make_shared<Tooltip>("Shown after 100 ms");
                 tip->setShowDelay(util::Duration::millis(100));
                 tip->setOnShown([&context](auto&) { context.log("tooltip shown"); });
                 tip->setOnHidden([&context](auto&) { context.log("tooltip hidden"); });
                 quick->setTooltip(tip);
                 auto rich = std::make_shared<Label>("A label with a long tooltip");
                 auto long_ = std::make_shared<Tooltip>("A tooltip with a graphic and a long text that wraps over several lines, as its maximum width is 200 pixels.");
                 long_->setGraphic(dot(paint::Color::GOLD));
                 long_->setWrapText(true);
                 long_->setMaxWidth(200);
                 Tooltip::install(*rich, long_);
                 return std::make_shared<layout::VBox>(14, quick, rich);
             })
