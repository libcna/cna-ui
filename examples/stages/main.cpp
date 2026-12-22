// SPDX-License-Identifier: MIT
// Stages as native windows: an undecorated primary stage with a title bar of its own that moves it, a modal
// dialog that is larger than its owner, in the middle of the monitor, and a list that reaches beyond its window.
#include <format>

#include <CNAUI/application/Application.hpp>
#include <CNAUI/application/Platform.hpp>
#include <CNAUI/scene/control/Button.hpp>
#include <CNAUI/scene/control/ComboBox.hpp>
#include <CNAUI/scene/control/Label.hpp>
#include <CNAUI/scene/control/TextField.hpp>
#include <CNAUI/scene/image/WritableImage.hpp>
#include <CNAUI/scene/layout/BorderPane.hpp>
#include <CNAUI/scene/layout/HBox.hpp>
#include <CNAUI/scene/layout/VBox.hpp>
#include <CNAUI/stage/Screen.hpp>

using namespace cnaui;
using namespace cnaui::scene::control;
using namespace cnaui::scene::layout;
using scene::input::MouseEvent;
using stage::Modality;
using stage::Stage;
using stage::StageStyle;

class Stages : public application::Application
{
public:
    void start(Stage& stage) override
    {
        const auto status = std::make_shared<Label>();
        const auto report = [&stage, status = status.get()] { status->setText(std::format("at {:.0f}, {:.0f}", stage.getX(), stage.getY())); };
        stage.xProperty().subscribe(report);
        stage.yProperty().subscribe(report);

        auto create = std::make_shared<Button>("Create an account...");
        create->setOnAction([this, &stage] { dialog(stage); });
        // Its list is longer than the window: it is shown beyond the edge, in a native window of its own.
        auto language = std::make_shared<ComboBox<std::string>>();
        language->getItems().addAll("Čeština", "Dansk", "Deutsch", "English", "Español", "Français", "Italiano", "Nederlands", "Polski", "Português");
        language->setValue("English");
        auto content = std::make_shared<VBox>(8, std::make_shared<Label>("Sign in"), std::make_shared<HBox>(8, std::make_shared<TextField>(), language), create, status);
        content->setPadding(geometry::Insets(10));

        auto root = std::make_shared<BorderPane>();
        root->setTop(titleBar(stage, "Stages"));
        root->setCenter(content);
        root->setStyle("-fx-border-color: #4a6fa5; -fx-border-width: 1;");
        stage.initStyle(StageStyle::UNDECORATED);
        stage.setTitle("Stages");
        stage.getIcons().add(icon());
        stage.setScene(std::make_shared<scene::Scene>(root, 336, 168));
        stage.show();
    }

private:
    /// A bar that moves its stage when it is dragged, and closes it.
    static scene::NodePtr titleBar(Stage& stage, const std::string& title)
    {
        auto close = std::make_shared<Button>("x");
        close->setOnAction([&stage] { stage.close(); });
        auto space = std::make_shared<Region>();
        HBox::setHgrow(space, Priority::ALWAYS);
        auto bar = std::make_shared<HBox>(6, std::make_shared<Label>(title), space, close);
        bar->setAlignment(geometry::Pos::CENTER_LEFT);
        bar->setPadding(geometry::Insets(3, 3, 3, 8));
        bar->setStyle("-fx-background-color: #4a6fa5;");
        const auto grip = std::make_shared<geometry::Point2D>();
        bar->setOnMousePressed([&stage, grip](MouseEvent& e) { *grip = {stage.getX() - e.getScreenX(), stage.getY() - e.getScreenY()}; });
        bar->setOnMouseDragged([&stage, grip](MouseEvent& e) {
            stage.setX(e.getScreenX() + grip->getX());
            stage.setY(e.getScreenY() + grip->getY());
        });
        return bar;
    }

    /// A picture for task bars: a blue square with a lighter one inside.
    static std::shared_ptr<scene::image::Image> icon()
    {
        auto image = std::make_shared<scene::image::WritableImage>(32, 32);
        for (int y = 0; y < 32; ++y)
            for (int x = 0; x < 32; ++x)
                image->getPixelWriter()->setArgb(x, y, x > 7 && x < 24 && y > 7 && y < 24 ? 0xFFBFD4F2U : 0xFF4A6FA5U);
        return image;
    }

    void dialog(Stage& owner)
    {
        dialog_ = std::make_unique<Stage>(StageStyle::UNDECORATED);
        Stage& stage = *dialog_;
        stage.initOwner(&owner);
        stage.initModality(Modality::APPLICATION_MODAL);
        auto name = std::make_shared<TextField>();
        name->setPromptText("Name");
        const auto screen = stage::Screen::getPrimary().getVisualBounds();
        auto content = std::make_shared<VBox>(8, std::make_shared<Label>(std::format("The monitor has {:.0f} x {:.0f}.", screen.getWidth(), screen.getHeight())), name);
        content->setPadding(geometry::Insets(10));
        auto root = std::make_shared<BorderPane>();
        root->setTop(titleBar(stage, "Create an account"));
        root->setCenter(content);
        root->setStyle("-fx-border-color: #4a6fa5; -fx-border-width: 1;");
        stage.setScene(std::make_shared<scene::Scene>(root, 448, 366));
        stage.show();
        stage.centerOnScreen();
    }
    std::unique_ptr<Stage> dialog_;
};

int main(int argc, char** argv) { return application::Application::launch<Stages>(argc, argv); }
