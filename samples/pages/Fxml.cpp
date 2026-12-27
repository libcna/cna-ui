// SPDX-License-Identifier: MIT
// FXML with a controller, tables whose cells find their values by name, and subscriptions.
#include <format>
#include <sstream>
#include <CNAUI/beans/property/Properties.hpp>
#include <CNAUI/fxml/ControlTypes.hpp> // the description of TableView<ContactPtr>, which the field of the controller names
#include <CNAUI/fxml/FXMLLoader.hpp>
#include <CNAUI/fxml/Initializable.hpp>
#include <CNAUI/fxml/LoadException.hpp>
#include <CNAUI/scene/control/Button.hpp>
#include <CNAUI/scene/control/Slider.hpp>
#include <CNAUI/scene/control/TableColumn.hpp>
#include <CNAUI/scene/control/TableView.hpp>
#include <CNAUI/scene/control/TextField.hpp>
#include <CNAUI/scene/control/TreeItem.hpp>
#include <CNAUI/scene/control/TreeTableColumn.hpp>
#include <CNAUI/scene/control/TreeTableView.hpp>
#include <CNAUI/scene/control/cell/PropertyValueFactory.hpp>
#include <CNAUI/util/Callback.hpp>
#include <CNAUI/util/Subscription.hpp>
#include "Parts.hpp"
#include "Sample.hpp"

using namespace cnaui;
using namespace cnaui::scene;
using control::Label;
using samples::button;
using samples::row;

namespace
{
    /// A row of the tables: its name a property that cells follow, its size a plain value.
    class Contact
    {
    public:
        Contact(std::string name, int age) : name_(std::move(name)), age_(age) {}
        beans::property::StringProperty& nameProperty() { return name_; }
        [[nodiscard]] int getAge() const { return age_; }

    private:
        beans::property::StringProperty name_;
        int age_;
    };
    using ContactPtr = std::shared_ptr<Contact>;

    /// The controller of the document: fields set by fx:id, a handler named by onAction, and initialize() from Initializable.
    struct ContactsController final : fxml::Initializable
    {
        std::shared_ptr<control::TableView<ContactPtr>> table;
        std::shared_ptr<control::TextField> name;
        std::shared_ptr<Label> status;
        std::function<void(const std::string&)> log;
        void initialize(const std::string& location, const std::shared_ptr<util::ResourceBundle>& resources) override
        {
            table->getItems().addAll(std::make_shared<Contact>("Ada", 36), std::make_shared<Contact>("Grace", 85));
            status->setText(std::format("initialize(): {} rows, location '{}', resources {}", table->getItems().size(), location, resources ? "given" : "none"));
        }
        void add()
        {
            if (name->getText().empty())
                return;
            table->getItems().add(std::make_shared<Contact>(name->getText(), 20 + static_cast<int>(table->getItems().size())));
            if (log)
                log("added " + name->getText());
            name->clear();
        }
    };

    const bool described = [] {
        reflect::TypeRegistry::add<Contact>("samples.Contact").property("name", &Contact::nameProperty).value("age", &Contact::getAge);
        reflect::TypeRegistry::add<ContactsController>("samples.ContactsController")
            .base<fxml::Initializable>()
            .field("table", &ContactsController::table)
            .field("name", &ContactsController::name)
            .field("status", &ContactsController::status)
            .method("add", &ContactsController::add);
        return true;
    }();
}

CNAUI_SAMPLE("javafx.fxml", "Initializable",
             "A document with a controller. The loader asks its controller factory (a Callback from the class name to the controller) for "
             "the object, sets the fields named by fx:id, joins onAction=\"#add\" to the method and calls initialize() of Initializable "
             "when all is loaded. The table's columns take their values with PropertyValueFactory, by the names the TypeRegistry describes. "
             "A document that is wrong ends in a LoadException that says where.",
             [](samples::Context& context) -> NodePtr {
                 (void)described;
                 std::istringstream source(R"(<?xml version="1.0" encoding="UTF-8"?>
<?import javafx.scene.control.*?>
<?import javafx.scene.control.cell.PropertyValueFactory?>
<?import javafx.scene.layout.*?>
<VBox spacing="8" xmlns:fx="http://javafx.com/fxml/1" fx:controller="samples.ContactsController">
    <Label fx:id="status"/>
    <TableView fx:id="table" prefHeight="150">
        <columns>
            <TableColumn text="Name" prefWidth="140"><cellValueFactory><PropertyValueFactory property="name"/></cellValueFactory></TableColumn>
            <TableColumn text="Age" prefWidth="70"><cellValueFactory><PropertyValueFactory property="age"/></cellValueFactory></TableColumn>
        </columns>
    </TableView>
    <HBox spacing="8">
        <TextField fx:id="name" promptText="a name"/>
        <Button text="Add" defaultButton="true" onAction="#add"/>
    </HBox>
</VBox>)");
                 fxml::FXMLLoader loader;
                 const util::Callback<const std::string&, reflect::Object> factory = [&context](const std::string& name) {
                     context.log("the controller factory makes " + name);
                     auto made = std::make_shared<ContactsController>();
                     made->log = [&context](const std::string& line) { context.log(line); };
                     return reflect::makeObject(made);
                 };
                 loader.setControllerFactory(factory);
                 auto root = loader.load<layout::VBox>(source);
                 const auto controller = loader.getController<ContactsController>();
                 root->getChildren().add(row({
                     button("Rename the first row", [controller] {
                         if (!controller->table->getItems().isEmpty())
                             controller->table->getItems().get(0)->nameProperty().set("Ada Lovelace"); // the cell follows the property
                     }),
                     button("Load a broken document", [&context] {
                         std::istringstream broken(R"(<?import javafx.scene.layout.VBox?>
<VBox xmlns:fx="http://javafx.com/fxml/1">
    <NoSuchControl/>
</VBox>)");
                         try
                         {
                             fxml::FXMLLoader other;
                             (void)other.load(broken);
                         }
                         catch (const fxml::LoadException& error)
                         {
                             context.log(std::string("LoadException: ") + error.what());
                         }
                     })}));
                 return root;
             })

CNAUI_SAMPLE("javafx.scene.control.cell", "TreeItemPropertyValueFactory",
             "A TreeTableView whose columns find the values of the rows by name: TreeItemPropertyValueFactory looks in the value of each "
             "TreeItem, as PropertyValueFactory does in a row of a TableView. The name column follows the property; Rename shows that.",
             [](samples::Context&) -> NodePtr {
                 (void)described;
                 using control::TreeItem;
                 const auto item = [](const char* name, int age) { return std::make_shared<TreeItem<ContactPtr>>(std::make_shared<Contact>(name, age)); };
                 auto root = item("Team", 0), first = item("Ada", 36), second = item("Grace", 85);
                 root->getChildren().addAll(first, second, item("Alan", 41));
                 root->setExpanded(true);
                 auto table = std::make_shared<control::TreeTableView<ContactPtr>>(root);
                 auto name = std::make_shared<control::TreeTableColumn<ContactPtr, std::string>>("Name");
                 name->setCellValueFactory(control::cell::TreeItemPropertyValueFactory<ContactPtr, std::string>("name"));
                 auto age = std::make_shared<control::TreeTableColumn<ContactPtr, int>>("Age");
                 age->setCellValueFactory(control::cell::TreeItemPropertyValueFactory<ContactPtr, int>("age"));
                 table->getColumns().addAll(name, age);
                 table->setPrefHeight(170);
                 return std::make_shared<layout::VBox>(10, table, button("Rename Grace", [second] { second->getValue()->nameProperty().set("Grace Hopper"); }));
             })

CNAUI_SAMPLE("javafx.util", "Subscription",
             "ObservableValue.subscribe gives a Subscription; Subscription.and joins two into one that ends both, and unsubscribe() ends "
             "them: after it the slider changes nothing on the labels.",
             [](samples::Context& context) -> NodePtr {
                 auto slider = std::make_shared<control::Slider>(0, 100, 30);
                 auto value = std::make_shared<Label>(), changes = std::make_shared<Label>("changes: 0");
                 auto count = std::make_shared<int>(0);
                 util::Subscription first = slider->valueProperty().subscribe([value](double now) { value->setText(std::format("value {:.1f}", now)); });
                 util::Subscription second = slider->valueProperty().subscribe([changes, count] { changes->setText(std::format("changes: {}", ++*count)); });
                 auto both = std::make_shared<util::Subscription>(first.and_(second));
                 auto stop = button("unsubscribe()", [both, &context] {
                     both->unsubscribe();
                     context.log("unsubscribed both");
                 });
                 auto box = std::make_shared<layout::VBox>(10, slider, value, changes, stop);
                 samples::keep(*box, both);
                 return box;
             })
