// SPDX-License-Identifier: MIT
// javafx.scene.control.skin: every control given a new instance of its public skin, as a program of JavaFX may do.
#include <format>

#include <CNAUI/collections/FXCollections.hpp>
#include <CNAUI/scene/layout/FlowPane.hpp>
#include <CNAUI/scene/control/skin/AccordionSkin.hpp>
#include <CNAUI/scene/control/skin/ButtonBarSkin.hpp>
#include <CNAUI/scene/control/skin/ButtonSkin.hpp>
#include <CNAUI/scene/control/skin/CellSkinBase.hpp>
#include <CNAUI/scene/control/skin/CheckBoxSkin.hpp>
#include <CNAUI/scene/control/skin/ChoiceBoxSkin.hpp>
#include <CNAUI/scene/control/skin/ColorPickerSkin.hpp>
#include <CNAUI/scene/control/skin/ComboBoxListViewSkin.hpp>
#include <CNAUI/scene/control/skin/ComboBoxPopupControl.hpp>
#include <CNAUI/scene/control/skin/ContextMenuSkin.hpp>
#include <CNAUI/scene/control/skin/DateCellSkin.hpp>
#include <CNAUI/scene/control/skin/DatePickerSkin.hpp>
#include <CNAUI/scene/control/skin/HyperlinkSkin.hpp>
#include <CNAUI/scene/control/skin/LabelSkin.hpp>
#include <CNAUI/scene/control/skin/LabeledSkin.hpp>
#include <CNAUI/scene/control/skin/LabeledSkinBase.hpp>
#include <CNAUI/scene/control/skin/ListCellSkin.hpp>
#include <CNAUI/scene/control/skin/ListViewSkin.hpp>
#include <CNAUI/scene/control/skin/MenuBarSkin.hpp>
#include <CNAUI/scene/control/skin/MenuButtonSkin.hpp>
#include <CNAUI/scene/control/skin/PaginationSkin.hpp>
#include <CNAUI/scene/control/skin/ProgressBarSkin.hpp>
#include <CNAUI/scene/control/skin/ProgressIndicatorSkin.hpp>
#include <CNAUI/scene/control/skin/RadioButtonSkin.hpp>
#include <CNAUI/scene/control/skin/ScrollBarSkin.hpp>
#include <CNAUI/scene/control/skin/ScrollPaneSkin.hpp>
#include <CNAUI/scene/control/skin/SeparatorSkin.hpp>
#include <CNAUI/scene/control/skin/SliderSkin.hpp>
#include <CNAUI/scene/control/skin/SpinnerSkin.hpp>
#include <CNAUI/scene/control/skin/SplitMenuButtonSkin.hpp>
#include <CNAUI/scene/control/skin/SplitPaneSkin.hpp>
#include <CNAUI/scene/control/skin/TabPaneSkin.hpp>
#include <CNAUI/scene/control/skin/TableCellSkin.hpp>
#include <CNAUI/scene/control/skin/TableRowSkin.hpp>
#include <CNAUI/scene/control/skin/TableViewSkin.hpp>
#include <CNAUI/scene/control/skin/TextAreaSkin.hpp>
#include <CNAUI/scene/control/skin/TextFieldSkin.hpp>
#include <CNAUI/scene/control/skin/TitledPaneSkin.hpp>
#include <CNAUI/scene/control/skin/ToggleButtonSkin.hpp>
#include <CNAUI/scene/control/skin/ToolBarSkin.hpp>
#include <CNAUI/scene/control/skin/TooltipSkin.hpp>
#include <CNAUI/scene/control/skin/TreeCellSkin.hpp>
#include <CNAUI/scene/control/skin/TreeTableCellSkin.hpp>
#include <CNAUI/scene/control/skin/TreeTableRowSkin.hpp>
#include <CNAUI/scene/control/skin/TreeTableViewSkin.hpp>
#include <CNAUI/scene/control/skin/TreeViewSkin.hpp>
#include <CNAUI/scene/control/skin/VirtualFlow.hpp>

#include "Parts.hpp"
#include "Sample.hpp"

using namespace cnaui;
using namespace cnaui::scene;
using namespace cnaui::scene::control;
using collections::FXCollections;

// A preprocessor directive cannot stand inside the arguments of CNAUI_SAMPLE.
#define CNAUI_SKIN(control, Skin) set(control, #Skin, std::type_identity<skin::Skin>())

CNAUI_SAMPLE("javafx.scene.control.skin", "Skins",
             "Every control with a public skin, each given a new instance of it, as setSkin(new ButtonSkin(button)) does in JavaFX: the controls "
             "below draw with the skins made here, and the log names each one that was set.",
             [](samples::Context& context) -> NodePtr {
                 auto pane = std::make_shared<layout::FlowPane>(10, 10);
                 int count = 0;
                 const auto set = [&]<typename C, typename S>(std::shared_ptr<C> control, const char* skin, std::type_identity<S>) {
                     control->setSkin(std::make_shared<S>(*control));
                     pane->getChildren().add(control);
                     context.log(std::string("set ") + skin);
                     ++count;
                 };
                 CNAUI_SKIN(std::make_shared<Button>("Button"), ButtonSkin);
                 CNAUI_SKIN(std::make_shared<ToggleButton>("ToggleButton"), ToggleButtonSkin);
                 CNAUI_SKIN(std::make_shared<CheckBox>("CheckBox"), CheckBoxSkin);
                 CNAUI_SKIN(std::make_shared<RadioButton>("RadioButton"), RadioButtonSkin);
                 CNAUI_SKIN(std::make_shared<Hyperlink>("Hyperlink"), HyperlinkSkin);
                 CNAUI_SKIN(std::make_shared<Label>("Label"), LabelSkin);
                 CNAUI_SKIN(std::make_shared<MenuButton>("MenuButton", nullptr, std::make_shared<MenuItem>("item")), MenuButtonSkin);
                 CNAUI_SKIN(std::make_shared<SplitMenuButton>(std::make_shared<MenuItem>("item")), SplitMenuButtonSkin);
                 CNAUI_SKIN(std::make_shared<ColorPicker>(paint::Color::TEAL), ColorPickerSkin);
                 CNAUI_SKIN(std::make_shared<DatePicker>(), DatePickerSkin);
                 CNAUI_SKIN(std::make_shared<ProgressBar>(0.6), ProgressBarSkin);
                 CNAUI_SKIN(std::make_shared<ProgressIndicator>(0.6), ProgressIndicatorSkin);
                 CNAUI_SKIN(std::make_shared<Slider>(0, 10, 4), SliderSkin);
                 CNAUI_SKIN(std::make_shared<ScrollBar>(), ScrollBarSkin);
                 CNAUI_SKIN(std::make_shared<Separator>(geometry::Orientation::VERTICAL), SeparatorSkin);
                 CNAUI_SKIN(std::make_shared<TextField>("TextField"), TextFieldSkin);
                 auto area = std::make_shared<TextArea>("TextArea");
                 area->setPrefSize(140, 60);
                 CNAUI_SKIN(area, TextAreaSkin);
                 auto titled = std::make_shared<TitledPane>("TitledPane", std::make_shared<Label>("content"));
                 CNAUI_SKIN(titled, TitledPaneSkin);
                 CNAUI_SKIN(std::make_shared<Accordion>(std::make_shared<TitledPane>("Accordion", std::make_shared<Label>("content"))), AccordionSkin);
                 auto tabs = std::make_shared<TabPane>(std::make_shared<Tab>("TabPane", std::make_shared<Label>("content")));
                 tabs->setPrefSize(160, 80);
                 CNAUI_SKIN(tabs, TabPaneSkin);
                 auto split = std::make_shared<SplitPane>(std::make_shared<Label>("Split"), std::make_shared<Label>("Pane"));
                 split->setPrefSize(160, 50);
                 CNAUI_SKIN(split, SplitPaneSkin);
                 auto scroll = std::make_shared<ScrollPane>(std::make_shared<Label>("A ScrollPane with a long content that scrolls"));
                 scroll->setPrefSize(160, 50);
                 CNAUI_SKIN(scroll, ScrollPaneSkin);
                 auto pages = std::make_shared<Pagination>(5, 0);
                 pages->setPrefSize(220, 90);
                 CNAUI_SKIN(pages, PaginationSkin);
                 CNAUI_SKIN(std::make_shared<ToolBar>(std::make_shared<Button>("Tool"), std::make_shared<Button>("Bar")), ToolBarSkin);
                 auto bar = std::make_shared<ButtonBar>();
                 bar->getButtons().addAll(std::make_shared<Button>("OK"), std::make_shared<Button>("Cancel"));
                 CNAUI_SKIN(bar, ButtonBarSkin);
                 CNAUI_SKIN(std::make_shared<MenuBar>(std::make_shared<Menu>("MenuBar", nullptr, std::make_shared<MenuItem>("item"))), MenuBarSkin);
                 auto list = std::make_shared<ListView<std::string>>(FXCollections::observableArrayList<std::string>("ListView", "with", "items"));
                 list->setPrefSize(120, 80);
                 set(list, "ListViewSkin", std::type_identity<skin::ListViewSkin<std::string>>());
                 auto tree = std::make_shared<TreeView<std::string>>(std::make_shared<TreeItem<std::string>>("TreeView"));
                 tree->setPrefSize(120, 80);
                 set(tree, "TreeViewSkin", std::type_identity<skin::TreeViewSkin<std::string>>());
                 auto table = std::make_shared<TableView<std::string>>(FXCollections::observableArrayList<std::string>("a", "b"));
                 table->setPrefSize(140, 80);
                 set(table, "TableViewSkin", std::type_identity<skin::TableViewSkin<std::string>>());
                 auto treeTable = std::make_shared<TreeTableView<std::string>>(std::make_shared<TreeItem<std::string>>("root"));
                 treeTable->setPrefSize(140, 80);
                 set(treeTable, "TreeTableViewSkin", std::type_identity<skin::TreeTableViewSkin<std::string>>());
                 set(std::make_shared<ChoiceBox<std::string>>(FXCollections::observableArrayList<std::string>("ChoiceBox", "two")), "ChoiceBoxSkin",
                     std::type_identity<skin::ChoiceBoxSkin<std::string>>());
                 auto combo = std::make_shared<ComboBox<std::string>>(FXCollections::observableArrayList<std::string>("ComboBox", "two"));
                 combo->setValue("ComboBox");
                 set(combo, "ComboBoxListViewSkin", std::type_identity<skin::ComboBoxListViewSkin<std::string>>());
                 set(std::make_shared<Spinner<int>>(0, 9, 3), "SpinnerSkin", std::type_identity<skin::SpinnerSkin<int>>());
                 context.log(std::format("{} skins set", count));
                 return pane;
             })

#undef CNAUI_SKIN
