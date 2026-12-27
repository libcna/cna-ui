// SPDX-License-Identifier: MIT
// A dialog put together from its DialogPane: buttons of the program's own with their ButtonData, details that expand, a graphic, a
// button refused while the input is wrong, and the DialogEvent of each step.
#include <format>

#include <CNAUI/scene/control/ButtonType.hpp>
#include <CNAUI/scene/control/CheckBox.hpp>
#include <CNAUI/scene/control/Dialog.hpp>
#include <CNAUI/scene/control/DialogPane.hpp>
#include <CNAUI/scene/control/TextArea.hpp>
#include <CNAUI/scene/control/TextField.hpp>
#include <CNAUI/scene/paint/Color.hpp>
#include <CNAUI/scene/shape/Circle.hpp>

#include "Parts.hpp"
#include "Sample.hpp"

using namespace cnaui;
using namespace cnaui::scene;
using namespace cnaui::scene::control;
using samples::button;
using samples::group;

CNAUI_SAMPLE("javafx.scene.control", "DialogPane",
             "A dialog made from its DialogPane: buttons of the program's own placed by their ButtonData (Save, Don't save, Cancel, Help), a "
             "graphic, details that expand, and Save refused by a filter on its button while the name is empty. Each DialogEvent is logged; "
             "a close request can be consumed, and the result comes from a converter.",
             [](samples::Context& context) -> NodePtr {
                 auto refuseClosing = std::make_shared<CheckBox>("consume the close request (the window's close box)");
                 auto open = button("open the dialog", [&context, refuseClosing] {
                     const ButtonType save("Save", ButtonBar::ButtonData::OK_DONE), discard("Don't save", ButtonBar::ButtonData::NO),
                         help("Help", ButtonBar::ButtonData::HELP);
                     auto dialog = std::make_shared<Dialog<std::string>>();
                     dialog->setTitle("Save the notes?");
                     auto pane = dialog->getDialogPane();
                     pane->setHeaderText("The notes have changed.");
                     pane->setGraphic(std::make_shared<shape::Circle>(14, paint::Color::web("#fab005")));
                     auto name = std::make_shared<TextField>();
                     name->setPromptText("a name for the file");
                     pane->setContent(name);
                     auto details = std::make_shared<TextArea>("3 lines added\n1 line removed\nlast saved an hour ago");
                     details->setPrefRowCount(3);
                     pane->setExpandableContent(details);
                     pane->getButtonTypes().addAll(save, discard, ButtonType::CANCEL, help);
                     if (auto saveButton = pane->lookupButton(save))
                         saveButton->addEventFilter(event::ActionEvent::ACTION, [name, &context](event::ActionEvent& e) {
                             if (name->getText().empty())
                             {
                                 context.log("Save refused: no name");
                                 e.consume();
                             }
                         });
                     dialog->setResultConverter([save, discard, name](const std::optional<ButtonType>& pressed) -> std::optional<std::string> {
                         if (!pressed)
                             return std::nullopt;
                         if (*pressed == save)
                             return "saved as " + name->getText();
                         return *pressed == discard ? std::optional<std::string>("not saved") : std::nullopt;
                     });
                     for (const auto* type : {&DialogEvent::DIALOG_SHOWING, &DialogEvent::DIALOG_SHOWN, &DialogEvent::DIALOG_HIDING})
                         dialog->addEventHandler(*type, [&context](DialogEvent& e) { context.log(std::string(e.getEventType().getName())); });
                     dialog->setOnCloseRequest([&context, refuseClosing](DialogEvent& e) {
                         context.log(std::string("DIALOG_CLOSE_REQUEST") + (refuseClosing->isSelected() ? ", consumed" : ""));
                         if (refuseClosing->isSelected())
                             e.consume();
                     });
                     dialog->setOnHidden([&context, dialog](DialogEvent&) {
                         context.log("DIALOG_HIDDEN, result: " + dialog->getResult().value_or("none"));
                     });
                     dialog->initOwner(&context.stage());
                     dialog->show();
                 });
                 return std::make_shared<layout::VBox>(10, refuseClosing, open);
             })
