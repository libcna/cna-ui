// SPDX-License-Identifier: MIT
// A user interface from an FXML file, with a controller, a style sheet and texts from a bundle.
#include <CNAUI/application/Application.hpp>
#include <CNAUI/fxml/ControlTypes.hpp>
#include <CNAUI/fxml/FXMLLoader.hpp>
#include <CNAUI/scene/control/Label.hpp>
#include <CNAUI/scene/control/Slider.hpp>
#include <CNAUI/scene/control/TextField.hpp>

using namespace cnaui;
using namespace cnaui::scene::control;
using beans::property::Property;

class Contact
{
public:
    Contact(std::string name, std::string email, int age) : name_(this, "name", std::move(name)), email_(this, "email", std::move(email)), age_(this, "age", age) {}
    Property<std::string>& nameProperty() { return name_; }
    Property<std::string>& emailProperty() { return email_; }
    Property<int>& ageProperty() { return age_; }

private:
    Property<std::string> name_, email_;
    Property<int> age_;
};
using ContactPtr = std::shared_ptr<Contact>;

class ContactsController
{
public:
    // C++ has no reflection: what Java marks with @FXML is listed here.
    static void describe()
    {
        reflect::TypeRegistry::add<Contact>("contacts.Contact").property("name", &Contact::nameProperty).property("email", &Contact::emailProperty).property("age", &Contact::ageProperty);
        reflect::TypeRegistry::add<ContactsController>("contacts.ContactsController")
            .field("table", &ContactsController::table)
            .field("ageColumn", &ContactsController::ageColumn)
            .field("name", &ContactsController::name)
            .field("email", &ContactsController::email)
            .field("age", &ContactsController::age)
            .field("count", &ContactsController::count)
            .method("initialize", &ContactsController::initialize)
            .method("add", &ContactsController::add);
    }

private:
    void initialize()
    {
        table->getItems().addListener([this](const collections::ListChangeListener<ContactPtr>::Change&) { showCount(); });
        table->getItems().addAll(std::make_shared<Contact>("Grace Hopper", "grace@example.org", 85), std::make_shared<Contact>("Alan Turing", "alan@example.org", 41));
        showCount();
    }
    void add()
    {
        if (name->getText().empty() || email->getText().empty())
            return;
        table->getItems().add(std::make_shared<Contact>(name->getText(), email->getText(), static_cast<int>(age->getValue())));
        name->clear();
        email->clear();
        name->requestFocus();
    }
    void showCount() { count->setText(std::to_string(table->getItems().size())); }

    std::shared_ptr<TableView<ContactPtr>> table;
    std::shared_ptr<TableColumn<ContactPtr, int>> ageColumn;
    std::shared_ptr<TextField> name, email;
    std::shared_ptr<Slider> age;
    std::shared_ptr<Label> count;
};

class FxmlExample : public application::Application
{
public:
    void start(stage::Stage& stage) override
    {
        ContactsController::describe();
        const std::string folder = CNAUI_EXAMPLE_RESOURCES;
        fxml::FXMLLoader loader(folder + "/Contacts.fxml", util::ResourceBundle::getBundle(folder + "/contacts.properties"));
        stage.setScene(std::make_shared<scene::Scene>(loader.load<scene::Parent>()));
        stage.setTitle("Contacts");
        stage.show();
    }
};

int main(int argc, char** argv) { return application::Application::launch<FxmlExample>(argc, argv); }
