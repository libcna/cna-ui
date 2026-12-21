// SPDX-License-Identifier: MIT
// Dialogs that wait for an answer.
#include <CNAUI/application/Application.hpp>
#include <CNAUI/scene/control/Alert.hpp>
#include <CNAUI/scene/control/Button.hpp>
#include <CNAUI/scene/control/ChoiceDialog.hpp>
#include <CNAUI/scene/control/TextInputDialog.hpp>
#include <CNAUI/scene/layout/VBox.hpp>

using namespace cnaui;
using namespace cnaui::scene::control;
using AlertType = Alert::AlertType;

class Dialogs : public application::Application
{
public:
    void start(stage::Stage& stage) override
    {
        auto answer = std::make_shared<Label>("Choose a dialog.");
        auto root = std::make_shared<scene::layout::VBox>(8, answer);
        root->setPadding(geometry::Insets(12));
        const auto add = [&](const char* text, std::function<std::string()> ask) {
            auto button = std::make_shared<Button>(text);
            button->setOnAction([answer, ask = std::move(ask)] { answer->setText("Answer: " + ask()); });
            root->getChildren().add(button);
        };
        add("Question", [&stage] {
            Alert alert(AlertType::CONFIRMATION, "All changes since the last time you saved the document will be lost.");
            alert.initOwner(&stage);
            alert.setHeaderText("Close without saving?");
            const auto result = alert.showAndWait();
            return result == ButtonType::OK ? std::string("yes") : std::string("no");
        });
        add("Error with details", [&stage] {
            Alert alert(AlertType::ERROR, "The file could not be read.");
            alert.initOwner(&stage);
            alert.getDialogPane()->setExpandableContent(std::make_shared<Label>("open(\"data.txt\"): no such file or directory\nin loadDocument()\nin main()"));
            (void)alert.showAndWait();
            return std::string("seen");
        });
        add("Text", [&stage] {
            TextInputDialog dialog("World");
            dialog.initOwner(&stage);
            dialog.setHeaderText("Whom do you want to greet?");
            dialog.setContentText("Name:");
            return dialog.showAndWait().value_or("(cancelled)");
        });
        add("Choice", [&stage] {
            ChoiceDialog<std::string> dialog("Green", {"Red", "Green", "Blue"});
            dialog.initOwner(&stage);
            dialog.setHeaderText("Which colour do you like?");
            dialog.setContentText("Colour:");
            return dialog.showAndWait().value_or("(cancelled)");
        });
        stage.setScene(std::make_shared<scene::Scene>(root, 480, 320));
        stage.setTitle("Dialogs");
        stage.show();
    }
};

int main(int argc, char** argv) { return application::Application::launch<Dialogs>(argc, argv); }
