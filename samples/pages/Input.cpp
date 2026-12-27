// SPDX-License-Identifier: MIT
// javafx.scene.input: the events of the mouse, the keyboard, the wheel and gestures, drag and drop, and the clipboard.
#include <format>

#include <CNAUI/scene/control/TextField.hpp>
#include <CNAUI/scene/input/Clipboard.hpp>
#include <CNAUI/scene/input/ClipboardContent.hpp>
#include <CNAUI/scene/input/DragEvent.hpp>
#include <CNAUI/scene/input/InputEvents.hpp>
#include <CNAUI/scene/input/TransferMode.hpp>
#include <CNAUI/scene/layout/Pane.hpp>
#include <CNAUI/scene/layout/StackPane.hpp>
#include <CNAUI/scene/paint/Color.hpp>
#include <CNAUI/scene/shape/Circle.hpp>
#include <CNAUI/scene/shape/Rectangle.hpp>

#include "Parts.hpp"
#include "Sample.hpp"

using namespace cnaui;
using namespace cnaui::scene;
using namespace cnaui::scene::input;
using control::Label;
using paint::Color;
using samples::button;
using samples::group;
using samples::row;

namespace
{
    std::string buttonName(MouseButton button)
    {
        switch (button)
        {
        case MouseButton::PRIMARY:
            return "PRIMARY";
        case MouseButton::SECONDARY:
            return "SECONDARY";
        case MouseButton::MIDDLE:
            return "MIDDLE";
        default:
            return "other";
        }
    }
    std::string modifiers(const InputEvent& event)
    {
        std::string text;
        if (event.isShiftDown())
            text += " Shift";
        if (event.isControlDown())
            text += " Ctrl";
        if (event.isAltDown())
            text += " Alt";
        if (event.isMetaDown())
            text += " Meta";
        return text;
    }
}

CNAUI_SAMPLE("javafx.scene.input", "MouseEvent",
             "The events of the mouse over a node: entered and exited, pressed, released and clicked with the button, the click count and the "
             "modifiers, moved and dragged, and the position in the node, the scene and the screen; the wheel scrolls the circle larger.",
             [](samples::Context& context) -> NodePtr {
                 auto area = std::make_shared<layout::Pane>();
                 area->setPrefSize(420, 220);
                 area->setMaxSize(420, 220);
                 area->setStyle("-fx-background-color: #eef4fb; -fx-border-color: #4a6fa5;");
                 auto circle = std::make_shared<shape::Circle>(210, 110, 40, Color::CORNFLOWERBLUE);
                 area->getChildren().add(circle);
                 auto where = std::make_shared<Label>("move the mouse over the area");
                 area->setOnMouseMoved([where](MouseEvent& e) {
                     where->setText(std::format("moved: in the area {:.0f},{:.0f}, in the scene {:.0f},{:.0f}, on the screen {:.0f},{:.0f}", e.getX(), e.getY(), e.getSceneX(), e.getSceneY(),
                                                e.getScreenX(), e.getScreenY()));
                 });
                 area->setOnMouseEntered([&context](MouseEvent&) { context.log("entered"); });
                 area->setOnMouseExited([&context](MouseEvent&) { context.log("exited"); });
                 area->setOnMousePressed([&context](MouseEvent& e) { context.log(std::format("pressed {}{}", buttonName(e.getButton()), modifiers(e))); });
                 area->setOnMouseReleased([&context](MouseEvent& e) { context.log(std::format("released {}", buttonName(e.getButton()))); });
                 area->setOnMouseClicked([&context](MouseEvent& e) { context.log(std::format("clicked {}, clickCount {}", buttonName(e.getButton()), e.getClickCount())); });
                 circle->setOnMouseDragged([circle](MouseEvent& e) {
                     circle->setCenterX(e.getX());
                     circle->setCenterY(e.getY());
                 });
                 circle->setCursor(Cursor::HAND);
                 area->setOnScroll([circle, &context](ScrollEvent& e) {
                     circle->setRadius(std::clamp(circle->getRadius() + e.getDeltaY() / 8, 10.0, 100.0));
                     context.log(std::format("scroll deltaY {:.0f}", e.getDeltaY()));
                 });
                 circle->hoverProperty().addListener([circle](const auto&, bool, bool now) { circle->setFill(now ? Color::ORANGE : Color::CORNFLOWERBLUE); });
                 return std::make_shared<layout::VBox>(8, area, where, std::make_shared<Label>("Drag the circle; hover changes its color; the wheel changes its size."));
             })

CNAUI_SAMPLE("javafx.scene.input", "KeyEvent",
             "The events of the keyboard reach the node with the focus: pressed and released with their key code, typed with the character; a "
             "filter on the way down sees them first and can consume them, as here the digits.",
             [](samples::Context& context) -> NodePtr {
                 auto field = std::make_shared<control::TextField>();
                 field->setPromptText("type here (digits are filtered out)");
                 field->addEventFilter(KeyEvent::KEY_TYPED, [&context](KeyEvent& e) {
                     if (!e.getCharacter().empty() && e.getCharacter()[0] >= '0' && e.getCharacter()[0] <= '9')
                     {
                         context.log("filter consumed '" + e.getCharacter() + "'");
                         e.consume();
                     }
                 });
                 field->setOnKeyPressed([&context](KeyEvent& e) { context.log(std::format("pressed {}{}", e.getCode().getName(), modifiers(e))); });
                 field->setOnKeyReleased([&context](KeyEvent& e) { context.log(std::format("released {}", e.getCode().getName())); });
                 field->setOnKeyTyped([&context](KeyEvent& e) { context.log("typed '" + e.getCharacter() + "'"); });
                 return std::make_shared<layout::VBox>(8, field);
             })

CNAUI_SAMPLE("javafx.scene.input", "DragEvent",
             "Drag and drop: a drag begins on a node (onDragDetected, startDragAndDrop with a Dragboard), passes over targets that accept it "
             "(onDragOver, entered and exited), is dropped (onDragDropped) and ends at its source (onDragDone) with the transfer mode. "
             "Ctrl copies instead of moving. Texts and files can also be dropped from other programs.",
             [](samples::Context& context) -> NodePtr {
                 const auto bin = [&context](const std::string& name) {
                     auto box = std::make_shared<layout::VBox>(6, std::make_shared<Label>(name));
                     box->setPrefSize(200, 200);
                     box->setPadding(geometry::Insets(8));
                     const std::string normal = "-fx-background-color: #f1f3f5; -fx-border-color: #868e96;";
                     box->setStyle(normal);
                     box->setOnDragOver([raw = box.get()](DragEvent& e) {
                         if (e.getGestureSource() != raw && (e.getDragboard().hasString() || e.getDragboard().hasFiles()))
                             e.acceptTransferModes(TransferMode::COPY_OR_MOVE);
                     });
                     box->setOnDragEntered([raw = box.get()](DragEvent&) { raw->setStyle("-fx-background-color: #d3f9d8; -fx-border-color: #2b8a3e;"); });
                     box->setOnDragExited([raw = box.get(), normal](DragEvent&) { raw->setStyle(normal); });
                     return box;
                 };
                 const auto card = [&context](const std::string& text) {
                     auto label = std::make_shared<Label>(text);
                     label->setStyle("-fx-background-color: white; -fx-border-color: #4a6fa5; -fx-padding: 4 8;");
                     label->setOnDragDetected([raw = label.get()](MouseEvent& e) {
                         raw->startDragAndDrop(e.isControlDown() ? TransferMode::COPY : TransferMode::MOVE).setContent(ClipboardContent().putString(raw->getText()));
                         e.consume();
                     });
                     label->setOnDragDone([raw = label.get(), &context](DragEvent& e) {
                         context.log(std::format("onDragDone: {}", e.getTransferMode() == TransferMode::MOVE ? "MOVE" : e.getTransferMode() == TransferMode::COPY ? "COPY" : "nothing"));
                         if (e.getTransferMode() == TransferMode::MOVE)
                             if (auto* parent = dynamic_cast<layout::Pane*>(raw->getParent()))
                                 parent->getChildren().remove(raw->shared_from_this());
                     });
                     return label;
                 };
                 auto left = bin("Left"), right = bin("Right");
                 for (const auto& box : {left, right})
                     box->setOnDragDropped([raw = box.get(), &context, card](DragEvent& e) {
                         if (e.getDragboard().hasString())
                         {
                             raw->getChildren().add(card(e.getDragboard().getString()));
                             context.log("onDragDropped: '" + e.getDragboard().getString() + "'");
                         }
                         for (const auto& file : e.getDragboard().getFiles())
                             raw->getChildren().add(card(file));
                         e.setDropCompleted(true);
                     });
                 left->getChildren().addAll(card("apple"), card("pear"), card("plum"));
                 return row({left, right}, 20);
             })

CNAUI_SAMPLE("javafx.scene.input", "Clipboard",
             "The system clipboard holds content in several formats, exchanged with other programs: put a text in it, read what is there, and "
             "see which formats it has; put content in several formats, one a DataFormat of the program's own, and list them.",
             [](samples::Context& context) -> NodePtr {
                 auto field = std::make_shared<control::TextField>("text for the clipboard");
                 return std::make_shared<layout::VBox>(10, field,
                                                       row({button("put the text", [field, &context] {
                                                                Clipboard::getSystemClipboard().setContent(ClipboardContent().putString(field->getText()));
                                                                context.log("put: '" + field->getText() + "'");
                                                            }),
                                                            button("read", [&context] {
                                                                auto& clipboard = Clipboard::getSystemClipboard();
                                                                context.log(clipboard.hasString() ? "string: '" + clipboard.getString() + "'" : std::string("no string"));
                                                                context.log(std::format("hasHtml {}, hasImage {}, hasFiles {}", clipboard.hasHtml(), clipboard.hasImage(), clipboard.hasFiles()));
                                                            }),
                                                            button("clear", [&context] {
                                                                Clipboard::getSystemClipboard().clear();
                                                                context.log("cleared");
                                                            })}),
                                                       row({button("put the text as HTML and in a format of our own", [field, &context] {
                                                                // A format of the program's own, which only this program understands, beside two standard ones.
                                                                static const DataFormat NOTE("application/x-cnaui-samples-note");
                                                                Clipboard::getSystemClipboard().setContent(ClipboardContent()
                                                                                                               .putString(field->getText())
                                                                                                               .putHtml("<b>" + field->getText() + "</b>")
                                                                                                               .put(NOTE, std::string("note: ") + field->getText()));
                                                                context.log("put three formats");
                                                            }),
                                                            button("list the formats", [&context] {
                                                                auto& clipboard = Clipboard::getSystemClipboard();
                                                                for (const DataFormat& format : clipboard.getContentTypes())
                                                                    context.log("DataFormat " + format.toString());
                                                                if (const auto note = DataFormat::lookupMimeType("application/x-cnaui-samples-note"); note && clipboard.hasContent(*note))
                                                                    context.log("our note: '" + std::any_cast<std::string>(clipboard.getContent(*note)) + "'");
                                                            })}));
             })
