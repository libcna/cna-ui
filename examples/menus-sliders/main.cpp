// SPDX-License-Identifier: MIT
// A menu bar, a context menu, tooltips, sliders and progress.
#include <CNAUI/application/Application.hpp>
#include <CNAUI/scene/control/Button.hpp>
#include <CNAUI/scene/control/ContextMenu.hpp>
#include <CNAUI/scene/control/MenuBar.hpp>
#include <CNAUI/scene/control/ProgressBar.hpp>
#include <CNAUI/scene/control/Separator.hpp>
#include <CNAUI/scene/control/Slider.hpp>
#include <CNAUI/scene/control/Tooltip.hpp>
#include <CNAUI/scene/layout/BorderPane.hpp>
#include <CNAUI/scene/layout/HBox.hpp>
#include <CNAUI/scene/layout/VBox.hpp>

using namespace cnaui;
using namespace cnaui::scene::control;
using namespace cnaui::scene::layout;
using scene::input::KeyCombination;

class MenusSliders : public application::Application
{
public:
    void start(stage::Stage& stage) override
    {
        auto status = std::make_shared<Label>("Press Ctrl+O or use the right mouse button.");
        const auto item = [status](const std::string& text, const char* key) {
            auto result = std::make_shared<MenuItem>(text);
            result->setAccelerator(KeyCombination::valueOf(key));
            result->setOnAction([status, text] { status->setText("Chosen: " + text); });
            return result;
        };
        auto quit = std::make_shared<MenuItem>("Quit");
        quit->setOnAction([&stage] { stage.close(); });
        auto recent = std::make_shared<Menu>("Recent", nullptr, std::make_shared<MenuItem>("notes.txt"), std::make_shared<MenuItem>("picture.png"));
        auto file = std::make_shared<Menu>("_File", nullptr, item("Open", "Ctrl+O"), item("Save", "Ctrl+S"), recent, std::make_shared<SeparatorMenuItem>(), quit);
        auto ticks = std::make_shared<CheckMenuItem>("Show ticks");
        ticks->setSelected(true);
        auto mirrored = std::make_shared<CheckMenuItem>("Right to left");
        mirrored->setAccelerator(KeyCombination::valueOf("Ctrl+R"));
        auto view = std::make_shared<Menu>("_View", nullptr, ticks, mirrored);

        auto slider = std::make_shared<Slider>(0, 100, 40);
        slider->showTickMarksProperty().bind(ticks->selectedProperty());
        slider->showTickLabelsProperty().bind(ticks->selectedProperty());
        auto bar = std::make_shared<ProgressBar>(0);
        auto ring = std::make_shared<ProgressIndicator>(0);
        for (ProgressIndicator* progress : {static_cast<ProgressIndicator*>(bar.get()), ring.get()})
            progress->progressProperty().bind(slider->valueProperty().divide(100));
        auto busy = std::make_shared<ProgressBar>();
        auto button = std::make_shared<Button>("Hover over me");
        button->setTooltip(std::make_shared<Tooltip>("A tooltip appears after a second."));
        button->setContextMenu(std::make_shared<ContextMenu>(item("Cut", "Ctrl+X"), item("Copy", "Ctrl+C")));

        auto content = std::make_shared<VBox>(12, slider, std::make_shared<HBox>(20, ring, bar, busy), std::make_shared<Separator>(), button);
        content->setPadding(geometry::Insets(16));
        auto root = std::make_shared<BorderPane>();
        root->setTop(std::make_shared<MenuBar>(file, view));
        root->setCenter(content);
        root->setBottom(status);
        BorderPane::setMargin(status, geometry::Insets(6, 16, 6, 16));
        auto scene = std::make_shared<scene::Scene>(root, 420, 280);
        mirrored->setOnAction([mirrored = mirrored.get(), scene = scene.get()] {
            scene->setNodeOrientation(mirrored->isSelected() ? geometry::NodeOrientation::RIGHT_TO_LEFT : geometry::NodeOrientation::INHERIT);
        });
        stage.setScene(scene);
        stage.setTitle("Menus and sliders");
        stage.show();
    }
};

int main(int argc, char** argv) { return application::Application::launch<MenusSliders>(argc, argv); }
