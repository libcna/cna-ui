// SPDX-License-Identifier: MIT
// Style sheets: selectors, states, looked-up colours, and changing the theme while running.
#include <CNAUI/application/Application.hpp>
#include <CNAUI/scene/control/Button.hpp>
#include <CNAUI/scene/control/CheckBox.hpp>
#include <CNAUI/scene/control/Label.hpp>
#include <CNAUI/scene/control/Slider.hpp>
#include <CNAUI/scene/control/TextField.hpp>
#include <CNAUI/scene/control/ToggleButton.hpp>
#include <CNAUI/scene/layout/HBox.hpp>
#include <CNAUI/scene/layout/VBox.hpp>

using namespace cnaui;
using namespace cnaui::scene::control;
using namespace cnaui::scene::layout;

class Css : public application::Application
{
public:
    void start(stage::Stage& stage) override
    {
        const std::string folder = CNAUI_EXAMPLE_RESOURCES;
        auto title = std::make_shared<Label>("Styled by CSS");
        title->setId("title");
        auto dark = std::make_shared<ToggleButton>("Dark");

        auto plain = std::make_shared<Button>("Round"), danger = std::make_shared<Button>("Delete");
        plain->getStyleClass().add("pill");
        danger->getStyleClass().addAll("pill", "danger");
        auto inlined = std::make_shared<Button>("Inline style");
        inlined->setStyle("-fx-background-color: linear-gradient(to right, orange, crimson); -fx-text-fill: white;");
        auto buttons = std::make_shared<HBox>(10, plain, danger, inlined);

        auto check = std::make_shared<CheckBox>("Bold while selected");
        check->setSelected(true);
        auto slider = std::make_shared<Slider>(0, 100, 40);
        auto card = std::make_shared<VBox>();
        card->getStyleClass().add("card");
        card->getChildren().addAll(std::make_shared<Label>("A label directly in the card is italic"), std::make_shared<TextField>("A text field"), check, slider, buttons);

        auto root = std::make_shared<VBox>(12, std::make_shared<HBox>(20, title, dark), card);
        root->setPadding(geometry::Insets(16));
        auto scene = std::make_shared<scene::Scene>(root, 420, 300);
        scene->getStylesheets().addAll(folder + "/common.css", folder + "/light.css");
        dark->selectedProperty().addListener([folder, sheets = &scene->getStylesheets()](const auto&, bool, bool on) { sheets->set(1, folder + (on ? "/dark.css" : "/light.css")); });
        stage.setScene(scene);
        stage.setTitle("CSS");
        stage.show();
    }
};

int main(int argc, char** argv) { return application::Application::launch<Css>(argc, argv); }
