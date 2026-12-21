// SPDX-License-Identifier: MIT
// Date and colour pickers, pages, and cells with check boxes and combo boxes.
#include <CNAUI/application/Application.hpp>
#include <CNAUI/collections/FXCollections.hpp>
#include <CNAUI/scene/Scene.hpp>
#include <CNAUI/scene/control/ColorPicker.hpp>
#include <CNAUI/scene/control/DatePicker.hpp>
#include <CNAUI/scene/control/Label.hpp>
#include <CNAUI/scene/control/Pagination.hpp>
#include <CNAUI/scene/control/cell/CheckBoxTableCell.hpp>
#include <CNAUI/scene/control/cell/CheckBoxTreeCell.hpp>
#include <CNAUI/scene/control/cell/ComboBoxTableCell.hpp>
#include <CNAUI/scene/control/cell/ProgressBarTableCell.hpp>
#include <CNAUI/scene/layout/GridPane.hpp>
#include <CNAUI/scene/layout/HBox.hpp>
#include <CNAUI/scene/layout/VBox.hpp>
#include <CNAUI/stage/Stage.hpp>

using namespace cnaui::scene;
using namespace cnaui::scene::control;
using namespace cnaui::scene::layout;
using cnaui::beans::property::Property;
using cnaui::collections::FXCollections;

struct Task
{
    Task(std::string n, std::string who, bool d, double p) : name(this, "name", std::move(n)), owner(this, "owner", std::move(who)), done(this, "done", d), progress(this, "progress", p) {}
    Property<std::string> name, owner;
    Property<bool> done;
    Property<double> progress;
};
using TaskPtr = std::shared_ptr<Task>;

class Pickers : public cnaui::application::Application
{
public:
    void start(cnaui::stage::Stage& stage) override
    {
        auto date = std::make_shared<DatePicker>(std::chrono::year(2024) / 2 / 29);
        date->setShowWeekNumbers(true);
        auto color = std::make_shared<ColorPicker>(paint::Color::web("#336699"));
        auto form = std::make_shared<GridPane>();
        form->setHgap(10);
        form->setVgap(10);
        form->add(std::make_shared<Label>("Date"), 0, 0);
        form->add(date, 1, 0);
        form->add(std::make_shared<Label>("Colour"), 0, 1);
        form->add(color, 1, 1);

        auto pages = std::make_shared<Pagination>(25);
        pages->setPageFactory([](int index) { return std::make_shared<Label>("This is page " + std::to_string(index + 1)); });
        pages->setPrefHeight(150);

        auto root = std::make_shared<CheckBoxTreeItem<std::string>>("Everything");
        root->setExpanded(true);
        for (const char* name : {"Engine", "Tools", "Documents"})
            root->getChildren().add(std::make_shared<CheckBoxTreeItem<std::string>>(name));
        auto tree = std::make_shared<TreeView<std::string>>(root);
        tree->setCellFactory(cell::CheckBoxTreeCell<std::string>::forTreeView());

        auto table = std::make_shared<TableView<TaskPtr>>(FXCollections::observableArrayList<TaskPtr>(
            std::make_shared<Task>("Draw", "Ada", true, 1.0), std::make_shared<Task>("Build", "Grace", false, 0.6), std::make_shared<Task>("Test", "Ada", false, 0.2)));
        table->setEditable(true);
        auto done = std::make_shared<TableColumn<TaskPtr, bool>>("Done");
        done->setCellValueFactory([](auto& data) -> auto& { return data.getValue()->done; });
        done->setCellFactory(cell::CheckBoxTableCell<TaskPtr, bool>::forTableColumn());
        auto name = std::make_shared<TableColumn<TaskPtr, std::string>>("Task");
        name->setCellValueFactory([](auto& data) -> auto& { return data.getValue()->name; });
        auto owner = std::make_shared<TableColumn<TaskPtr, std::string>>("Owner");
        owner->setCellValueFactory([](auto& data) -> auto& { return data.getValue()->owner; });
        owner->setCellFactory(cell::ComboBoxTableCell<TaskPtr, std::string>::forTableColumn({"Ada", "Grace", "Linus"}));
        owner->setPrefWidth(110);
        auto progress = std::make_shared<TableColumn<TaskPtr, double>>("Progress");
        progress->setCellValueFactory([](auto& data) -> auto& { return data.getValue()->progress; });
        progress->setCellFactory(cell::ProgressBarTableCell<TaskPtr>::forTableColumn());
        progress->setPrefWidth(120);
        table->getColumns().addAll(done, name, owner, progress);

        auto left = std::make_shared<VBox>(14, form, pages, tree);
        auto box = std::make_shared<HBox>(14, left, table);
        HBox::setHgrow(table, Priority::ALWAYS);
        box->setPadding(cnaui::geometry::Insets(14));
        stage.setTitle("CNAUI pickers");
        stage.setScene(std::make_shared<Scene>(box, 800, 520));
        stage.show();
    }
};

int main(int argc, char** argv) { return cnaui::application::Application::launch<Pickers>(argc, argv); }
