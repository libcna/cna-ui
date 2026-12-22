// SPDX-License-Identifier: MIT
// Drag and drop between two lists of cards. Ctrl copies. Files from a file manager can be dropped too.
#include <CNAUI/application/Application.hpp>
#include <CNAUI/scene/control/Label.hpp>
#include <CNAUI/scene/input/DragEvent.hpp>
#include <CNAUI/scene/layout/HBox.hpp>
#include <CNAUI/scene/layout/VBox.hpp>

using namespace cnaui;
using namespace cnaui::scene::input;
using scene::control::Label;
using scene::layout::VBox;

class DragAndDrop : public application::Application
{
public:
    void start(stage::Stage& stage) override
    {
        auto todo = column("To do"), done = column("Done");
        for (const char* text : {"Write the tests", "Drag this card", "Read a book"})
            todo->getChildren().add(card(text));
        done->getChildren().add(card("Get up"));
        auto root = std::make_shared<scene::layout::HBox>(12, todo, done);
        root->setPadding(geometry::Insets(12));
        stage.setScene(std::make_shared<scene::Scene>(root, 440, 300));
        stage.setTitle("Drag and drop");
        stage.show();
    }

private:
    static constexpr const char* normal = "-fx-background-color: #e9ecf0; -fx-background-radius: 8; -fx-padding: 10;";
    static constexpr const char* target = "-fx-background-color: #cfe3f7; -fx-background-radius: 8; -fx-padding: 10;";

    static std::shared_ptr<VBox> column(const std::string& title)
    {
        auto heading = std::make_shared<Label>(title);
        heading->setStyle("-fx-font-weight: bold;");
        auto result = std::make_shared<VBox>(8, heading);
        result->setStyle(normal);
        scene::layout::HBox::setHgrow(result, scene::layout::Priority::ALWAYS);
        result->setPrefWidth(200);

        VBox* self = result.get();
        result->setOnDragOver([self](DragEvent& e) {
            const auto* from = dynamic_cast<scene::Node*>(e.getGestureSource());
            if (from != nullptr && from->getParent() != self && e.getDragboard().hasString())
                e.acceptTransferModes(TransferMode::COPY_OR_MOVE);
            else if (e.getDragboard().hasFiles())
                e.acceptTransferModes(TransferMode::COPY);
            if (e.isAccepted())
                self->setStyle(target);
            e.consume();
        });
        result->setOnDragExited([self](DragEvent&) { self->setStyle(normal); });
        result->setOnDragDropped([self](DragEvent& e) {
            if (e.getDragboard().hasString())
                self->getChildren().add(card(e.getDragboard().getString()));
            for (const auto& file : e.getDragboard().getFiles())
                self->getChildren().add(card(file.filename().string()));
            e.setDropCompleted(true);
            e.consume();
        });
        return result;
    }

    static std::shared_ptr<Label> card(const std::string& text)
    {
        auto result = std::make_shared<Label>(text);
        result->setMaxWidth(1e6);
        result->setStyle("-fx-background-color: white; -fx-border-color: #b9c1ca; -fx-border-radius: 4; -fx-background-radius: 4; -fx-padding: 8;");
        Label* self = result.get();
        result->setOnDragDetected([self](MouseEvent& e) {
            // The first mode is the default. Shift asks for moving, Ctrl for copying.
            self->startDragAndDrop(e.isControlDown() ? TransferMode::COPY : TransferMode::MOVE).setContent(ClipboardContent().putString(self->getText()));
            self->setOpacity(0.5);
            e.consume();
        });
        result->setOnDragDone([self](DragEvent& e) {
            self->setOpacity(1);
            if (e.getTransferMode() == TransferMode::MOVE)
                dynamic_cast<VBox&>(*self->getParent()).getChildren().remove(self->shared_from_this());
        });
        return result;
    }
};

int main(int argc, char** argv) { return application::Application::launch<DragAndDrop>(argc, argv); }
