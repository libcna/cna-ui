// SPDX-License-Identifier: MIT
// javafx.scene.control: controls that hold others (TabPane, TitledPane, Accordion, SplitPane, ScrollPane, Pagination, ToolBar,
// ButtonBar, Separator) and dialogs (Alert, TextInputDialog, ChoiceDialog, Dialog).
#include <format>

#include <CNAUI/scene/control/Accordion.hpp>
#include <CNAUI/scene/control/Alert.hpp>
#include <CNAUI/scene/control/ButtonBar.hpp>
#include <CNAUI/scene/control/ButtonType.hpp>
#include <CNAUI/scene/control/ChoiceDialog.hpp>
#include <CNAUI/scene/control/Dialog.hpp>
#include <CNAUI/scene/control/Pagination.hpp>
#include <CNAUI/scene/control/ScrollPane.hpp>
#include <CNAUI/scene/control/Separator.hpp>
#include <CNAUI/scene/control/SplitPane.hpp>
#include <CNAUI/scene/control/TabPane.hpp>
#include <CNAUI/scene/control/TextInputDialog.hpp>
#include <CNAUI/scene/control/TitledPane.hpp>
#include <CNAUI/scene/control/ToggleButton.hpp>
#include <CNAUI/scene/control/ToolBar.hpp>
#include <CNAUI/scene/layout/GridPane.hpp>
#include <CNAUI/scene/layout/StackPane.hpp>
#include <CNAUI/scene/paint/Color.hpp>
#include <CNAUI/scene/shape/Rectangle.hpp>
#include <CNAUI/stage/Stage.hpp>

#include "Parts.hpp"
#include "Sample.hpp"

using namespace cnaui;
using namespace cnaui::scene;
using namespace cnaui::scene::control;
using samples::button;
using samples::group;
using samples::row;

namespace
{
    NodePtr box(const std::string& text, const paint::Color& color, double width = 120, double height = 80)
    {
        auto pane = std::make_shared<layout::StackPane>(std::make_shared<Label>(text));
        pane->setPrefSize(width, height);
        pane->setStyle("-fx-background-color: " + samples::css(color) + ";");
        return pane;
    }
}

CNAUI_SAMPLE("javafx.scene.control", "TabPane",
             "Tabs on any side of the pane; closable ones close with their button (after a close request that may refuse), the selection model "
             "chooses the tab, and with the reorder drag policy the tabs can be moved with the mouse.",
             [](samples::Context& context) -> NodePtr {
                 auto tabs = std::make_shared<TabPane>();
                 for (int i = 1; i <= 4; ++i)
                 {
                     auto tab = std::make_shared<Tab>(std::format("Tab {}", i), box(std::format("Content of tab {}", i), paint::Color::hsb(i * 70.0, 0.25, 1.0), 300, 120));
                     tab->setOnSelectionChanged([&context, raw = tab.get()](auto&) {
                         if (raw->isSelected())
                             context.log(raw->getText() + " selected");
                     });
                     tabs->getTabs().add(tab);
                 }
                 auto keep = std::make_shared<Tab>("Refuses to close", box("onCloseRequest consumes the event", paint::Color::MISTYROSE, 300, 120));
                 keep->setOnCloseRequest([&context](auto& event) {
                     context.log("close refused");
                     event.consume();
                 });
                 tabs->getTabs().add(keep);
                 auto fixed = std::make_shared<Tab>("Not closable", box("closable false", paint::Color::HONEYDEW, 300, 120));
                 fixed->setClosable(false);
                 tabs->getTabs().add(fixed);
                 tabs->setTabClosingPolicy(TabPane::TabClosingPolicy::ALL_TABS);
                 tabs->setTabDragPolicy(TabPane::TabDragPolicy::REORDER);
                 tabs->setPrefHeight(190);
                 TabPane* raw = tabs.get();
                 auto sides = row({});
                 for (const auto& [name, side] : {std::pair{"TOP", geometry::Side::TOP}, std::pair{"BOTTOM", geometry::Side::BOTTOM}, std::pair{"LEFT", geometry::Side::LEFT}, std::pair{"RIGHT", geometry::Side::RIGHT}})
                     sides->getChildren().add(button(name, [raw, side] { raw->setSide(side); }));
                 return std::make_shared<layout::VBox>(10, tabs, group("side", {sides}),
                                                       row({button("select the last", [raw] { raw->getSelectionModel()->selectLast(); }),
                                                            button("add a tab", [raw] { raw->getTabs().add(std::make_shared<Tab>(std::format("New {}", raw->getTabs().size() + 1))); })}));
             })

CNAUI_SAMPLE("javafx.scene.control", "TitledPane",
             "A titled pane opens and closes its content with an animation when its title is clicked; an Accordion keeps at most one of its "
             "panes open.",
             [](samples::Context& context) -> NodePtr {
                 auto alone = std::make_shared<TitledPane>("A titled pane", box("its content", paint::Color::LAVENDER, 260, 80));
                 alone->expandedProperty().addListener([&context](const auto&, bool, bool now) { context.log(std::format("expanded {}", now)); });
                 auto still = std::make_shared<TitledPane>("Not collapsible", std::make_shared<Label>("collapsible false"));
                 still->setCollapsible(false);
                 auto plain = std::make_shared<TitledPane>("Not animated", std::make_shared<Label>("animated false"));
                 plain->setAnimated(false);
                 auto accordion = std::make_shared<Accordion>(std::make_shared<TitledPane>("First", box("first", paint::Color::LIGHTYELLOW, 260, 70)),
                                                              std::make_shared<TitledPane>("Second", box("second", paint::Color::LIGHTCYAN, 260, 70)),
                                                              std::make_shared<TitledPane>("Third", box("third", paint::Color::LIGHTPINK, 260, 70)));
                 accordion->expandedPaneProperty().addListener([&context](const auto&, const auto&, const auto& now) { context.log(now ? "expandedPane: " + now->getText() : std::string("expandedPane: none")); });
                 return row({std::make_shared<layout::VBox>(10, alone, still, plain), group("Accordion", {accordion})}, 30);
             })

CNAUI_SAMPLE("javafx.scene.control", "SplitPane",
             "A split pane divides its room between its items with dividers that can be dragged; an item can keep its size when the pane grows, "
             "and the orientation can be vertical.",
             [](samples::Context& context) -> NodePtr {
                 auto split = std::make_shared<SplitPane>(box("left", paint::Color::LIGHTSALMON, 80), box("middle", paint::Color::LIGHTGREEN, 80), box("right", paint::Color::LIGHTBLUE, 80));
                 split->setDividerPositions(0.25, 0.7);
                 split->setPrefSize(600, 120);
                 split->getDividers().get(0)->positionProperty().addListener([&context](const auto&, double, double now) { context.log(std::format("first divider at {:.2f}", now)); });
                 auto vertical = std::make_shared<SplitPane>(box("top", paint::Color::WHEAT), box("bottom", paint::Color::THISTLE));
                 vertical->setOrientation(geometry::Orientation::VERTICAL);
                 vertical->setPrefSize(300, 180);
                 SplitPane::setResizableWithParent(*vertical->getItems().get(0), false);
                 return std::make_shared<layout::VBox>(12, split, row({button("setDividerPositions(0.5, 0.75)", [raw = split.get()] { raw->setDividerPositions(0.5, 0.75); })}),
                                                       group("vertical; the top keeps its size", {vertical}));
             })

CNAUI_SAMPLE("javafx.scene.control", "ScrollPane",
             "A scroll pane shows a part of a larger content and scrolls it with bars, the wheel or, if pannable, by dragging; hvalue and vvalue "
             "say where it is, the bar policies when the bars show.",
             [](samples::Context& context) -> NodePtr {
                 auto grid = std::make_shared<layout::GridPane>();
                 for (int r = 0; r < 20; ++r)
                     for (int c = 0; c < 12; ++c)
                         grid->add(box(std::format("{},{}", r, c), paint::Color::hsb((r * 12 + c) * 3.0, 0.3, 1.0), 70, 40), c, r);
                 auto scroll = std::make_shared<ScrollPane>(grid);
                 scroll->setPrefSize(500, 240);
                 scroll->setPannable(true);
                 scroll->vvalueProperty().addListener([&context](const auto&, double, double now) { context.log(std::format("vvalue {:.2f}", now)); });
                 ScrollPane* raw = scroll.get();
                 return std::make_shared<layout::VBox>(10, scroll,
                                                       row({button("to the end", [raw] { raw->setVvalue(raw->getVmax()); raw->setHvalue(raw->getHmax()); }),
                                                            button("to the start", [raw] { raw->setVvalue(0); raw->setHvalue(0); }),
                                                            button("bars ALWAYS", [raw] { raw->setHbarPolicy(ScrollPane::ScrollBarPolicy::ALWAYS); raw->setVbarPolicy(ScrollPane::ScrollBarPolicy::ALWAYS); }),
                                                            button("bars NEVER", [raw] { raw->setHbarPolicy(ScrollPane::ScrollBarPolicy::NEVER); raw->setVbarPolicy(ScrollPane::ScrollBarPolicy::NEVER); })}));
             })

CNAUI_SAMPLE("javafx.scene.control", "Pagination",
             "Pagination shows one page at a time, made by its page factory, with buttons for the pages around the current one; as bullets with "
             "the bullet style class.",
             [](samples::Context& context) -> NodePtr {
                 auto pages = std::make_shared<Pagination>(12, 0);
                 pages->setMaxPageIndicatorCount(5);
                 pages->setPageFactory([](int index) -> NodePtr { return box(std::format("Page {}", index + 1), paint::Color::hsb(index * 30.0, 0.25, 1.0), 300, 120); });
                 pages->currentPageIndexProperty().addListener([&context](const auto&, int, int now) { context.log(std::format("currentPageIndex {}", now)); });
                 pages->setPrefHeight(200);
                 auto bullets = std::make_shared<Pagination>(5, 2);
                 bullets->getStyleClass().add(Pagination::STYLE_CLASS_BULLET);
                 bullets->setPageFactory([](int index) -> NodePtr { return std::make_shared<Label>(std::format("Bullet page {}", index + 1)); });
                 bullets->setPrefHeight(110);
                 return std::make_shared<layout::VBox>(12, pages, group("bullets", {bullets}));
             })

CNAUI_SAMPLE("javafx.scene.control", "ToolBar",
             "A tool bar lays its items out in a row (or a column) and puts those that do not fit in a menu behind a button. A ButtonBar orders "
             "its buttons by their ButtonData as the platform does; a Separator draws a line across or along.",
             [](samples::Context& context) -> NodePtr {
                 auto bar = std::make_shared<ToolBar>();
                 for (const char* name : {"New", "Open", "Save", "Cut", "Copy", "Paste", "Undo", "Redo", "Find", "Replace", "Print"})
                 {
                     bar->getItems().add(button(name, [&context, name] { context.log(std::string(name) + ": onAction"); }));
                     if (std::string_view(name) == "Save" || std::string_view(name) == "Paste")
                         bar->getItems().add(std::make_shared<Separator>(geometry::Orientation::VERTICAL));
                 }
                 bar->setPrefWidth(420);
                 bar->setMaxWidth(420);
                 auto vertical = std::make_shared<ToolBar>(std::make_shared<ToggleButton>("B"), std::make_shared<ToggleButton>("I"), std::make_shared<ToggleButton>("U"));
                 vertical->setOrientation(geometry::Orientation::VERTICAL);
                 auto buttons = std::make_shared<ButtonBar>();
                 const auto add = [&](const char* text, ButtonBar::ButtonData data) {
                     auto made = button(text, [&context, text] { context.log(std::string(text) + " pressed"); });
                     ButtonBar::setButtonData(made, data);
                     buttons->getButtons().add(made);
                 };
                 add("Help", ButtonBar::ButtonData::Value::HELP);
                 add("Cancel", ButtonBar::ButtonData::Value::CANCEL_CLOSE);
                 add("OK", ButtonBar::ButtonData::Value::OK_DONE);
                 add("Apply", ButtonBar::ButtonData::Value::APPLY);
                 ButtonBar* raw = buttons.get();
                 return std::make_shared<layout::VBox>(14, group("ToolBar, too narrow for its items", {bar}), group("vertical", {vertical}),
                                                       group("ButtonBar", {buttons, row({button("Windows order", [raw] { raw->setButtonOrder(ButtonBar::BUTTON_ORDER_WINDOWS); }),
                                                                                         button("macOS order", [raw] { raw->setButtonOrder(ButtonBar::BUTTON_ORDER_MAC_OS); }),
                                                                                         button("Linux order", [raw] { raw->setButtonOrder(ButtonBar::BUTTON_ORDER_LINUX); })})}),
                                                       group("Separator", {std::make_shared<Separator>()}));
             })

CNAUI_SAMPLE("javafx.scene.control", "Alert",
             "Dialogs: alerts of each type with their buttons, a dialog that asks for a text, one that offers choices, and a dialog of its own "
             "with a result converter. Their results arrive when they are hidden.",
             [](samples::Context& context) -> NodePtr {
                 const auto alert = [&context](Alert::AlertType type, const char* name) {
                     return button(name, [&context, type, name] {
                         auto made = std::make_shared<Alert>(type, std::string("An alert of the type ") + name + ".");
                         made->initOwner(&context.stage());
                         made->setOnHidden([&context, raw = made.get(), name](auto&) {
                             const auto& result = raw->getResult();
                             context.log(std::string(name) + ": " + (result ? result->getText() : std::string("no result")));
                         });
                         made->show();
                     });
                 };
                 auto text = button("TextInputDialog", [&context] {
                     auto made = std::make_shared<TextInputDialog>("a default");
                     made->setHeaderText("What is your name?");
                     made->initOwner(&context.stage());
                     made->setOnHidden([&context, raw = made.get()](auto&) { context.log(raw->getResult() ? "text: " + *raw->getResult() : std::string("text: cancelled")); });
                     made->show();
                 });
                 auto choice = button("ChoiceDialog", [&context] {
                     auto made = std::make_shared<ChoiceDialog<std::string>>("Green", "Red", "Green", "Blue");
                     made->setHeaderText("Pick a color");
                     made->initOwner(&context.stage());
                     made->setOnHidden([&context, raw = made.get()](auto&) { context.log(raw->getResult() ? "choice: " + *raw->getResult() : std::string("choice: cancelled")); });
                     made->show();
                 });
                 auto custom = button("Dialog<int> with a converter", [&context] {
                     auto made = std::make_shared<Dialog<int>>();
                     made->setTitle("A dialog of its own");
                     made->setHeaderText("Yes counts 1, No counts 0");
                     made->getDialogPane()->getButtonTypes().addAll(ButtonType::YES, ButtonType::NO);
                     made->setResultConverter([](const std::optional<ButtonType>& pressed) -> std::optional<int> {
                         if (!pressed)
                             return std::nullopt;
                         return *pressed == ButtonType::YES ? 1 : 0;
                     });
                     made->initOwner(&context.stage());
                     made->setOnHidden([&context, raw = made.get()](auto&) { context.log(raw->getResult() ? std::format("result {}", *raw->getResult()) : std::string("no result")); });
                     made->show();
                 });
                 return std::make_shared<layout::VBox>(12, group("Alert", {row({alert(Alert::AlertType::INFORMATION, "INFORMATION"), alert(Alert::AlertType::WARNING, "WARNING"),
                                                                                alert(Alert::AlertType::CONFIRMATION, "CONFIRMATION"), alert(Alert::AlertType::ERROR, "ERROR"),
                                                                                alert(Alert::AlertType::NONE, "NONE")})}),
                                                       group("asking", {row({text, choice, custom})}));
             })
