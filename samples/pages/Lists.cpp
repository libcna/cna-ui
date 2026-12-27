// SPDX-License-Identifier: MIT
// javafx.scene.control: lists, trees and tables, with selection, editing in cells, check boxes, sorting and nested columns.
#include <format>
#include <map>

#include <CNAUI/beans/property/Properties.hpp>
#include <CNAUI/collections/FXCollections.hpp>
#include <CNAUI/scene/control/CheckBoxTreeItem.hpp>
#include <CNAUI/scene/control/ListView.hpp>
#include <CNAUI/scene/control/SelectionMode.hpp>
#include <CNAUI/scene/control/TableColumn.hpp>
#include <CNAUI/scene/control/TableView.hpp>
#include <CNAUI/scene/control/TreeItem.hpp>
#include <CNAUI/scene/control/TreeTableColumn.hpp>
#include <CNAUI/scene/control/TreeTableView.hpp>
#include <CNAUI/scene/control/TreeView.hpp>
#include <CNAUI/scene/control/cell/CheckBoxListCell.hpp>
#include <CNAUI/scene/control/cell/CheckBoxTableCell.hpp>
#include <CNAUI/scene/control/cell/ChoiceBoxTableCell.hpp>
#include <CNAUI/scene/control/cell/CheckBoxTreeCell.hpp>
#include <CNAUI/scene/control/cell/ComboBoxTableCell.hpp>
#include <CNAUI/scene/control/cell/ProgressBarTableCell.hpp>
#include <CNAUI/scene/control/cell/TextFieldListCell.hpp>
#include <CNAUI/scene/control/cell/TextFieldTableCell.hpp>
#include <CNAUI/scene/control/cell/TextFieldTreeCell.hpp>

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
    std::string joined(const collections::ObservableList<std::string>& items)
    {
        std::string text;
        for (const auto& item : items)
            text += (text.empty() ? "" : ", ") + item;
        return text;
    }
}

CNAUI_SAMPLE("javafx.scene.control", "ListView",
             "A list of items: one or many selected (Shift and Ctrl with the mouse or the keys), edited in a text field after a double click, "
             "with a check box in each cell, laid out across, and a placeholder while it is empty.",
             [](samples::Context& context) -> NodePtr {
                 auto fruits = FXCollections::observableArrayList<std::string>("Apple", "Banana", "Cherry", "Damson", "Elderberry", "Fig", "Grape", "Huckleberry");
                 auto multiple = std::make_shared<ListView<std::string>>(fruits);
                 multiple->getSelectionModel()->setSelectionMode(SelectionMode::MULTIPLE);
                 multiple->getSelectionModel()->getSelectedItems().addListener([&context, raw = multiple.get()](collections::ObservableList<std::string>::Change&) {
                     context.log("selected: " + joined(raw->getSelectionModel()->getSelectedItems()));
                 });
                 multiple->setPrefSize(160, 180);
                 auto editable = std::make_shared<ListView<std::string>>(FXCollections::observableArrayList<std::string>("double-click", "to edit", "a cell"));
                 editable->setEditable(true);
                 editable->setCellFactory(cell::TextFieldListCell<std::string>::forListView());
                 editable->setOnEditCommit([&context, raw = editable.get()](auto& event) {
                     context.log(std::format("onEditCommit at {}: '{}'", event.getIndex(), event.getNewValue()));
                     raw->getItems().set(event.getIndex(), event.getNewValue());
                 });
                 editable->setPrefSize(160, 180);
                 struct State
                 {
                     std::map<std::string, std::shared_ptr<beans::property::SimpleBooleanProperty>> done;
                 };
                 auto state = std::make_shared<State>();
                 auto tasks = FXCollections::observableArrayList<std::string>("Write", "Test", "Ship");
                 for (const auto& task : *tasks)
                 {
                     auto property = std::make_shared<beans::property::SimpleBooleanProperty>(task == "Write");
                     property->addListener([&context, task](const auto&, bool, bool now) { context.log(std::format("{} done: {}", task, now)); });
                     state->done[task] = property;
                 }
                 auto checks = std::make_shared<ListView<std::string>>(tasks);
                 checks->setCellFactory(cell::CheckBoxListCell<std::string>::forListView([state](const std::string& item) { return state->done.at(item); }));
                 checks->setPrefSize(160, 180);
                 auto across = std::make_shared<ListView<std::string>>(FXCollections::observableArrayList<std::string>("one", "two", "three", "four", "five", "six", "seven"));
                 across->setOrientation(geometry::Orientation::HORIZONTAL);
                 across->setPrefSize(400, 50);
                 auto empty = std::make_shared<ListView<std::string>>();
                 empty->setPlaceholder(std::make_shared<Label>("No items"));
                 empty->setPrefSize(160, 80);
                 auto root = std::make_shared<layout::VBox>(14, row({group("MULTIPLE selection", {multiple}), group("editable", {editable}), group("check boxes", {checks})}, 16),
                                                            group("horizontal", {across}), group("placeholder", {empty, row({button("add an item", [empty] { empty->getItems().add("an item"); }),
                                                                                                                             button("scrollTo(7) in the first list", [multiple] { multiple->scrollTo(7); })})}));
                 samples::keep(*root, state);
                 return root;
             })

CNAUI_SAMPLE("javafx.scene.control", "TreeView",
             "A tree of items that open and close, edited in a text field, and a tree of check boxes in which a parent is checked, unchecked or "
             "undefined by its children.",
             [](samples::Context& context) -> NodePtr {
                 auto item = [](const std::string& name) { return std::make_shared<TreeItem<std::string>>(name); };
                 auto root = item("Animals"), birds = item("Birds"), fish = item("Fish");
                 birds->getChildren().addAll(item("Robin"), item("Sparrow"), item("Owl"));
                 fish->getChildren().addAll(item("Carp"), item("Trout"));
                 root->getChildren().addAll(birds, fish, item("Cat"));
                 root->setExpanded(true);
                 birds->setExpanded(true);
                 birds->expandedProperty().addListener([&context](const auto&, bool, bool now) { context.log(std::format("Birds expanded: {}", now)); });
                 auto tree = std::make_shared<TreeView<std::string>>(root);
                 tree->setEditable(true);
                 tree->setCellFactory(cell::TextFieldTreeCell<std::string>::forTreeView());
                 tree->getSelectionModel()->selectedItemProperty().addListener([&context](const auto&, const auto&, const auto& now) {
                     if (now)
                         context.log("selected: " + now->getValue());
                 });
                 tree->setPrefSize(220, 240);
                 auto check = [](const std::string& name) { return std::make_shared<CheckBoxTreeItem<std::string>>(name); };
                 auto all = check("All tasks"), home = check("Home"), work = check("Work");
                 home->getChildren().addAll(check("Dishes"), check("Laundry"));
                 work->getChildren().addAll(check("Report"), check("Meeting"), check("Email"));
                 all->getChildren().addAll(home, work);
                 all->setExpanded(true);
                 home->setExpanded(true);
                 work->setExpanded(true);
                 all->selectedProperty().addListener([&context](const auto&, bool, bool now) { context.log(std::format("All tasks selected: {}", now)); });
                 all->indeterminateProperty().addListener([&context](const auto&, bool, bool now) { context.log(std::format("All tasks indeterminate: {}", now)); });
                 auto checks = std::make_shared<TreeView<std::string>>(all);
                 checks->setCellFactory(cell::CheckBoxTreeCell<std::string>::forTreeView());
                 checks->setPrefSize(220, 240);
                 return row({group("editable, open and close", {tree, row({button("collapse Birds", [birds] { birds->setExpanded(false); }),
                                                                            button("add to Fish", [fish] { fish->getChildren().add(std::make_shared<TreeItem<std::string>>("Pike")); })})}),
                             group("CheckBoxTreeItem", {checks})},
                            20);
             })

namespace
{
    struct Planet
    {
        beans::property::SimpleStringProperty name, kind;
        beans::property::SimpleIntegerProperty moons;
        beans::property::SimpleBooleanProperty visited;
        beans::property::SimpleDoubleProperty explored;
        Planet(std::string n, std::string k, int m, bool v, double e) : name(std::move(n)), kind(std::move(k)), moons(m), visited(v), explored(e) {}
    };
    using PlanetPtr = std::shared_ptr<Planet>;
}

CNAUI_SAMPLE("javafx.scene.control", "TableView",
             "A table: click a header to sort (Shift for a second column), drag a header to move its column, drag between headers to resize; "
             "cells edited in text fields and combo boxes, check boxes, progress bars, nested columns, the menu of columns, a placeholder.",
             [](samples::Context& context) -> NodePtr {
                 auto planets = FXCollections::observableArrayList<PlanetPtr>(
                     std::make_shared<Planet>("Mercury", "rocky", 0, true, 0.6), std::make_shared<Planet>("Venus", "rocky", 0, true, 0.4), std::make_shared<Planet>("Earth", "rocky", 1, true, 1.0),
                     std::make_shared<Planet>("Mars", "rocky", 2, true, 0.7), std::make_shared<Planet>("Jupiter", "giant", 95, true, 0.3), std::make_shared<Planet>("Saturn", "giant", 146, true, 0.25),
                     std::make_shared<Planet>("Uranus", "ice", 28, true, 0.1), std::make_shared<Planet>("Neptune", "ice", 16, true, 0.1));
                 auto table = std::make_shared<TableView<PlanetPtr>>(planets);
                 auto name = std::make_shared<TableColumn<PlanetPtr, std::string>>("Name");
                 name->setCellValueFactory([](auto& data) -> auto& { return data.getValue()->name; });
                 name->setCellFactory(cell::TextFieldTableCell<PlanetPtr, std::string>::forTableColumn());
                 auto kind = std::make_shared<TableColumn<PlanetPtr, std::string>>("Kind");
                 kind->setCellValueFactory([](auto& data) -> auto& { return data.getValue()->kind; });
                 kind->setCellFactory(cell::ComboBoxTableCell<PlanetPtr, std::string>::forTableColumn("rocky", "giant", "ice"));
                 auto moons = std::make_shared<TableColumn<PlanetPtr, int>>("Moons");
                 moons->setCellValueFactory([](auto& data) -> auto& { return data.getValue()->moons; });
                 moons->setStyle("-fx-alignment: center-right;");
                 auto facts = std::make_shared<TableColumn<PlanetPtr, std::string>>("Facts");
                 facts->getColumns().addAll(kind, moons);
                 auto visited = std::make_shared<TableColumn<PlanetPtr, bool>>("Visited");
                 visited->setCellValueFactory([](auto& data) -> auto& { return data.getValue()->visited; });
                 visited->setCellFactory(cell::CheckBoxTableCell<PlanetPtr, bool>::forTableColumn());
                 auto explored = std::make_shared<TableColumn<PlanetPtr, double>>("Explored");
                 explored->setCellValueFactory([](auto& data) -> auto& { return data.getValue()->explored; });
                 explored->setCellFactory(cell::ProgressBarTableCell<PlanetPtr>::forTableColumn());
                 table->getColumns().addAll(name, facts, visited, explored);
                 table->setEditable(true);
                 table->setTableMenuButtonVisible(true);
                 table->setPrefHeight(260);
                 table->setPlaceholder(std::make_shared<Label>("No planets"));
                 name->setOnEditCommit([&context](auto& event) {
                     context.log("Name edited: '" + event.getNewValue() + "'");
                     event.getRowValue()->name.set(event.getNewValue());
                 });
                 using SortOrder = std::remove_reference_t<decltype(table->getSortOrder())>;
                 table->getSortOrder().addListener([&context, raw = table.get()](SortOrder::Change&) {
                     std::string order;
                     for (const auto& column : raw->getSortOrder())
                         order += (order.empty() ? "" : ", ") + column->getText();
                     context.log("sort order: " + (order.empty() ? std::string("none") : order));
                 });
                 table->getSelectionModel()->selectedItemProperty().addListener([&context](const auto&, const auto&, const PlanetPtr& now) {
                     if (now)
                         context.log("selected: " + now->name.get());
                 });
                 return std::make_shared<layout::VBox>(10, table, row({button("sort by Moons", [table, moons] {
                                                                           table->getSortOrder().clear();
                                                                           table->getSortOrder().add(moons);
                                                                       }),
                                                                       button("no sorting", [table] { table->getSortOrder().clear(); }),
                                                                       button("remove all rows", [table] { table->getItems().clear(); })}));
             })

namespace
{
    struct Entry
    {
        std::string name;
        int size = 0;
        bool operator==(const Entry&) const = default;
    };
}

CNAUI_SAMPLE("javafx.scene.control", "TreeTableView",
             "A tree with columns: the first column holds the tree, the others show values of each item; the columns take the width there is "
             "with the constrained resize policy.",
             [](samples::Context& context) -> NodePtr {
                 auto item = [](const char* name, int size) { return std::make_shared<TreeItem<Entry>>(Entry{name, size}); };
                 auto root = item("project", 0), source = item("src", 0), docs = item("docs", 0);
                 source->getChildren().addAll(item("main.cpp", 5120), item("Window.cpp", 18200), item("Window.hpp", 2400));
                 docs->getChildren().addAll(item("index.md", 900), item("build.md", 3100));
                 root->getChildren().addAll(source, docs, item("README.md", 1300));
                 root->setExpanded(true);
                 source->setExpanded(true);
                 auto table = std::make_shared<TreeTableView<Entry>>(root);
                 auto name = std::make_shared<TreeTableColumn<Entry, std::string>>("Name");
                 name->setCellValueFactory([](auto& data) { return data.getValue()->getValue().name; });
                 auto size = std::make_shared<TreeTableColumn<Entry, int>>("Size");
                 size->setCellValueFactory([](auto& data) { return data.getValue()->getValue().size; });
                 size->setStyle("-fx-alignment: center-right;");
                 table->getColumns().addAll(name, size);
                 table->setColumnResizePolicy(TreeTableView<Entry>::CONSTRAINED_RESIZE_POLICY);
                 table->setPrefHeight(240);
                 table->getSelectionModel()->selectedItemProperty().addListener([&context](const auto&, const auto&, const auto& now) {
                     if (now)
                         context.log(std::format("selected: {} ({} bytes)", now->getValue().name, now->getValue().size));
                 });
                 return std::make_shared<layout::VBox>(10, table, button("showRoot on and off", [raw = table.get()] { raw->setShowRoot(!raw->isShowRoot()); }));
             })

namespace
{
    /// A cell of a tree that shows the depth of its item and whether it is a leaf: TreeCell gives the item (getTreeItem()) and the
    /// view (getTreeView()), IndexedCell the row (getIndex()), Cell the value and whether there is one (updateItem(item, empty)).
    class DepthCell final : public TreeCell<std::string>
    {
    public:
        void updateItem(const std::string& item, bool empty) override
        {
            TreeCell::updateItem(item, empty);
            if (empty || !getTreeItem())
            {
                setText("");
                setStyle("");
                return;
            }
            const int depth = getTreeView() ? getTreeView()->getTreeItemLevel(getTreeItem()) : 0;
            setText(std::format("{}{}  (row {}, depth {})", item, getTreeItem()->isLeaf() ? "" : "/", getIndex(), depth));
            setStyle(getTreeItem()->isLeaf() ? "" : "-fx-font-weight: bold;");
        }
    };

    struct Task
    {
        beans::property::SimpleStringProperty name, state;
        Task(std::string n, std::string s) : name(std::move(n)), state(std::move(s)) {}
    };
    using TaskPtr = std::shared_ptr<Task>;
}

CNAUI_SAMPLE("javafx.scene.control", "TreeCell",
             "A TreeView with a cell factory that makes a TreeCell of its own: updateItem() of Cell gives the value, TreeCell the TreeItem "
             "and its view, IndexedCell the row. Open and close the branches: the rows change and the cells show it. Below, a table whose "
             "state column is edited with a ChoiceBoxTableCell (double-click a state).",
             [](samples::Context& context) -> NodePtr {
                 const auto item = [](const char* name) { return std::make_shared<TreeItem<std::string>>(name); };
                 auto root = item("project"), source = item("src"), tests = item("tests");
                 source->getChildren().addAll(item("main.cpp"), item("Window.cpp"));
                 tests->getChildren().addAll(item("WindowTests.cpp"));
                 root->getChildren().addAll(source, tests, item("README.md"));
                 root->setExpanded(true);
                 source->setExpanded(true);
                 auto tree = std::make_shared<TreeView<std::string>>(root);
                 tree->setCellFactory([](TreeView<std::string>&) -> std::shared_ptr<TreeCell<std::string>> { return std::make_shared<DepthCell>(); });
                 tree->setPrefHeight(170);
                 auto tasks = FXCollections::observableArrayList<TaskPtr>(std::make_shared<Task>("write the parser", "done"), std::make_shared<Task>("test the parser", "doing"),
                                                                          std::make_shared<Task>("write the manual", "to do"));
                 auto table = std::make_shared<TableView<TaskPtr>>(tasks);
                 auto name = std::make_shared<TableColumn<TaskPtr, std::string>>("Task");
                 name->setCellValueFactory([](auto& data) -> auto& { return data.getValue()->name; });
                 name->setPrefWidth(180);
                 auto state = std::make_shared<TableColumn<TaskPtr, std::string>>("State");
                 state->setCellValueFactory([](auto& data) -> auto& { return data.getValue()->state; });
                 state->setCellFactory(cell::ChoiceBoxTableCell<TaskPtr, std::string>::forTableColumn("to do", "doing", "done"));
                 state->setPrefWidth(110);
                 state->setOnEditCommit([&context](auto& event) {
                     event.getRowValue()->state.set(event.getNewValue());
                     context.log(std::format("{}: {}", event.getRowValue()->name.get(), event.getNewValue()));
                 });
                 table->getColumns().addAll(name, state);
                 table->setEditable(true);
                 table->setPrefHeight(140);
                 return std::make_shared<layout::VBox>(10, tree, table);
             })
