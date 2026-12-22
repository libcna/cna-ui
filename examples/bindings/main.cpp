// SPDX-License-Identifier: MIT
// Properties and bindings: values that follow others, both ways, and listeners.
#include <CNAUI/application/Application.hpp>
#include <CNAUI/beans/binding/Bindings.hpp>
#include <CNAUI/scene/control/CheckBox.hpp>
#include <CNAUI/scene/control/Label.hpp>
#include <CNAUI/scene/control/Slider.hpp>
#include <CNAUI/scene/control/TextField.hpp>
#include <CNAUI/scene/layout/GridPane.hpp>
#include <CNAUI/scene/layout/StackPane.hpp>
#include <CNAUI/scene/layout/VBox.hpp>
#include <CNAUI/scene/paint/Color.hpp>
#include <CNAUI/scene/shape/Rectangle.hpp>

using namespace cnaui;
using namespace cnaui::scene::control;
using beans::binding::Bindings;
using scene::paint::Color;

class BindingsExample : public application::Application
{
public:
    void start(stage::Stage& stage) override
    {
        auto width = std::make_shared<Slider>(10, 200, 120), height = std::make_shared<Slider>(10, 100, 60);
        auto round = std::make_shared<CheckBox>("Round corners");

        // The rectangle follows the controls.
        auto rectangle = std::make_shared<scene::shape::Rectangle>();
        rectangle->widthProperty().bind(width->valueProperty());
        rectangle->heightProperty().bind(height->valueProperty());
        rectangle->arcWidthProperty().bind(Bindings::when(round->selectedProperty()).then(24.0).otherwise(0.0));
        rectangle->arcHeightProperty().bind(rectangle->arcWidthProperty());
        auto large = width->valueProperty().multiply(height->valueProperty())->greaterThan(10000);
        rectangle->fillProperty().bind(Bindings::createObjectBinding(
            [large] { return scene::paint::Paint(large->get() ? Color::INDIANRED : Color::STEELBLUE); }, *large));

        auto area = std::make_shared<Label>();
        area->textProperty().bind(Bindings::format("{:.0f} x {:.0f} = {:.0f}", width->valueProperty(), height->valueProperty(), width->valueProperty().multiply(height->valueProperty())));

        // Two fields with one text.
        auto first = std::make_shared<TextField>("Change either field"), second = std::make_shared<TextField>();
        second->textProperty().bindBidirectional(first->textProperty());

        // A listener gets the old and the new value.
        auto log = std::make_shared<Label>("The check box has not changed yet");
        round->selectedProperty().addListener([log](const auto&, bool before, bool now) { log->setText(std::format("selected: {} -> {}", before, now)); });

        auto grid = std::make_shared<scene::layout::GridPane>();
        grid->setHgap(10);
        grid->setVgap(8);
        grid->addRow(0, std::make_shared<Label>("Width"), width, first);
        grid->addRow(1, std::make_shared<Label>("Height"), height, second);
        grid->addRow(2, std::make_shared<Label>(""), round, log);
        auto space = std::make_shared<scene::layout::StackPane>(rectangle);
        space->setMinHeight(120);
        auto root = std::make_shared<scene::layout::VBox>(12, grid, area, space);
        root->setPadding(geometry::Insets(14));
        stage.setScene(std::make_shared<scene::Scene>(root, 480, 300));
        stage.setTitle("Bindings");
        stage.show();
    }
};

int main(int argc, char** argv) { return application::Application::launch<BindingsExample>(argc, argv); }
