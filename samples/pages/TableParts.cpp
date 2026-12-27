// SPDX-License-Identifier: MIT
// The parts of a table (javafx.scene.control): a TableCell and a TableRow of one's own, TableColumn.CellDataFeatures in the value factory,
// TableColumn.CellEditEvent when an edit is committed, TablePosition of the focused cell, and a function for every TableColumnBase.
#include <format>

#include <CNAUI/beans/property/Properties.hpp>
#include <CNAUI/collections/FXCollections.hpp>
#include <CNAUI/scene/control/CheckBoxTreeItem.hpp>
#include <CNAUI/scene/control/TableView.hpp>
#include <CNAUI/scene/control/TreeTableView.hpp>
#include <CNAUI/scene/control/cell/TextFieldTableCell.hpp>
#include <CNAUI/scene/layout/VBox.hpp>

#include "Parts.hpp"
#include "Sample.hpp"

using namespace cnaui;
using namespace cnaui::scene;
using namespace cnaui::scene::control;
using collections::FXCollections;
using samples::button;
using samples::row;

namespace
{
    struct Chore
    {
        Chore(std::string n, int h, bool d) : name(this, "name", std::move(n)), hours(this, "hours", h), done(this, "done", d) {}
        beans::property::StringProperty name;
        beans::property::IntegerProperty hours;
        beans::property::BooleanProperty done;
    };
    using ChorePtr = std::shared_ptr<Chore>;

    /// A cell of one's own: hours with a unit, in red when they are many.
    class HoursCell : public TableCell<ChorePtr, int>
    {
    protected:
        void updateItem(const int& hours, bool empty) override
        {
            TableCell<ChorePtr, int>::updateItem(hours, empty);
            setText(empty ? std::string() : std::format("{} h", hours));
            setStyle(!empty && hours > 8 ? "-fx-text-fill: #c92a2a; -fx-font-weight: bold;" : "");
        }
    };

    /// A row of one's own: the rows of chores that are done are pale.
    class ChoreRow : public TableRow<ChorePtr>
    {
    protected:
        void updateItem(const ChorePtr& chore, bool empty) override
        {
            TableRow<ChorePtr>::updateItem(chore, empty);
            setOpacity(!empty && chore && chore->done.get() ? 0.45 : 1.0);
        }
    };

    /// One function for every column, whatever its type: TableColumnBase.
    void widen(TableColumnBase& column, double by) { column.setPrefWidth(column.getWidth() + by); }
}

CNAUI_SAMPLE("javafx.scene.control", "TableCell",
             "The parts of a table: the hours are shown by a TableCell of one's own, the rows by a TableRow of one's own (pale when done), the "
             "values come from TableColumn.CellDataFeatures, an edit of a name arrives as a TableColumn.CellEditEvent with its TablePosition, "
             "and one function widens every TableColumnBase. Double-click a name to edit it.",
             [](samples::Context& context) -> NodePtr {
                 auto chores = FXCollections::observableArrayList<ChorePtr>(std::make_shared<Chore>("dishes", 1, true), std::make_shared<Chore>("garden", 4, false),
                                                                           std::make_shared<Chore>("taxes", 10, false), std::make_shared<Chore>("windows", 3, true));
                 auto table = std::make_shared<TableView<ChorePtr>>(chores);
                 using Names = TableColumn<ChorePtr, std::string>;
                 using Hours = TableColumn<ChorePtr, int>;
                 auto name = std::make_shared<Names>("Chore");
                 name->setCellValueFactory([](const Names::CellDataFeatures& data) -> auto& { return data.getValue()->name; });
                 name->setCellFactory(cell::TextFieldTableCell<ChorePtr, std::string>::forTableColumn());
                 auto hours = std::make_shared<Hours>("Hours");
                 hours->setCellValueFactory([](const Hours::CellDataFeatures& data) -> auto& { return data.getValue()->hours; });
                 hours->setCellFactory([](Hours&) { return std::make_shared<HoursCell>(); });
                 table->getColumns().addAll(name, hours);
                 table->setRowFactory([](TableView<ChorePtr>&) { return std::make_shared<ChoreRow>(); });
                 table->setEditable(true);
                 table->setPrefHeight(170);
                 name->setOnEditCommit([&context](Names::CellEditEvent& event) {
                     const TablePosition<ChorePtr>& at = event.getTablePosition();
                     context.log(std::format("CellEditEvent at row {}, column {}: '{}' -> '{}'", at.getRow(), at.getColumn(), event.getOldValue(), event.getNewValue()));
                     event.getRowValue()->name.set(event.getNewValue());
                 });
                 return std::make_shared<layout::VBox>(
                     10, table,
                     row({button("toggle done of the selected", [table] {
                              if (const auto chore = table->getSelectionModel()->getSelectedItem())
                              {
                                  chore->done.set(!chore->done.get());
                                  table->refresh();
                              }
                          }),
                          button("the focused cell", [table, &context] {
                              const TablePosition<ChorePtr> focused = table->getFocusModel()->getFocusedCell();
                              context.log(std::format("TablePosition: row {}, column {} ({})", focused.getRow(), focused.getColumn(),
                                                      focused.getTableColumn() ? focused.getTableColumn()->getText() : std::string("none")));
                          }),
                          button("widen every column", [name, hours] {
                              widen(*name, 20);
                              widen(*hours, 20);
                          })}));
             })

namespace
{
    struct File
    {
        std::string name;
        int bytes = 0;
        bool operator==(const File&) const = default;
    };

    /// Sizes in kilobytes, by a TreeTableCell of one's own.
    class KilobytesCell : public TreeTableCell<File, int>
    {
    protected:
        void updateItem(const int& bytes, bool empty) override
        {
            TreeTableCell<File, int>::updateItem(bytes, empty);
            setText(empty || bytes == 0 ? std::string() : std::format("{:.1f} KB", bytes / 1024.0));
        }
    };

    /// Folders in bold, by a TreeTableRow of one's own that looks at its tree item.
    class FolderRow : public TreeTableRow<File>
    {
    protected:
        void updateItem(const File& file, bool empty) override
        {
            TreeTableRow<File>::updateItem(file, empty);
            const auto item = getTreeItem();
            setStyle(!empty && item && !item->isLeaf() ? "-fx-font-weight: bold;" : "");
        }
    };
}

CNAUI_SAMPLE("javafx.scene.control", "TreeTableCell",
             "The parts of a tree table: sizes shown by a TreeTableCell of one's own, folders in bold by a TreeTableRow of one's own, values from "
             "TreeTableColumn.CellDataFeatures, edits as TreeTableColumn.CellEditEvent with a TreeTablePosition, the TreeSortMode, and the "
             "TreeItem.TreeModificationEvent that an item sends up when its children change; a CheckBoxTreeItem sends its own.",
             [](samples::Context& context) -> NodePtr {
                 const auto item = [](const char* name, int bytes) { return std::make_shared<TreeItem<File>>(File{name, bytes}); };
                 auto root = item("project", 0), source = item("src", 0);
                 source->getChildren().addAll(item("main.cpp", 5120), item("Window.cpp", 18200), item("App.cpp", 900));
                 root->getChildren().addAll(source, item("README.md", 1300), item("LICENSE", 1070));
                 root->setExpanded(true);
                 source->setExpanded(true);
                 auto table = std::make_shared<TreeTableView<File>>(root);
                 using Names = TreeTableColumn<File, std::string>;
                 using Sizes = TreeTableColumn<File, int>;
                 auto name = std::make_shared<Names>("Name");
                 name->setCellValueFactory([](const Names::CellDataFeatures& data) { return data.getValue()->getValue().name; });
                 auto size = std::make_shared<Sizes>("Size");
                 size->setCellValueFactory([](const Sizes::CellDataFeatures& data) { return data.getValue()->getValue().bytes; });
                 size->setCellFactory([](Sizes&) { return std::make_shared<KilobytesCell>(); });
                 table->getColumns().addAll(name, size);
                 table->setRowFactory([](TreeTableView<File>&) { return std::make_shared<FolderRow>(); });
                 table->setPrefHeight(200);
                 name->setOnEditCommit([&context](Names::CellEditEvent& event) {
                     const TreeTablePosition<File>& at = event.getTreeTablePosition();
                     context.log(std::format("CellEditEvent at row {}: '{}' -> '{}'", at.getRow(), event.getOldValue(), event.getNewValue()));
                 });
                 // Changes of the children of any item reach the root as TreeModificationEvents.
                 auto heard = samples::keep(*table, std::make_shared<util::ScopedSubscription>(root->addEventHandler(
                     TreeItem<File>::childrenModificationEvent(), [&context](TreeItem<File>::TreeModificationEvent& event) {
                         context.log(std::format("TreeModificationEvent from {}: {} added, {} removed", event.getTreeItem()->getValue().name, event.getAddedSize(), event.getRemovedSize()));
                     })));
                 (void)heard;
                 auto check = std::make_shared<CheckBoxTreeItem<std::string>>("a check box tree item");
                 auto checked = samples::keep(*table, std::make_shared<util::ScopedSubscription>(check->addEventHandler(
                     CheckBoxTreeItem<std::string>::checkBoxSelectionChangedEvent(), [&context](CheckBoxTreeItem<std::string>::TreeModificationEvent& event) {
                         context.log(std::format("CheckBoxTreeItem.TreeModificationEvent: selection changed {}, now {}", event.wasSelectionChanged(), event.getTreeItem()->isSelected()));
                     })));
                 (void)checked;
                 auto count = std::make_shared<int>(0);
                 return std::make_shared<layout::VBox>(
                     10, table,
                     row({button("add to src", [source, count] { source->getChildren().add(std::make_shared<TreeItem<File>>(File{std::format("new{}.cpp", ++*count), 2048})); }),
                          button("sort: first level", [table, size] {
                              table->setSortMode(TreeSortMode::ONLY_FIRST_LEVEL);
                              table->getSortOrder().setAll({size});
                          }),
                          button("sort: all", [table, size] {
                              table->setSortMode(TreeSortMode::ALL_DESCENDANTS);
                              table->getSortOrder().setAll({size});
                          }),
                          button("check item", [check] { check->setSelected(!check->isSelected()); })}));
             })
