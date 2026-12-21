// SPDX-License-Identifier: MIT
// A table that can be sorted and edited, a tree and a tree table.
#include <CNAUI/application/Application.hpp>
#include <CNAUI/scene/control/TabPane.hpp>
#include <CNAUI/scene/control/TableView.hpp>
#include <CNAUI/scene/control/TreeTableView.hpp>
#include <CNAUI/scene/control/TreeView.hpp>
#include <CNAUI/scene/control/cell/TextFieldTableCell.hpp>

using namespace cnaui;
using namespace cnaui::scene::control;
using beans::property::Property;
using collections::FXCollections;

class Person
{
public:
    Person(std::string first, std::string last, int born) : first_(this, "firstName", std::move(first)), last_(this, "lastName", std::move(last)), born_(this, "born", born) {}
    Property<std::string>& firstNameProperty() { return first_; }
    Property<std::string>& lastNameProperty() { return last_; }
    Property<int>& bornProperty() { return born_; }

private:
    Property<std::string> first_, last_;
    Property<int> born_;
};
using PersonPtr = std::shared_ptr<Person>;

struct File
{
    std::string name;
    int size = 0;
    bool operator==(const File&) const = default;
};
using FileItem = TreeItem<File>;

class Tables : public application::Application
{
public:
    void start(stage::Stage& stage) override
    {
        auto tabs = std::make_shared<TabPane>();
        tabs->getTabs().addAll(tab("Table", people()), tab("Tree table", files()), tab("Tree", tree()));
        stage.setScene(std::make_shared<scene::Scene>(tabs, 480, 300));
        stage.setTitle("Tables");
        stage.show();
    }

private:
    static std::shared_ptr<Tab> tab(const std::string& text, const scene::NodePtr& content)
    {
        auto result = std::make_shared<Tab>(text, content);
        result->setClosable(false);
        return result;
    }

    static std::shared_ptr<TableView<PersonPtr>> people()
    {
        auto table = std::make_shared<TableView<PersonPtr>>(FXCollections::observableArrayList<PersonPtr>(
            std::make_shared<Person>("Ada", "Lovelace", 1815), std::make_shared<Person>("Grace", "Hopper", 1906), std::make_shared<Person>("Alan", "Turing", 1912),
            std::make_shared<Person>("Edsger", "Dijkstra", 1930), std::make_shared<Person>("Barbara", "Liskov", 1939), std::make_shared<Person>("Donald", "Knuth", 1938)));
        using Text = TableColumn<PersonPtr, std::string>;
        using Number = TableColumn<PersonPtr, int>;
        auto name = std::make_shared<Text>("Name"), first = std::make_shared<Text>("First"), last = std::make_shared<Text>("Last");
        first->setCellValueFactory([](auto& data) -> auto& { return data.getValue()->firstNameProperty(); });
        last->setCellValueFactory([](auto& data) -> auto& { return data.getValue()->lastNameProperty(); });
        for (const auto& column : {first, last})
        {
            column->setCellFactory(cell::TextFieldTableCell<PersonPtr, std::string>::forTableColumn());
            column->setPrefWidth(120);
        }
        name->getColumns().addAll(first, last);
        auto born = std::make_shared<Number>("Born");
        born->setCellValueFactory([](auto& data) -> auto& { return data.getValue()->bornProperty(); });
        born->setCellFactory(cell::TextFieldTableCell<PersonPtr, int>::forTableColumn());
        table->getColumns().addAll(name, born);
        table->setEditable(true);
        table->setTableMenuButtonVisible(true);
        return table;
    }

    static std::shared_ptr<FileItem> root()
    {
        auto item = [](const char* name, int size) { return std::make_shared<FileItem>(File{name, size}); };
        auto result = item("project", 0), source = item("src", 0), docs = item("docs", 0);
        source->getChildren().addAll(item("main.cpp", 5120), item("Window.cpp", 18200), item("Window.hpp", 2400));
        docs->getChildren().addAll(item("index.md", 900), item("build.md", 3100));
        result->getChildren().addAll(source, docs, item("README.md", 1300));
        result->setExpanded(true);
        source->setExpanded(true);
        return result;
    }
    static std::shared_ptr<TreeTableView<File>> files()
    {
        auto table = std::make_shared<TreeTableView<File>>(root());
        auto name = std::make_shared<TreeTableColumn<File, std::string>>("Name");
        name->setCellValueFactory([](auto& data) { return data.getValue()->getValue().name; });
        name->setPrefWidth(200);
        auto size = std::make_shared<TreeTableColumn<File, int>>("Size");
        size->setCellValueFactory([](auto& data) { return data.getValue()->getValue().size; });
        size->setStyle("-fx-alignment: center-right;");
        table->getColumns().addAll(name, size);
        table->setColumnResizePolicy(TreeTableView<File>::CONSTRAINED_RESIZE_POLICY);
        return table;
    }
    static std::shared_ptr<TreeView<File>> tree()
    {
        class FileCell final : public TreeCell<File>
        {
            void updateItem(const File& file, bool empty) override
            {
                TreeCell::updateItem(file, empty);
                setText(empty ? "" : file.name);
            }
        };
        auto view = std::make_shared<TreeView<File>>(root());
        view->setCellFactory([](auto&) { return std::make_shared<FileCell>(); });
        return view;
    }
};

int main(int argc, char** argv) { return application::Application::launch<Tables>(argc, argv); }
