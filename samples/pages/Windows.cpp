// SPDX-License-Identifier: MIT
// More of javafx.stage and javafx.application: the events of a window and a close request that asks first, the anchor of a popup, the
// question for a directory; the parameters, host services and conditional features of the application.
#include <format>

#include <CNAUI/application/Application.hpp>
#include <CNAUI/application/Platform.hpp>
#include <CNAUI/collections/FXCollections.hpp>
#include <CNAUI/scene/Scene.hpp>
#include <CNAUI/scene/control/CheckBox.hpp>
#include <CNAUI/scene/control/ChoiceBox.hpp>
#include <CNAUI/scene/layout/StackPane.hpp>
#include <CNAUI/stage/DirectoryChooser.hpp>
#include <CNAUI/stage/Popup.hpp>
#include <CNAUI/stage/Stage.hpp>

#include "Parts.hpp"
#include "Sample.hpp"

using namespace cnaui;
using namespace cnaui::scene;
using control::Label;
using samples::button;
using samples::group;
using samples::row;

CNAUI_SAMPLE("javafx.stage", "WindowEvent",
             "A window tells WINDOW_SHOWING, SHOWN, HIDING and HIDDEN; closing it sends WINDOW_CLOSE_REQUEST first, and a handler that consumes "
             "it keeps the window open (here, while the check box asks so). A popup is placed by the corner its AnchorLocation names. A "
             "DirectoryChooser asks for a directory.",
             [](samples::Context& context) -> NodePtr {
                 auto keepOpen = std::make_shared<control::CheckBox>("refuse to close the second window");
                 auto open = button("open a second window", [&context, keepOpen] {
                     auto window = std::make_shared<stage::Stage>();
                     window->setTitle("second window");
                     window->initOwner(&context.stage());
                     auto close = button("close", [raw = window.get()] { raw->fireEvent(stage::WindowEvent(*raw, stage::WindowEvent::WINDOW_CLOSE_REQUEST)); });
                     window->setScene(std::make_shared<Scene>(std::make_shared<layout::StackPane>(close), 260, 100));
                     for (const auto* type : {&stage::WindowEvent::WINDOW_SHOWING, &stage::WindowEvent::WINDOW_SHOWN, &stage::WindowEvent::WINDOW_HIDING, &stage::WindowEvent::WINDOW_HIDDEN})
                         window->addEventHandler(*type, [&context](stage::WindowEvent& e) { context.log(std::string(e.getEventType().getName())); });
                     window->setOnCloseRequest([&context, keepOpen](stage::WindowEvent& e) {
                         context.log(std::string("WINDOW_CLOSE_REQUEST") + (keepOpen->isSelected() ? ", consumed: the window stays" : ""));
                         if (keepOpen->isSelected())
                             e.consume();
                     });
                     window->setOnHidden([window](stage::WindowEvent&) {}); // keeps the window until it is hidden
                     window->show();
                 });
                 auto anchor = std::make_shared<control::ChoiceBox<std::string>>(
                     collections::FXCollections::observableArrayList<std::string>("WINDOW_TOP_LEFT", "WINDOW_TOP_RIGHT", "WINDOW_BOTTOM_LEFT", "WINDOW_BOTTOM_RIGHT"));
                 anchor->setValue("WINDOW_TOP_LEFT");
                 auto popupButton = button("show a popup anchored at this button's corner", [] {});
                 popupButton->setOnAction([anchor, raw = popupButton.get()](event::ActionEvent&) {
                     auto popup = std::make_shared<stage::Popup>();
                     auto content = std::make_shared<layout::StackPane>(std::make_shared<Label>("anchored here"));
                     content->setStyle("-fx-background-color: #fff3bf; -fx-border-color: #f08c00; -fx-padding: 12;");
                     popup->getContent().add(content);
                     popup->setAutoHide(true);
                     const auto& name = anchor->getValue();
                     using A = stage::PopupWindow::AnchorLocation;
                     popup->setAnchorLocation(name == "WINDOW_TOP_RIGHT" ? A::WINDOW_TOP_RIGHT : name == "WINDOW_BOTTOM_LEFT" ? A::WINDOW_BOTTOM_LEFT : name == "WINDOW_BOTTOM_RIGHT" ? A::WINDOW_BOTTOM_RIGHT : A::WINDOW_TOP_LEFT);
                     const auto at = raw->localToScreen(raw->getLayoutBounds());
                     popup->show(*raw, at.getMinX(), at.getMinY());
                 });
                 auto directory = button("choose a directory", [&context] {
                     auto chooser = std::make_shared<stage::DirectoryChooser>();
                     chooser->setTitle("A directory for the samples");
                     chooser->showDialog(&context.stage(), [&context, chooser](std::optional<std::filesystem::path> path) { context.log(path ? "chose " + path->string() : std::string("chose nothing")); });
                 });
                 return std::make_shared<layout::VBox>(12, group("WindowEvent", {keepOpen, open}), group("PopupWindow.AnchorLocation", {anchor, popupButton}), group("DirectoryChooser", {directory}));
             })

CNAUI_SAMPLE("javafx.application", "HostServices",
             "What the application knows of where it runs: the parameters it was started with (raw, named --name=value, unnamed), the code "
             "and document base of its host services and how they resolve an address, and which conditional features the platform has.",
             [](samples::Context& context) -> NodePtr {
                 auto parameters = button("Parameters", [&context] {
                     const auto& p = context.application().getParameters();
                     std::string raw, unnamed, named;
                     for (const auto& each : p.getRaw())
                         raw += " '" + each + "'";
                     for (const auto& each : p.getUnnamed())
                         unnamed += " '" + each + "'";
                     for (const auto& [key, value] : p.getNamed())
                         named += " " + key + "=" + value;
                     context.log("raw:" + raw);
                     context.log("unnamed:" + unnamed);
                     context.log("named:" + named);
                 });
                 auto services = button("HostServices", [&context] {
                     const auto& host = context.application().getHostServices();
                     context.log("code base: " + host.getCodeBase());
                     context.log("document base: " + host.getDocumentBase());
                     context.log("resolveURI(document base, \"images/a.png\"): " + host.resolveURI(host.getDocumentBase(), "images/a.png"));
                 });
                 auto features = button("ConditionalFeature", [&context] {
                     using F = application::ConditionalFeature;
                     const std::pair<const char*, F> all[] = {{"GRAPHICS", F::GRAPHICS}, {"CONTROLS", F::CONTROLS}, {"MEDIA", F::MEDIA}, {"WEB", F::WEB}, {"SWT", F::SWT}, {"SWING", F::SWING},
                                                              {"FXML", F::FXML}, {"SCENE3D", F::SCENE3D}, {"EFFECT", F::EFFECT}, {"SHAPE_CLIP", F::SHAPE_CLIP}, {"INPUT_METHOD", F::INPUT_METHOD},
                                                              {"TRANSPARENT_WINDOW", F::TRANSPARENT_WINDOW}, {"UNIFIED_WINDOW", F::UNIFIED_WINDOW}, {"TWO_LEVEL_FOCUS", F::TWO_LEVEL_FOCUS},
                                                              {"VIRTUAL_KEYBOARD", F::VIRTUAL_KEYBOARD}, {"INPUT_TOUCH", F::INPUT_TOUCH}, {"INPUT_MULTITOUCH", F::INPUT_MULTITOUCH},
                                                              {"INPUT_POINTER", F::INPUT_POINTER}};
                     std::string yes, no;
                     for (const auto& [name, feature] : all)
                         (application::Platform::isSupported(feature) ? yes : no) += std::string(" ") + name;
                     context.log("supported:" + yes);
                     context.log("not supported:" + no);
                 });
                 return std::make_shared<layout::VBox>(10, row({parameters, services, features}),
                                                       std::make_shared<Label>("Start the samples with, for example, --page=Button extra to see named and unnamed parameters."));
             })
