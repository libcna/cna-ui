// SPDX-License-Identifier: MIT
// Contacts.java in this directory, ported to CNAUI. The statements are in the same order as in the original, so the
// two files can be read next to each other. docs/development/porting.md explains the differences.
#include <algorithm>
#include <chrono>
#include <thread>

#include <CNAUI/application/Application.hpp>
#include <CNAUI/application/Platform.hpp>
#include <CNAUI/beans/Observable.hpp>
#include <CNAUI/beans/binding/Bindings.hpp>
#include <CNAUI/beans/property/IntegerProperty.hpp>
#include <CNAUI/beans/property/SimpleIntegerProperty.hpp>
#include <CNAUI/beans/property/SimpleStringProperty.hpp>
#include <CNAUI/beans/property/StringProperty.hpp>
#include <CNAUI/collections/FXCollections.hpp>
#include <CNAUI/collections/ObservableList.hpp>
#include <CNAUI/collections/transformation/FilteredList.hpp>
#include <CNAUI/collections/transformation/SortedList.hpp>
#include <CNAUI/concurrent/Task.hpp>
#include <CNAUI/reflect/TypeRegistry.hpp>
#include <CNAUI/geometry/Insets.hpp>
#include <CNAUI/geometry/Pos.hpp>
#include <CNAUI/scene/Scene.hpp>
#include <CNAUI/scene/control/Alert.hpp>
#include <CNAUI/scene/control/Button.hpp>
#include <CNAUI/scene/control/ButtonType.hpp>
#include <CNAUI/scene/control/Label.hpp>
#include <CNAUI/scene/control/Menu.hpp>
#include <CNAUI/scene/control/MenuBar.hpp>
#include <CNAUI/scene/control/MenuItem.hpp>
#include <CNAUI/scene/control/ProgressBar.hpp>
#include <CNAUI/scene/control/SeparatorMenuItem.hpp>
#include <CNAUI/scene/control/Spinner.hpp>
#include <CNAUI/scene/control/TableCell.hpp>
#include <CNAUI/scene/control/TableColumn.hpp>
#include <CNAUI/scene/control/TableView.hpp>
#include <CNAUI/scene/control/TextField.hpp>
#include <CNAUI/scene/control/cell/PropertyValueFactory.hpp>
#include <CNAUI/scene/input/KeyCombination.hpp>
#include <CNAUI/scene/layout/BorderPane.hpp>
#include <CNAUI/scene/layout/GridPane.hpp>
#include <CNAUI/scene/layout/HBox.hpp>
#include <CNAUI/scene/layout/Priority.hpp>
#include <CNAUI/scene/layout/VBox.hpp>
#include <CNAUI/stage/Stage.hpp>

using namespace cnaui::application;
using namespace cnaui::beans;
using namespace cnaui::beans::binding;
using namespace cnaui::beans::property;
using namespace cnaui::collections;
using namespace cnaui::collections::transformation;
using namespace cnaui::concurrent;
using namespace cnaui::geometry;
using namespace cnaui::scene;
using namespace cnaui::scene::control;
using namespace cnaui::scene::control::cell;
using namespace cnaui::scene::input;
using namespace cnaui::scene::layout;
using namespace cnaui::stage;

class Person
{
public:
    Person(std::string name, std::string email, int age)
    {
        setName(std::move(name));
        setEmail(std::move(email));
        setAge(age);
    }
    std::string getName() const { return name_.get(); }
    void setName(std::string value) { name_.set(std::move(value)); }
    StringProperty& nameProperty() { return name_; }
    std::string getEmail() const { return email_.get(); }
    void setEmail(std::string value) { email_.set(std::move(value)); }
    StringProperty& emailProperty() { return email_; }
    int getAge() const { return age_.get(); }
    void setAge(int value) { age_.set(value); }
    IntegerProperty& ageProperty() { return age_; }

private:
    SimpleStringProperty name_{this, "name", ""};
    SimpleStringProperty email_{this, "email", ""};
    SimpleIntegerProperty age_{this, "age", 0};
};
// Java objects are references; in C++ the people are shared.
using PersonPtr = std::shared_ptr<Person>;

class Contacts : public Application
{
    std::shared_ptr<ObservableList<PersonPtr>> people =
        FXCollections::observableArrayList<PersonPtr>([](const PersonPtr& person) { return std::vector<Observable*>{&person->nameProperty(), &person->ageProperty()}; });

public:
    void start(Stage& stage) override
    {
        people->addAll(std::make_shared<Person>("Ada Lovelace", "ada@example.org", 36), std::make_shared<Person>("Grace Hopper", "grace@example.org", 85),
                       std::make_shared<Person>("Alan Turing", "alan@example.org", 41));

        // The table shows a filtered and sorted view of the people.
        auto table = std::make_shared<TableView<PersonPtr>>();
        auto nameColumn = std::make_shared<TableColumn<PersonPtr, std::string>>("Name");
        nameColumn->setCellValueFactory(PropertyValueFactory<PersonPtr, std::string>("name"));
        nameColumn->setPrefWidth(160);
        auto emailColumn = std::make_shared<TableColumn<PersonPtr, std::string>>("E-mail");
        emailColumn->setCellValueFactory([](auto& data) -> auto& { return data.getValue()->emailProperty(); });
        emailColumn->setPrefWidth(200);
        auto ageColumn = std::make_shared<TableColumn<PersonPtr, int>>("Age");
        ageColumn->setCellValueFactory([](auto& data) -> auto& { return data.getValue()->ageProperty(); });
        class AgeCell : public TableCell<PersonPtr, int>
        {
        protected:
            void updateItem(const int& item, bool empty) override
            {
                TableCell::updateItem(item, empty);
                setText(empty ? "" : std::to_string(item) + " years");
                setStyle(!empty && item >= 65 ? "-fx-text-fill: firebrick;" : "");
            }
        };
        ageColumn->setCellFactory([](auto&) { return std::make_shared<AgeCell>(); });
        table->getColumns().add(nameColumn);
        table->getColumns().add(emailColumn);
        table->getColumns().add(ageColumn);

        auto filtered = std::make_shared<FilteredList<PersonPtr>>(people, [](const PersonPtr&) { return true; });
        auto sorted = std::make_shared<SortedList<PersonPtr>>(filtered);
        sorted->comparatorProperty().bind(table->comparatorProperty());
        table->setItems(sorted);

        auto search = std::make_shared<TextField>();
        search->setPromptText("Search");
        search->textProperty().addListener([=](const auto&, const std::string&, const std::string& text) {
            filtered->setPredicate([=](const PersonPtr& person) { return text.empty() || toLowerCase(person->getName()).contains(toLowerCase(text)); });
        });

        // The form adds people and edits the selected one.
        auto name = std::make_shared<TextField>();
        auto email = std::make_shared<TextField>();
        auto age = std::make_shared<Spinner<int>>(0, 120, 30);
        age->setEditable(true);
        auto form = std::make_shared<GridPane>();
        form->setHgap(8);
        form->setVgap(6);
        form->setPadding(Insets(10));
        form->addRow(0, std::make_shared<Label>("Name:"), name);
        form->addRow(1, std::make_shared<Label>("E-mail:"), email);
        form->addRow(2, std::make_shared<Label>("Age:"), age);
        GridPane::setHgrow(name, Priority::ALWAYS);

        auto add = std::make_shared<Button>("Add");
        add->setDefaultButton(true);
        add->disableProperty().bind(name->textProperty().isEmpty()->or_(email->textProperty().isEmpty()));
        add->setOnAction([=, this] {
            people->add(std::make_shared<Person>(name->getText(), email->getText(), age->getValue()));
            table->getSelectionModel()->clearSelection();
            name->clear();
            email->clear();
            name->requestFocus();
        });
        auto remove = std::make_shared<Button>("Remove");
        remove->disableProperty().bind(table->getSelectionModel()->selectedItemProperty().isNull());
        remove->setOnAction([=, this] {
            PersonPtr selected = table->getSelectionModel()->getSelectedItem();
            Alert alert(Alert::AlertType::CONFIRMATION, "Remove " + selected->getName() + "?", ButtonType::YES, ButtonType::NO);
            alert.setHeaderText("");
            if (alert.showAndWait() == ButtonType::YES)
                people->remove(selected);
        });
        auto buttons = std::make_shared<HBox>(8, add, remove);
        buttons->setAlignment(Pos::CENTER_RIGHT);
        form->add(buttons, 0, 3, 2, 1);

        table->getSelectionModel()->selectedItemProperty().addListener([=](const auto&, const PersonPtr& old, const PersonPtr& selected) {
            if (old != nullptr)
            {
                name->textProperty().unbindBidirectional(old->nameProperty());
                email->textProperty().unbindBidirectional(old->emailProperty());
            }
            if (selected != nullptr)
            {
                name->textProperty().bindBidirectional(selected->nameProperty());
                email->textProperty().bindBidirectional(selected->emailProperty());
                age->getValueFactory()->setValue(selected->getAge());
            }
        });
        // The listener of the table refers to the spinner, so this one must not own the table: see "Who keeps what alive".
        age->valueProperty().addListener([table = table.get()](const auto&, const int&, const int& value) {
            PersonPtr selected = table->getSelectionModel()->getSelectedItem();
            if (selected != nullptr)
                selected->setAge(value);
        });

        // The status line follows the list; the elder count changes when an age is edited, thanks to the extractor.
        auto status = std::make_shared<Label>();
        status->textProperty().bind(Bindings::createStringBinding(
            [this] {
                return std::to_string(people->size()) + " contacts, " + std::to_string(std::ranges::count_if(*people, [](const PersonPtr& person) { return person->getAge() >= 65; })) +
                       " of them 65 or older";
            },
            *people));
        auto progress = std::make_shared<ProgressBar>(0);
        progress->setVisible(false);

        auto exportItem = std::make_shared<MenuItem>("Export"); // "export" is a keyword of C++
        exportItem->setAccelerator(KeyCombination::keyCombination("Shortcut+E"));
        exportItem->setOnAction([=, this] {
            class ExportTask : public Task<int>
            {
            public:
                explicit ExportTask(int size) : count(size) {}

            protected:
                int call() override
                {
                    for (int i = 0; i < count; ++i)
                    {
                        std::this_thread::sleep_for(std::chrono::milliseconds(300)); // stands for slow work
                        updateProgress(i + 1, count);
                    }
                    return count;
                }

            private:
                int count;
            };
            auto task = std::make_shared<ExportTask>(people->size());
            progress->progressProperty().bind(task->progressProperty());
            progress->visibleProperty().bind(task->runningProperty());
            task->setOnSucceeded([=] { std::make_shared<Alert>(Alert::AlertType::INFORMATION, "Exported " + std::to_string(task->getValue()) + " contacts.")->show(); });
            std::thread thread([task] { task->run(); });
            thread.detach();
        });
        auto exit = std::make_shared<MenuItem>("Exit");
        exit->setAccelerator(KeyCombination::keyCombination("Shortcut+Q"));
        exit->setOnAction([] { Platform::exit(); });
        auto menuBar = std::make_shared<MenuBar>(std::make_shared<Menu>("File", nullptr, exportItem, std::make_shared<SeparatorMenuItem>(), exit));

        auto bottom = std::make_shared<HBox>(10, status, progress);
        bottom->setPadding(Insets(4, 10, 4, 10));
        bottom->setAlignment(Pos::CENTER_LEFT);
        auto top = std::make_shared<VBox>(menuBar, search);
        VBox::setMargin(search, Insets(6, 10, 6, 10));

        auto root = std::make_shared<BorderPane>();
        root->setTop(top);
        root->setCenter(table);
        root->setRight(form);
        root->setBottom(bottom);

        stage.setTitle("Contacts");
        stage.setScene(std::make_shared<Scene>(root, 800, 420));
        stage.show();
    }

private:
    static std::string toLowerCase(std::string text)
    {
        std::ranges::transform(text, text.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
        return text;
    }
};

int main(int argc, char** argv)
{
    // C++ has no reflection: what PropertyValueFactory finds by name is described here.
    cnaui::reflect::TypeRegistry::add<Person>("Person").property("name", &Person::nameProperty);
    return Application::launch<Contacts>(argc, argv);
}
