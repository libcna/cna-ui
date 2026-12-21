// SPDX-License-Identifier: MIT
// A form with a text field, a password, a number with a formatter and a text area.
#include <CNAUI/application/Application.hpp>
#include <CNAUI/scene/control/Button.hpp>
#include <CNAUI/scene/control/CheckBox.hpp>
#include <CNAUI/scene/control/Label.hpp>
#include <CNAUI/scene/control/PasswordField.hpp>
#include <CNAUI/scene/control/TextArea.hpp>
#include <CNAUI/scene/layout/GridPane.hpp>

#include <algorithm>

using namespace cnaui;
using namespace cnaui::scene::control;
using scene::layout::GridPane;

class TextInput : public application::Application
{
public:
    void start(stage::Stage& stage) override
    {
        auto grid = std::make_shared<GridPane>();
        grid->setHgap(10);
        grid->setVgap(8);
        grid->setPadding(geometry::Insets(16));

        auto name = std::make_shared<TextField>();
        name->setPromptText("First and last name");
        auto password = std::make_shared<PasswordField>();

        // Only digits are accepted, and the text follows the value of the formatter.
        auto converter = util::StringConverter<int>::of([](const int& i) { return std::to_string(i); }, [](const std::string& s) { return std::stoi(s); });
        auto age = std::make_shared<TextField>();
        age->setPrefColumnCount(4);
        age->setMaxWidth(60);
        age->setTextFormatter(std::make_shared<TextFormatter<int>>(converter, 30, [](TextFormatterBase::Change& change) {
            const auto text = change.getControlNewText();
            return text.size() <= 3 && std::ranges::all_of(text, [](char c) { return c >= '0' && c <= '9'; }) ? &change : nullptr;
        }));

        auto notes = std::make_shared<TextArea>("Several lines of text.\nPříliš žluťoučký kůň úpěl ďábelské ódy.\n\nLong lines are wrapped when the box below is checked.");
        notes->setPrefRowCount(6);
        notes->setPrefColumnCount(28);
        auto wrap = std::make_shared<CheckBox>("Wrap text");
        notes->wrapTextProperty().bind(wrap->selectedProperty());

        auto greeting = std::make_shared<Label>();
        greeting->textProperty().bind(name->textProperty().map([](const std::string& s) { return s.empty() ? std::string("Who are you?") : "Hello, " + s + "!"; }));
        auto clear = std::make_shared<Button>("Clear");
        clear->setOnAction([=] {
            name->clear();
            password->clear();
            notes->clear();
        });

        grid->addRow(0, std::make_shared<Label>("Name"), name);
        grid->addRow(1, std::make_shared<Label>("Password"), password);
        grid->addRow(2, std::make_shared<Label>("Age"), age);
        grid->addRow(3, std::make_shared<Label>("Notes"), notes);
        grid->add(wrap, 1, 4);
        grid->addRow(5, clear, greeting);
        GridPane::setValignment(notes, geometry::VPos::CENTER);

        stage.setScene(std::make_shared<scene::Scene>(grid));
        stage.setTitle("Text input");
        stage.show();
    }
};

int main(int argc, char** argv) { return application::Application::launch<TextInput>(argc, argv); }
