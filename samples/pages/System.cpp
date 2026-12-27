// SPDX-License-Identifier: MIT
// javafx.scene.image, javafx.stage, javafx.css and javafx.concurrent: images and snapshots, windows and popups, style sheets and
// pseudo-classes, work on another thread.
#include <chrono>
#include <format>
#include <thread>

#include <CNAUI/concurrent/Service.hpp>
#include <CNAUI/concurrent/Task.hpp>
#include <CNAUI/css/PseudoClass.hpp>
#include <CNAUI/scene/Group.hpp>
#include <CNAUI/scene/Scene.hpp>
#include <CNAUI/scene/control/CheckBox.hpp>
#include <CNAUI/scene/control/ProgressBar.hpp>
#include <CNAUI/scene/control/Slider.hpp>
#include <CNAUI/scene/image/ImageView.hpp>
#include <CNAUI/scene/image/WritableImage.hpp>
#include <CNAUI/scene/layout/StackPane.hpp>
#include <CNAUI/scene/paint/Color.hpp>
#include <CNAUI/scene/shape/Circle.hpp>
#include <CNAUI/scene/shape/Rectangle.hpp>
#include <CNAUI/stage/FileChooser.hpp>
#include <CNAUI/scene/control/PopupControl.hpp>
#include <CNAUI/stage/PopupWindow.hpp>
#include <CNAUI/stage/Screen.hpp>
#include <CNAUI/stage/Stage.hpp>

#include "Parts.hpp"
#include "Sample.hpp"

using namespace cnaui;
using namespace cnaui::scene;
using control::Label;
using paint::Color;
using samples::button;
using samples::group;
using samples::row;

namespace
{
    std::shared_ptr<image::WritableImage> picture()
    {
        auto made = std::make_shared<image::WritableImage>(160, 100);
        auto writer = made->getPixelWriter();
        for (int y = 0; y < 100; ++y)
            for (int x = 0; x < 160; ++x)
            {
                const bool ring = std::abs(std::hypot(x - 80, y - 50) - 30) < 6;
                writer->setColor(x, y, ring ? Color::GOLD : Color::hsb(x * 2.0, 0.5, 0.4 + y / 250.0));
            }
        return made;
    }
}

CNAUI_SAMPLE("javafx.scene.image", "ImageView",
             "An image made of pixels with a PixelWriter, shown by image views: at its size, fitted to a width with its ratio kept or not, smooth "
             "or not, and only a part of it through a viewport; a PixelReader reads it back, and a snapshot makes an image of any node.",
             [](samples::Context& context) -> NodePtr {
                 auto image = picture();
                 auto natural = std::make_shared<image::ImageView>(image);
                 auto fitted = std::make_shared<image::ImageView>(image);
                 fitted->setFitWidth(100);
                 fitted->setPreserveRatio(true);
                 auto stretched = std::make_shared<image::ImageView>(image);
                 stretched->setFitWidth(100);
                 stretched->setFitHeight(100);
                 auto rough = std::make_shared<image::ImageView>(image);
                 rough->setViewport(geometry::Rectangle2D(60, 30, 40, 40));
                 rough->setFitWidth(100);
                 rough->setPreserveRatio(true);
                 rough->setSmooth(false);
                 natural->setOnMouseClicked([&context, image](input::MouseEvent& e) {
                     const auto color = image->getPixelReader()->getColor(static_cast<int>(e.getX()), static_cast<int>(e.getY()));
                     context.log(std::format("pixel {:.0f},{:.0f} is {}", e.getX(), e.getY(), color.toString()));
                 });
                 auto source = std::make_shared<Group>(std::make_shared<shape::Rectangle>(90, 60, Color::LIGHTSTEELBLUE), std::make_shared<shape::Circle>(45, 30, 22, Color::TOMATO));
                 auto snapshot = std::make_shared<image::ImageView>();
                 return std::make_shared<layout::VBox>(
                     14, row({group("natural (click it)", {natural}), group("fitWidth, preserveRatio", {fitted}), group("fitWidth, fitHeight", {stretched}), group("viewport, not smooth", {rough})}, 16),
                     group("snapshot", {row({source, button("snapshot()", [source, snapshot, &context] {
                                                 snapshot->setImage(source->snapshot());
                                                 context.log(std::format("snapshot of {:.0f} by {:.0f}", snapshot->getImage()->getWidth(), snapshot->getImage()->getHeight()));
                                             }),
                                             snapshot},
                                            16)}));
             })

CNAUI_SAMPLE("javafx.stage", "Stage",
             "Windows: a second stage, owned by this one, modal or not and of each style; a popup that hides when the mouse is pressed elsewhere; "
             "the questions for files; the screens.",
             [](samples::Context& context) -> NodePtr {
                 const auto open = [&context](const char* name, stage::Modality modality, stage::StageStyle style) {
                     return button(name, [&context, name, modality, style] {
                         auto window = std::make_shared<stage::Stage>();
                         window->initOwner(&context.stage());
                         window->initModality(modality);
                         window->initStyle(style);
                         window->setTitle(name);
                         auto close = button("close", [raw = window.get()] { raw->close(); });
                         auto content = std::make_shared<layout::VBox>(10, std::make_shared<Label>(std::string("A stage: ") + name), close);
                         content->setPadding(geometry::Insets(16));
                         window->setScene(std::make_shared<Scene>(content, 280, 120));
                         window->setOnHidden([&context, window, name](auto&) { context.log(std::string(name) + ": hidden"); });
                         window->show();
                         context.log(std::string(name) + ": shown");
                     });
                 };
                 auto popupButton = std::make_shared<control::Button>("show a popup");
                 popupButton->setOnAction([&context, raw = popupButton.get()] {
                     auto popup = std::make_shared<stage::Popup>();
                     auto body = std::make_shared<layout::StackPane>(std::make_shared<Label>("A popup; press elsewhere to hide it"));
                     body->setStyle("-fx-background-color: #fff8dc; -fx-border-color: #b8860b; -fx-padding: 12;");
                     popup->getContent().add(body);
                     popup->setAutoHide(true);
                     popup->setOnHidden([&context, popup](auto&) { context.log("popup hidden"); });
                     const auto at = raw->localToScreen(raw->getLayoutBounds());
                     popup->show(*raw, at.getMinX(), at.getMaxY() + 4);
                 });
                 auto file = button("open a file…", [&context] {
                     auto chooser = std::make_shared<stage::FileChooser>();
                     chooser->setTitle("Open a text");
                     chooser->getExtensionFilters().addAll(stage::FileChooser::ExtensionFilter("Texts", "*.txt", "*.md"), stage::FileChooser::ExtensionFilter("All files", "*"));
                     chooser->showOpenDialog(&context.stage(), [&context, chooser](std::optional<stage::FileChooser::Path> path) {
                         context.log(path ? "chosen: " + path->string() : std::string("nothing chosen"));
                     });
                 });
                 auto screens = button("screens", [&context] {
                     for (const auto& screen : stage::Screen::getScreens())
                         context.log(std::format("screen {:.0f} by {:.0f}, visual {:.0f} by {:.0f}, {:.0f} dpi", screen.getBounds().getWidth(), screen.getBounds().getHeight(),
                                                 screen.getVisualBounds().getWidth(), screen.getVisualBounds().getHeight(), screen.getDpi()));
                 });
                 return std::make_shared<layout::VBox>(
                     12, group("Stage", {row({open("not modal", stage::Modality::NONE, stage::StageStyle::DECORATED), open("WINDOW_MODAL", stage::Modality::WINDOW_MODAL, stage::StageStyle::DECORATED),
                                              open("APPLICATION_MODAL", stage::Modality::APPLICATION_MODAL, stage::StageStyle::DECORATED),
                                              open("UTILITY", stage::Modality::NONE, stage::StageStyle::UTILITY), open("UNDECORATED", stage::Modality::NONE, stage::StageStyle::UNDECORATED)})}),
                     group("Popup", {popupButton}), group("FileChooser", {file}), group("Screen", {screens}));
             })

CNAUI_SAMPLE("javafx.css", "PseudoClass",
             "Style sheets: rules for style classes, ids and pseudo-classes, with looked-up colors; a pseudo-class of its own switched on and off "
             "from code; and the inline style of a node, which wins over the sheet.",
             [](samples::Context&) -> NodePtr {
                 static const css::PseudoClass urgent = css::PseudoClass::getPseudoClass("urgent");
                 auto root = std::make_shared<layout::VBox>(12);
                 root->getStylesheets().add("data:text/css,"
                                            ".sample-root { -accent: #1971c2; }"
                                            ".card { -fx-background-color: white; -fx-border-color: -accent; -fx-padding: 10; -fx-background-radius: 6; -fx-border-radius: 6; }"
                                            ".card:hover { -fx-background-color: #e7f5ff; }"
                                            ".card:urgent { -fx-border-color: #e03131; -fx-border-width: 3; }"
                                            "#special { -fx-font-weight: bold; }"
                                            ".card .label { -fx-text-fill: -accent; }");
                 root->getStyleClass().add("sample-root");
                 auto first = std::make_shared<layout::StackPane>(std::make_shared<Label>("a card (hover it)"));
                 first->getStyleClass().add("card");
                 auto second = std::make_shared<layout::StackPane>(std::make_shared<Label>("a card with the id special"));
                 second->getStyleClass().add("card");
                 second->getChildren().get(0)->setId("special");
                 auto third = std::make_shared<layout::StackPane>(std::make_shared<Label>("a card with an inline style"));
                 third->getStyleClass().add("card");
                 third->setStyle("-fx-background-color: #fff3bf;");
                 auto toggle = std::make_shared<control::CheckBox>("the first card is :urgent");
                 toggle->selectedProperty().addListener([raw = first.get()](const auto&, bool, bool now) { raw->pseudoClassStateChanged(urgent, now); });
                 root->getChildren().addAll(first, second, third, toggle);
                 return root;
             })

CNAUI_SAMPLE("javafx.concurrent", "Task",
             "Work on another thread: a Task reports its progress and message to the UI thread, can be cancelled, and ends SUCCEEDED, CANCELLED "
             "or FAILED; a Service makes a new task each time it is started again. The bar and the label watch it through Worker, the "
             "interface that Task and Service share.",
             [](samples::Context& context) -> NodePtr {
                 class Counting final : public concurrent::Task<int>
                 {
                 public:
                     explicit Counting(bool failing) : failing_(failing) {}

                 protected:
                     int call() override
                     {
                         for (int i = 1; i <= 20; ++i)
                         {
                             if (isCancelled())
                                 return i;
                             std::this_thread::sleep_for(std::chrono::milliseconds(100));
                             updateProgress(i, 20);
                             updateMessage(std::format("step {} of 20", i));
                             if (failing_ && i == 10)
                                 throw std::runtime_error("failed half way, as asked");
                         }
                         return 20;
                     }

                 private:
                     bool failing_;
                 };
                 struct State
                 {
                     std::shared_ptr<Counting> task;
                 };
                 auto root = std::make_shared<layout::VBox>(10);
                 auto state = samples::keep(*root, std::make_shared<State>());
                 auto bar = std::make_shared<control::ProgressBar>(0);
                 bar->setPrefWidth(300);
                 auto message = std::make_shared<Label>();
                 const auto start = [state, bar, message, &context](bool failing) {
                     if (state->task && state->task->isRunning())
                         return;
                     auto task = state->task = std::make_shared<Counting>(failing);
                     // The bar and the label watch the task as a Worker, as code that shows any work (a Task or a Service) does.
                     concurrent::Worker<int>& worker = *task;
                     bar->progressProperty().bind(worker.progressProperty());
                     message->textProperty().bind(worker.messageProperty());
                     task->stateProperty().addListener([&context](const auto&, auto, auto now) {
                         static const char* const names[] = {"READY", "SCHEDULED", "RUNNING", "SUCCEEDED", "CANCELLED", "FAILED"};
                         context.log(std::string("state ") + names[static_cast<int>(now)]);
                     });
                     task->setOnSucceeded([&context, raw = task.get()](auto&) { context.log(std::format("value {}", raw->getValue())); });
                     std::thread([task] { task->run(); }).detach();
                 };
                 root->getChildren().addAll(row({button("start", [start] { start(false); }), button("start, and fail half way", [start] { start(true); }),
                                                 button("cancel", [state] { if (state->task) state->task->cancel(); })}),
                                            bar, message);
                 return root;
             })

namespace
{
    /// A popup control of the program's own: a hint with a title and a text. Its skin makes the node it shows, styled by style classes.
    class Hint final : public control::PopupControl
    {
    public:
        Hint(std::string title, std::string text) : title_(std::move(title)), text_(std::move(text))
        {
            getStyleClass().add("hint");
            setAutoHide(true);
            setSkin(std::make_shared<Skin>(*this));
        }
        [[nodiscard]] const std::string& title() const { return title_; }
        [[nodiscard]] const std::string& text() const { return text_; }

    private:
        class Skin final : public control::PopupSkin
        {
        public:
            explicit Skin(Hint& hint) : PopupSkin(hint)
            {
                auto heading = std::make_shared<Label>(hint.title());
                heading->getStyleClass().add("hint-title");
                auto body = std::make_shared<Label>(hint.text());
                body->setWrapText(true);
                body->setMaxWidth(220);
                node_ = std::make_shared<layout::VBox>(4, heading, body);
                node_->getStyleClass().add("hint-body");
                // The sheet of the popup's content, which the style classes pick from.
                node_->getStylesheets().add("data:text/css,.hint-body%7B-fx-background-color:%23fff4e6;-fx-border-color:%23e8590c;-fx-padding:10;%7D"
                                            ".hint-title%7B-fx-font-weight:bold;-fx-text-fill:%23d9480f;%7D");
            }
            [[nodiscard]] NodePtr getNode() const override { return node_; }

        private:
            std::shared_ptr<layout::VBox> node_;
        };
        std::string title_, text_;
    };
}

CNAUI_SAMPLE("javafx.scene.control", "PopupControl",
             "A popup control of the program's own, as ContextMenu and Tooltip are: a PopupControl whose PopupSkin gives the node it shows, "
             "whose parts are styled by their style classes, with an id and limits of its size. Press elsewhere to hide it.",
             [](samples::Context& context) -> NodePtr {
                 auto root = std::make_shared<layout::VBox>(10);
                 const auto hint = [&context](const char* title, const char* text) {
                     auto shower = std::make_shared<control::Button>(title);
                     shower->setOnAction([&context, raw = shower.get(), title, text] {
                         auto popup = std::make_shared<Hint>(title, text);
                         popup->setId(std::string("hint-") + title);
                         popup->setMinWidth(160);
                         popup->setOnHidden([&context, popup](auto&) { context.log("hidden: " + popup->getId()); });
                         const auto at = raw->localToScreen(raw->getLayoutBounds());
                         popup->show(*raw, at.getMinX(), at.getMaxY() + 4);
                         context.log(std::format("shown: {}, pref {:.0f} by {:.0f}", popup->getId(), popup->prefWidth(-1), popup->prefHeight(-1)));
                     });
                     return shower;
                 };
                 root->getChildren().add(row({hint("Undo", "Takes back the last change. Ctrl+Z does the same."),
                                              hint("Redo", "Does again what Undo took back; it is gone once you change something else.")}));
                 return root;
             })
