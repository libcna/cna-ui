// SPDX-License-Identifier: MIT
// Events and small classes of javafx.scene.control: SortEvent that can refuse a sort, ScrollToEvent of a table, DateCell made by a day
// cell factory, and IndexRange of a text selection.
#include <chrono>
#include <format>

#include <CNAUI/beans/property/Properties.hpp>
#include <CNAUI/collections/FXCollections.hpp>
#include <CNAUI/scene/control/CheckBox.hpp>
#include <CNAUI/scene/control/DateCell.hpp>
#include <CNAUI/scene/control/DatePicker.hpp>
#include <CNAUI/scene/control/TableView.hpp>
#include <CNAUI/scene/control/TextField.hpp>
#include <CNAUI/scene/control/Tooltip.hpp>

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
    /// Saturdays and Sundays cannot be chosen; the first of each month is marked.
    class WorkDayCell final : public DateCell
    {
    protected:
        void updateItem(const std::chrono::year_month_day& day, bool empty) override
        {
            DateCell::updateItem(day, empty);
            if (empty || !day.ok())
                return;
            const std::chrono::weekday weekday{std::chrono::sys_days(day)};
            const bool weekend = weekday == std::chrono::Saturday || weekday == std::chrono::Sunday;
            setDisable(weekend);
            setStyle(weekend ? "-fx-background-color: #f1f3f5; -fx-text-fill: #adb5bd;" : day.day() == std::chrono::day(1) ? "-fx-background-color: #d3f9d8;" : "");
            setTooltip(day.day() == std::chrono::day(1) ? std::make_shared<Tooltip>("the first of the month") : nullptr);
        }
    };
}

CNAUI_SAMPLE("javafx.scene.control", "SortEvent",
             "A table tells a SortEvent before it sorts, and a handler that consumes it keeps the order (here while the check box asks so). "
             "scrollTo and scrollToColumn send a ScrollToEvent. A DatePicker whose day cell factory makes DateCell objects that refuse "
             "weekends. The selection of a text field is an IndexRange.",
             [](samples::Context& context) -> NodePtr {
                 auto rows = FXCollections::observableArrayList<int>();
                 for (int i = 1; i <= 60; ++i)
                     rows->add((i * 37) % 101);
                 auto table = std::make_shared<TableView<int>>(rows);
                 for (const char* name : {"value", "double", "square", "negative", "half", "tenth", "text"})
                 {
                     auto column = std::make_shared<TableColumn<int, std::string>>(name);
                     const std::string kind = name;
                     column->setCellValueFactory([kind](auto& data) {
                         const int v = data.getValue();
                         return kind == "value" ? std::format("{:03}", v) : kind == "double" ? std::format("{:03}", 2 * v) : kind == "square" ? std::format("{:05}", v * v)
                              : kind == "negative" ? std::format("{}", -v) : kind == "half" ? std::format("{:.1f}", v / 2.0) : kind == "tenth" ? std::format("{:.1f}", v / 10.0)
                                                   : std::format("item {}", v);
                     });
                     column->setPrefWidth(110);
                     table->getColumns().add(column);
                 }
                 table->setPrefHeight(200);
                 auto refuse = std::make_shared<CheckBox>("consume the SortEvent (refuse to sort)");
                 table->setOnSort([refuse, &context](SortEvent<TableView<int>>& e) {
                     context.log(std::string("SortEvent") + (refuse->isSelected() ? ", consumed: the order stays" : ""));
                     if (refuse->isSelected())
                         e.consume();
                 });
                 table->setOnScrollTo([&context](ScrollToEvent<int>& e) { context.log(std::format("ScrollToEvent: row {}", e.getScrollTarget())); });
                 table->setOnScrollToColumn([&context](auto& e) { context.log("ScrollToEvent: column " + e.getScrollTarget()->getText()); });
                 auto scroll = row({button("scrollTo(45)", [table] { table->scrollTo(45); }), button("scrollToColumn(text)", [table] { table->scrollToColumnIndex(6); })});

                 auto picker = std::make_shared<DatePicker>(std::chrono::year_month_day(std::chrono::year(2026), std::chrono::December, std::chrono::day(27)));
                 picker->setDayCellFactory([](DatePicker&) { return std::make_shared<WorkDayCell>(); });
                 picker->valueProperty().addListener([&context](const auto&, const auto&, const std::chrono::year_month_day& now) {
                     context.log(std::format("chose {:%F}", std::chrono::sys_days(now)));
                 });

                 auto field = std::make_shared<TextField>("select part of this text");
                 auto selection = button("tell the selection and replace it", [field, &context] {
                     const IndexRange range = field->getSelection();
                     context.log(std::format("IndexRange {} (length {}): '{}'", range.toString(), range.getLength(), field->getSelectedText()));
                     if (range.getLength() > 0)
                         field->replaceText(range, "[replaced]");
                 });
                 return std::make_shared<layout::VBox>(10, group("SortEvent and ScrollToEvent", {refuse, table, scroll}), group("DateCell", {picker}),
                                                       group("IndexRange", {row({field, selection})}));
             })
