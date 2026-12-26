// SPDX-License-Identifier: MIT
// javafx.scene.control: choosing from items (ChoiceBox, ComboBox, ColorPicker, DatePicker) and menus (MenuBar, Menu and its
// items, MenuButton, SplitMenuButton, ContextMenu).
#include <format>

#include <CNAUI/collections/FXCollections.hpp>
#include <CNAUI/scene/control/ChoiceBox.hpp>
#include <CNAUI/scene/control/ColorPicker.hpp>
#include <CNAUI/scene/control/ComboBox.hpp>
#include <CNAUI/scene/control/ContextMenu.hpp>
#include <CNAUI/scene/control/DatePicker.hpp>
#include <CNAUI/scene/control/MenuBar.hpp>
#include <CNAUI/scene/control/MenuButton.hpp>
#include <CNAUI/scene/control/MenuItem.hpp>
#include <CNAUI/scene/control/Slider.hpp>
#include <CNAUI/scene/control/ToggleGroup.hpp>
#include <CNAUI/scene/paint/Color.hpp>
#include <CNAUI/scene/shape/Rectangle.hpp>

#include "Parts.hpp"
#include "Sample.hpp"

using namespace cnaui;
using namespace cnaui::scene;
using namespace cnaui::scene::control;
using collections::FXCollections;
using samples::button;
using samples::group;
using samples::row;

namespace
{
    std::shared_ptr<MenuItem> item(samples::Context& context, const std::string& text, const std::string& accelerator = {})
    {
        auto made = std::make_shared<MenuItem>(text);
        if (!accelerator.empty())
            made->setAccelerator(input::KeyCombination::valueOf(accelerator));
        made->setOnAction([&context, text] { context.log(text + ": onAction"); });
        return made;
    }
}

CNAUI_SAMPLE("javafx.scene.control", "ChoiceBox",
             "A choice box shows the chosen item and opens a menu of all items; the selection model and the value follow each other.",
             [](samples::Context& context) -> NodePtr {
                 auto box = std::make_shared<ChoiceBox<std::string>>(FXCollections::observableArrayList<std::string>("Apple", "Banana", "Cherry", "Damson"));
                 box->getSelectionModel()->select(1);
                 box->valueProperty().addListener([&context](const auto&, const std::string&, const std::string& now) { context.log("value: " + now); });
                 box->showingProperty().addListener([&context](const auto&, bool, bool now) { context.log(std::format("showing {}", now)); });
                 return std::make_shared<layout::VBox>(10, box, row({button("select(3)", [box] { box->getSelectionModel()->select(3); }),
                                                                     button("setValue(\"Apple\")", [box] { box->setValue("Apple"); }), button("show()", [box] { box->show(); })}));
             })

CNAUI_SAMPLE("javafx.scene.control", "ComboBox",
             "A combo box opens a list of items under it, at most visibleRowCount rows high; an editable one also takes typed text as its value. "
             "With no items its list shows a placeholder.",
             [](samples::Context& context) -> NodePtr {
                 auto items = FXCollections::observableArrayList<std::string>();
                 for (int i = 1; i <= 20; ++i)
                     items->add(std::format("Item {}", i));
                 auto plain = std::make_shared<ComboBox<std::string>>(items);
                 plain->setPromptText("choose an item");
                 plain->setVisibleRowCount(6);
                 plain->valueProperty().addListener([&context](const auto&, const std::string&, const std::string& now) { context.log("value: " + now); });
                 auto editable = std::make_shared<ComboBox<std::string>>(FXCollections::observableArrayList<std::string>("Red", "Green", "Blue"));
                 editable->setEditable(true);
                 editable->setPromptText("type or choose");
                 editable->valueProperty().addListener([&context](const auto&, const std::string&, const std::string& now) { context.log("editable value: " + now); });
                 auto empty = std::make_shared<ComboBox<std::string>>();
                 empty->setPlaceholder(std::make_shared<Label>("nothing to choose"));
                 empty->setPromptText("no items");
                 return std::make_shared<layout::VBox>(12, group("20 items, 6 rows visible", {plain}), group("editable", {editable}), group("placeholder", {empty}));
             })

CNAUI_SAMPLE("javafx.scene.control", "ColorPicker",
             "A color picker shows its color and opens a palette, from which a custom color can also be made.",
             [](samples::Context& context) -> NodePtr {
                 auto picker = std::make_shared<ColorPicker>(paint::Color::CORNFLOWERBLUE);
                 auto sample = std::make_shared<shape::Rectangle>(160, 60);
                 sample->fillProperty().bind(picker->valueProperty().map([](const paint::Color& color) { return paint::Paint(color); }));
                 picker->valueProperty().addListener([&context](const auto&, const paint::Color&, const paint::Color& now) { context.log("value: " + now.toString()); });
                 picker->getCustomColors().add(paint::Color::web("#7a3b9f"));
                 return std::make_shared<layout::VBox>(10, picker, sample);
             })

CNAUI_SAMPLE("javafx.scene.control", "DatePicker",
             "A date picker takes a date typed in or chosen in a calendar month, with the numbers of the weeks if asked for.",
             [](samples::Context& context) -> NodePtr {
                 using namespace std::chrono;
                 auto picker = std::make_shared<DatePicker>(year(2026) / December / day(26));
                 picker->valueProperty().addListener([&context](const auto&, const DatePicker::LocalDate&, const DatePicker::LocalDate& now) {
                     context.log(now.ok() ? std::format("value: {:%Y-%m-%d}", sys_days(now)) : std::string("value: none"));
                 });
                 auto weeks = std::make_shared<DatePicker>();
                 weeks->setShowWeekNumbers(true);
                 weeks->setPromptText("with week numbers");
                 return std::make_shared<layout::VBox>(12, picker, weeks);
             })

CNAUI_SAMPLE("javafx.scene.control", "MenuBar",
             "A menu bar with menus of every kind of item: plain items with accelerators, check items, radio items in a group, a submenu, a "
             "separator, a custom item holding a slider, and a disabled item. Alt and the underlined letter open a menu.",
             [](samples::Context& context) -> NodePtr {
                 auto check = std::make_shared<CheckMenuItem>("Show grid");
                 check->selectedProperty().addListener([&context](const auto&, bool, bool now) { context.log(std::format("Show grid: selected {}", now)); });
                 auto sizes = std::make_shared<ToggleGroup>();
                 auto small = std::make_shared<RadioMenuItem>("Small"), large = std::make_shared<RadioMenuItem>("Large");
                 small->setToggleGroup(sizes);
                 large->setToggleGroup(sizes);
                 small->setSelected(true);
                 sizes->selectedToggleProperty().addListener([&context, small](const auto&, Toggle*, Toggle* now) { context.log(now == small.get() ? "size: Small" : "size: Large"); });
                 auto slider = std::make_shared<Slider>(0, 100, 50);
                 slider->valueProperty().addListener([&context](const auto&, double, double now) { context.log(std::format("zoom {:.0f}", now)); });
                 auto custom = std::make_shared<CustomMenuItem>(slider, false);
                 auto disabled = item(context, "Disabled");
                 disabled->setDisable(true);
                 auto recent = std::make_shared<Menu>("Recent", nullptr, item(context, "first.txt"), item(context, "second.txt"));
                 auto file = std::make_shared<Menu>("_File", nullptr, item(context, "New", "Shortcut+N"), item(context, "Open…", "Shortcut+O"), recent, std::make_shared<SeparatorMenuItem>(),
                                                    disabled, item(context, "Quit", "Shortcut+Q"));
                 auto view = std::make_shared<Menu>("_View", nullptr, check, std::make_shared<SeparatorMenuItem>(), small, large, std::make_shared<SeparatorMenuItem>(), custom);
                 view->setOnShowing([&context](auto&) { context.log("View: onShowing"); });
                 view->setOnHidden([&context](auto&) { context.log("View: onHidden"); });
                 auto bar = std::make_shared<MenuBar>(file, view);
                 auto root = std::make_shared<layout::VBox>(10, bar, std::make_shared<Label>("Ctrl+N, Ctrl+O and Ctrl+Q fire their items while this page is shown."));
                 samples::keep(*root, sizes);
                 return root;
             })

CNAUI_SAMPLE("javafx.scene.control", "MenuButton",
             "A menu button opens its menu on a click, on the side given by popupSide; a split menu button fires its own action from its left "
             "part and opens the menu from its arrow. A context menu opens on the secondary button over a control.",
             [](samples::Context& context) -> NodePtr {
                 auto menu = std::make_shared<MenuButton>("Menu button", nullptr, item(context, "One"), item(context, "Two"));
                 auto above = std::make_shared<MenuButton>("Opens above", nullptr, item(context, "Up here"));
                 above->setPopupSide(geometry::Side::TOP);
                 auto split = std::make_shared<SplitMenuButton>(item(context, "Save as…"), item(context, "Save all"));
                 split->setText("Save");
                 split->setOnAction([&context] { context.log("Save: onAction of the split menu button"); });
                 auto target = std::make_shared<Label>("Click here with the secondary button");
                 target->setStyle("-fx-border-color: #999999; -fx-padding: 12;");
                 auto contextMenu = std::make_shared<ContextMenu>(item(context, "Cut"), item(context, "Copy"), item(context, "Paste"));
                 contextMenu->setOnShowing([&context](auto&) { context.log("context menu: onShowing"); });
                 target->setContextMenu(contextMenu);
                 return std::make_shared<layout::VBox>(16, row({menu, split}), above, target);
             })
