// SPDX-License-Identifier: MIT
// Buttons, check boxes and radio buttons that change a label.
#include <CNAUI/application/Application.hpp>
#include <CNAUI/scene/control/Button.hpp>
#include <CNAUI/scene/control/CheckBox.hpp>
#include <CNAUI/scene/control/Hyperlink.hpp>
#include <CNAUI/scene/control/Label.hpp>
#include <CNAUI/scene/control/RadioButton.hpp>
#include <CNAUI/scene/layout/HBox.hpp>
#include <CNAUI/scene/layout/VBox.hpp>

using namespace cnaui;
using namespace cnaui::scene::control;
using namespace cnaui::scene::layout;

class ButtonLabel : public application::Application
{
public:
    void start(stage::Stage& stage) override
    {
        auto label = std::make_shared<Label>("You have not clicked yet.");
        auto button = std::make_shared<Button>("Click me");
        button->setOnAction([this, label] {
            ++count_;
            label->setText("Clicked " + std::to_string(count_) + (count_ == 1 ? " time" : " times"));
        });
        auto reset = std::make_shared<Button>("Reset");
        reset->setOnAction([this, label] {
            count_ = 0;
            label->setText("Back to the start.");
        });

        auto enabled = std::make_shared<CheckBox>("Button enabled");
        enabled->setSelected(true);
        button->disableProperty().bind(enabled->selectedProperty().map([](bool on) { return !on; }));

        auto group = std::make_shared<ToggleGroup>();
        auto sizes = std::make_shared<HBox>(12);
        for (const int size : {13, 18, 26})
        {
            auto choice = std::make_shared<RadioButton>(std::to_string(size) + " px");
            choice->setToggleGroup(group);
            choice->setSelected(size == 13);
            choice->setOnAction([label, size] { label->setFont(scene::text::Font(size)); });
            sizes->getChildren().add(choice);
        }
        auto toggle = std::make_shared<ToggleButton>("Toggle");
        auto link = std::make_shared<Hyperlink>("Close the window");
        link->setOnAction([&stage] { stage.close(); });

        auto root = std::make_shared<VBox>(12, label, std::make_shared<HBox>(8, button, reset, toggle), enabled, sizes, link);
        root->setPadding(geometry::Insets(20));
        stage.setScene(std::make_shared<scene::Scene>(root, 360, 230));
        stage.setTitle("Button and Label");
        stage.show();
    }

private:
    int count_ = 0;
};

int main(int argc, char** argv) { return application::Application::launch<ButtonLabel>(argc, argv); }
