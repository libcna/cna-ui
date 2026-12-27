// SPDX-License-Identifier: MIT
// The parts of a table (javafx.scene.control): a TableCell and a TableRow of one's own, TableColumn.CellDataFeatures in the value factory,
// TableColumn.CellEditEvent when an edit is committed, TablePosition of the focused cell, and a function for every TableColumnBase.
#include <format>

#include <CNAUI/beans/property/Properties.hpp>
#include <CNAUI/collections/FXCollections.hpp>
#include <CNAUI/scene/control/TableView.hpp>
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
