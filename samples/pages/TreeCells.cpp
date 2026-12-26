// SPDX-License-Identifier: MIT
// The ready-made cells of javafx.scene.control.cell for trees and tree tables, and MapValueFactory for tables of maps.
#include <format>
#include <map>

#include <CNAUI/beans/property/Properties.hpp>
#include <CNAUI/collections/FXCollections.hpp>
#include <CNAUI/scene/control/TableView.hpp>
#include <CNAUI/scene/control/TreeTableView.hpp>
#include <CNAUI/scene/control/TreeView.hpp>
#include <CNAUI/scene/control/cell/CheckBoxTreeTableCell.hpp>
#include <CNAUI/scene/control/cell/ChoiceBoxTreeCell.hpp>
#include <CNAUI/scene/control/cell/ChoiceBoxTreeTableCell.hpp>
#include <CNAUI/scene/control/cell/ComboBoxTreeCell.hpp>
#include <CNAUI/scene/control/cell/ComboBoxTreeTableCell.hpp>
#include <CNAUI/scene/control/cell/MapValueFactory.hpp>
#include <CNAUI/scene/control/cell/ProgressBarTreeTableCell.hpp>
#include <CNAUI/scene/control/cell/TextFieldTreeCell.hpp>
#include <CNAUI/scene/control/cell/TextFieldTreeTableCell.hpp>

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
    struct Job
    {
        beans::property::SimpleStringProperty name, state, owner;
        beans::property::SimpleBooleanProperty urgent;
        beans::property::SimpleDoubleProperty done;
        Job(std::string n, std::string s, std::string o, bool u, double d) : name(std::move(n)), state(std::move(s)), owner(std::move(o)), urgent(u), done(d) {}
    };
    using JobPtr = std::shared_ptr<Job>;
}

CNAUI_SAMPLE("javafx.scene.control.cell", "TreeTableCells",
             "A tree table edited with the ready-made cells: TextFieldTreeTableCell for the name, ChoiceBoxTreeTableCell for the state, "
             "ComboBoxTreeTableCell for the owner, CheckBoxTreeTableCell for urgency and ProgressBarTreeTableCell for what is done. "
             "Double-click a cell to edit it; every change reaches the property of the row and is logged.",
             [](samples::Context& context) -> NodePtr {
                 const auto job = [&context](const char* name, const char* state, const char* owner, bool urgent, double done) {
                     auto value = std::make_shared<Job>(name, state, owner, urgent, done);
                     for (auto* property : {&value->name, &value->state, &value->owner})
                         property->addListener([&context, raw = value.get()](const auto&, const std::string& was, const std::string& now) {
                             context.log(std::format("{}: '{}' became '{}'", raw->name.get(), was, now));
                         });
                     value->urgent.addListener([&context, raw = value.get()](const auto&, bool, bool now) { context.log(std::format("{}: urgent {}", raw->name.get(), now)); });
                     return std::make_shared<TreeItem<JobPtr>>(value);
                 };
                 auto root = job("Release 2.0", "doing", "Ada", true, 0.55);
                 auto docs = job("Documentation", "doing", "Grace", false, 0.4), code = job("Code", "doing", "Linus", true, 0.7);
                 docs->getChildren().addAll(job("Guide", "done", "Grace", false, 1), job("API reference", "todo", "Ada", false, 0));
                 code->getChildren().addAll(job("Parser", "done", "Linus", false, 1), job("Renderer", "doing", "Ken", true, 0.5), job("Tests", "todo", "Barbara", false, 0.1));
                 root->getChildren().addAll(docs, code);
                 for (const auto& item : {root, docs, code})
                     item->setExpanded(true);
                 auto table = std::make_shared<TreeTableView<JobPtr>>(root);
                 auto name = std::make_shared<TreeTableColumn<JobPtr, std::string>>("Name");
                 name->setCellValueFactory([](auto& data) -> auto& { return data.getValue()->getValue()->name; });
                 name->setCellFactory(cell::TextFieldTreeTableCell<JobPtr, std::string>::forTreeTableColumn());
                 name->setPrefWidth(150);
                 auto state = std::make_shared<TreeTableColumn<JobPtr, std::string>>("State");
                 state->setCellValueFactory([](auto& data) -> auto& { return data.getValue()->getValue()->state; });
                 state->setCellFactory(cell::ChoiceBoxTreeTableCell<JobPtr, std::string>::forTreeTableColumn("todo", "doing", "done"));
                 state->setPrefWidth(90);
                 auto owner = std::make_shared<TreeTableColumn<JobPtr, std::string>>("Owner");
                 owner->setCellValueFactory([](auto& data) -> auto& { return data.getValue()->getValue()->owner; });
                 owner->setCellFactory(cell::ComboBoxTreeTableCell<JobPtr, std::string>::forTreeTableColumn("Ada", "Barbara", "Grace", "Ken", "Linus"));
                 owner->setPrefWidth(110);
                 auto urgent = std::make_shared<TreeTableColumn<JobPtr, bool>>("Urgent");
                 urgent->setCellValueFactory([](auto& data) -> auto& { return data.getValue()->getValue()->urgent; });
                 urgent->setCellFactory(cell::CheckBoxTreeTableCell<JobPtr, bool>::forTreeTableColumn());
                 auto done = std::make_shared<TreeTableColumn<JobPtr, double>>("Done");
                 done->setCellValueFactory([](auto& data) -> auto& { return data.getValue()->getValue()->done; });
                 done->setCellFactory(cell::ProgressBarTreeTableCell<JobPtr>::forTreeTableColumn());
                 table->getColumns().addAll(name, state, owner, urgent, done);
                 table->setEditable(true);
                 table->setPrefHeight(230);
                 auto more = button("more done on the selected job", [table] {
                     if (const auto item = table->getSelectionModel()->getSelectedItem())
                         item->getValue()->done.set(std::min(1.0, item->getValue()->done.get() + 0.1));
                 });
                 return std::make_shared<layout::VBox>(10, table, more);
             })

CNAUI_SAMPLE("javafx.scene.control.cell", "TreeCells",
             "A tree edited with its ready-made cells: TextFieldTreeCell, ChoiceBoxTreeCell and ComboBoxTreeCell, switched with the buttons; "
             "and a table whose rows are maps, its columns given by MapValueFactory with the key of each.",
             [](samples::Context& context) -> NodePtr {
                 auto root = std::make_shared<TreeItem<std::string>>("red");
                 for (const char* color : {"green", "blue", "yellow"})
                     root->getChildren().add(std::make_shared<TreeItem<std::string>>(color));
                 root->setExpanded(true);
                 auto tree = std::make_shared<TreeView<std::string>>(root);
                 tree->setEditable(true);
                 tree->setPrefHeight(130);
                 tree->setCellFactory(cell::TextFieldTreeCell<std::string>::forTreeView());
                 tree->setOnEditCommit([&context](auto& event) { context.log("edited to " + event.getNewValue()); });
                 const std::vector<std::string> colors{"red", "green", "blue", "yellow", "black", "white"};
                 auto kinds = row({button("TextFieldTreeCell", [tree] { tree->setCellFactory(cell::TextFieldTreeCell<std::string>::forTreeView()); }),
                                   button("ChoiceBoxTreeCell", [tree, colors] { tree->setCellFactory(cell::ChoiceBoxTreeCell<std::string>::forTreeView(colors)); }),
                                   button("ComboBoxTreeCell", [tree, colors] { tree->setCellFactory(cell::ComboBoxTreeCell<std::string>::forTreeView(colors)); })});
                 using Row = std::map<std::string, std::string>;
                 auto rows = FXCollections::observableArrayList<Row>(Row{{"city", "Prague"}, {"country", "Czechia"}, {"river", "Vltava"}},
                                                                     Row{{"city", "Vienna"}, {"country", "Austria"}, {"river", "Danube"}},
                                                                     Row{{"city", "Paris"}, {"country", "France"}});
                 auto table = std::make_shared<TableView<Row>>(rows);
                 for (const char* key : {"city", "country", "river"})
                 {
                     auto column = std::make_shared<TableColumn<Row, std::string>>(key);
                     column->setCellValueFactory(cell::MapValueFactory<Row, std::string>(key));
                     table->getColumns().add(column);
                 }
                 table->setPrefHeight(130);
                 table->setColumnResizePolicy(TableView<Row>::CONSTRAINED_RESIZE_POLICY);
                 return std::make_shared<layout::VBox>(12, group("TreeView, double-click an item to edit it", {kinds, tree}), group("MapValueFactory (Paris has no river)", {table}));
             })
