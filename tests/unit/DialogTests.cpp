// SPDX-License-Identifier: MIT
// The expected behaviour was observed in JavaFX 21.
#include "UiFixture.hpp"

#include "CNAUI/scene/control/Alert.hpp"
#include "CNAUI/scene/control/Button.hpp"
#include "CNAUI/scene/control/ChoiceDialog.hpp"
#include "CNAUI/scene/control/ContextMenu.hpp"
#include "CNAUI/scene/control/MenuItem.hpp"
#include "CNAUI/scene/control/TextInputDialog.hpp"
#include "CNAUI/scene/layout/VBox.hpp"

using namespace cnaui::scene;
using namespace cnaui::scene::control;
using namespace cnaui::scene::layout;

class Dialogs : public cnaui::test::UiTest
{
protected:
    void SetUp() override { show(std::make_shared<VBox>(std::make_shared<Button>("behind")), 500, 400); }
    static std::shared_ptr<Button> button(const DialogBase& dialog, const ButtonType& type) { return std::dynamic_pointer_cast<Button>(dialog.getDialogPane()->lookupButton(type)); }
    static void watch(DialogBase& dialog, std::string& log)
    {
        dialog.setOnShowing([&](DialogEvent&) { log += "showing "; });
        dialog.setOnShown([&](DialogEvent&) { log += "shown "; });
        dialog.setOnHiding([&](DialogEvent&) { log += "hiding "; });
        dialog.setOnCloseRequest([&](DialogEvent&) { log += "request "; });
        dialog.setOnHidden([&](DialogEvent&) { log += "hidden "; });
    }
};

TEST_F(Dialogs, AlertWithButtons)
{
    Alert alert(Alert::AlertType::CONFIRMATION, "Content?");
    EXPECT_EQ(alert.getTitle(), "Confirmation");
    EXPECT_EQ(alert.getHeaderText(), "Confirmation");
    std::string log;
    watch(alert, log);
    alert.show();
    frame();
    EXPECT_EQ(log, "showing shown ");
    EXPECT_NEAR(alert.getDialogPane()->getWidth(), 360, 1);
    const auto ok = button(alert, ButtonType::OK), cancel = button(alert, ButtonType::CANCEL);
    EXPECT_TRUE(ok->isFocused());
    EXPECT_TRUE(ok->isDefaultButton());
    EXPECT_TRUE(cancel->isCancelButton());
    EXPECT_EQ(ok->getWidth(), 85);
    EXPECT_EQ(cancel->getWidth(), 85);
    EXPECT_EQ(ok->localToScreen(ok->getLayoutBounds()).getMinX() - cancel->localToScreen(cancel->getLayoutBounds()).getMinX(), 95);
    type(KeyCode::ESCAPE);
    EXPECT_FALSE(alert.isShowing());
    EXPECT_EQ(alert.getResult(), ButtonType::CANCEL);
    EXPECT_EQ(log, "showing shown hiding request hidden ");
    alert.show();
    EXPECT_EQ(alert.getResult(), std::nullopt);
    frame();
    click(*ok);
    EXPECT_EQ(alert.getResult(), ButtonType::OK);
    // The button can be stopped, and so can the closing.
    alert.show();
    {
        const cnaui::util::ScopedSubscription veto(ok->addEventFilter(cnaui::event::ActionEvent::ACTION, [](cnaui::event::ActionEvent& event) { event.consume(); }));
        ok->fire();
        EXPECT_TRUE(alert.isShowing());
    }
    alert.setOnCloseRequest([](DialogEvent& event) { event.consume(); });
    ok->fire();
    EXPECT_TRUE(alert.isShowing());
    alert.setOnCloseRequest(nullptr);
    alert.close();
    EXPECT_FALSE(alert.isShowing());
    alert.setAlertType(Alert::AlertType::ERROR);
    EXPECT_EQ(alert.getHeaderText(), "Error");
    EXPECT_EQ(alert.getButtonTypes().size(), 1);
}

TEST_F(Dialogs, ClosingWithoutButton)
{
    Alert single(Alert::AlertType::WARNING);
    single.show();
    single.close();
    EXPECT_FALSE(single.isShowing());
    EXPECT_EQ(single.getResult(), std::nullopt);

    Alert question(Alert::AlertType::NONE, "?", {ButtonType::YES, ButtonType::OK});
    question.show();
    question.close(); // no button means "no"
    EXPECT_TRUE(question.isShowing());
    type(KeyCode::ESCAPE);
    EXPECT_TRUE(question.isShowing());
    question.setResult(ButtonType::YES);
    EXPECT_FALSE(question.isShowing());
    EXPECT_EQ(question.getResult(), ButtonType::YES);

    const ButtonType mine("Mine"), same("Mine");
    EXPECT_NE(mine, same);
    Dialog<std::string> dialog;
    dialog.getDialogPane()->getButtonTypes().addAll(mine, ButtonType::CANCEL);
    dialog.setResultConverter([&](const std::optional<ButtonType>& used) { return used == mine ? std::optional<std::string>("yes") : std::nullopt; });
    dialog.show();
    button(dialog, mine)->fire();
    EXPECT_EQ(dialog.getResult(), "yes");
    dialog.show();
    dialog.close();
    EXPECT_EQ(dialog.getResult(), std::nullopt);
    EXPECT_THROW((void)dialog.showAndWait(), std::logic_error); // needs an application with a loop
    EXPECT_FALSE(dialog.isShowing());
}

TEST_F(Dialogs, Input)
{
    TextInputDialog text("default");
    text.setContentText("Name:");
    text.show();
    frame();
    EXPECT_TRUE(text.getEditor()->isFocused());
    type("typed");
    type(KeyCode::ENTER);
    EXPECT_FALSE(text.isShowing());
    EXPECT_NE(text.getResult()->find("typed"), std::string::npos);
    text.show();
    type(KeyCode::ESCAPE);
    EXPECT_EQ(text.getResult(), std::nullopt);

    ChoiceDialog<std::string> choice("b", {"a", "b", "c"});
    choice.show();
    frame();
    type(KeyCode::DOWN);
    button(choice, ButtonType::OK)->fire();
    EXPECT_EQ(choice.getResult(), "c");
}

TEST_F(Dialogs, DetailsAndButtonOrder)
{
    Alert alert(Alert::AlertType::INFORMATION, "text");
    alert.getDialogPane()->setExpandableContent(std::make_shared<Label>("more\nmore\nmore"));
    alert.show();
    frame();
    const double height = alert.getHeight();
    click(*alert.getDialogPane()->lookup(".details-button"));
    frame();
    EXPECT_TRUE(alert.getDialogPane()->isExpanded());
    EXPECT_GT(alert.getHeight(), height + 40);
    alert.close();

    auto bar = std::make_shared<ButtonBar>(ButtonBar::BUTTON_ORDER_WINDOWS);
    const auto yes = std::make_shared<Button>("Yes"), help = std::make_shared<Button>("Help"), left = std::make_shared<Button>("Left"), wide = std::make_shared<Button>("A very long text on it");
    ButtonBar::setButtonData(yes, ButtonBar::ButtonData::YES);
    ButtonBar::setButtonData(help, ButtonBar::ButtonData::HELP);
    ButtonBar::setButtonData(left, ButtonBar::ButtonData::LEFT);
    ButtonBar::setButtonData(wide, ButtonBar::ButtonData::NO);
    ButtonBar::setButtonUniformSize(wide, false);
    bar->getButtons().addAll(help, wide, yes, left);
    show(std::make_shared<VBox>(bar), 500, 300);
    EXPECT_EQ(left->getLayoutX(), 0);
    EXPECT_LT(yes->getLayoutX(), wide->getLayoutX());
    EXPECT_LT(wide->getLayoutX(), help->getLayoutX());
    EXPECT_NEAR(help->getLayoutX() + help->getWidth(), 500, 1);
    EXPECT_EQ(yes->getWidth(), 85);
    EXPECT_GT(wide->getWidth(), 100);
}

TEST_F(Dialogs, ButtonsAndChoicesAsArguments)
{
    show(std::make_shared<cnaui::scene::layout::Pane>(), 300, 200);
    Alert alert(Alert::AlertType::CONFIRMATION, "Remove?", ButtonType::YES, ButtonType::NO);
    EXPECT_EQ(alert.getButtonTypes().size(), 2);
    EXPECT_EQ(alert.getButtonTypes().get(1), ButtonType::NO);
    ChoiceDialog<std::string> choice("b", "a", "b", "c");
    EXPECT_EQ(choice.getItems().size(), 3);
    EXPECT_EQ(choice.getSelectedItem(), "b");
}

TEST_F(Dialogs, SharedDialogLivesWhileItIsShown)
{
    show(std::make_shared<cnaui::scene::layout::Pane>(), 300, 200);
    std::weak_ptr<Alert> weak;
    {
        auto alert = std::make_shared<Alert>(Alert::AlertType::INFORMATION, "Done");
        weak = alert;
        alert->show();
    }
    frame();
    ASSERT_FALSE(weak.expired());
    EXPECT_TRUE(weak.lock()->isShowing());
    weak.lock()->close();
    frame();
    frame();
    EXPECT_TRUE(weak.expired());
}

TEST_F(Dialogs, GraphicBesideTheContentWithoutAHeader) // as seen in JavaFX 21
{
    show(std::make_shared<cnaui::scene::layout::Pane>(), 400, 300);
    Alert alert(Alert::AlertType::CONFIRMATION, "Remove?");
    alert.show();
    frame();
    const auto pane = alert.getDialogPane();
    ASSERT_TRUE(pane->lookup(".header-panel"));
    EXPECT_TRUE(pane->lookup(".header-panel")->lookup(".alert-icon"));
    const double withHeader = pane->getHeight();
    alert.setHeaderText("");
    frame();
    EXPECT_FALSE(pane->lookup(".header-panel"));
    const auto icon = pane->lookup(".alert-icon");
    const auto content = pane->lookup(".content");
    ASSERT_TRUE(icon);
    ASSERT_TRUE(content);
    EXPECT_EQ(icon->getBoundsInLocal().getWidth(), 48);
    EXPECT_LE(icon->localToScene(icon->getBoundsInLocal()).getMaxX(), content->localToScene(content->getBoundsInLocal()).getMinX());
    EXPECT_LT(pane->getHeight(), withHeader);
    Alert plain(Alert::AlertType::NONE, "Nothing", ButtonType::OK);
    plain.show();
    frame();
    EXPECT_FALSE(plain.getDialogPane()->lookup(".alert-icon"));
}

TEST_F(Dialogs, AppearInTheMiddleOfTheirOwner) // JavaFX 21: an alert of 360 x 153 over a stage of 400 x 300 at 120, 90 is at 140, 164
{
    show(std::make_shared<cnaui::scene::layout::Pane>(), 400, 300);
    Alert alert(Alert::AlertType::INFORMATION, "Hello");
    alert.initOwner(&stage);
    alert.show();
    frame();
    EXPECT_EQ(alert.getX(), std::round(stage.getX() + (stage.getWidth() - alert.getWidth()) / 2));
    EXPECT_EQ(alert.getY(), std::round(stage.getY() + (stage.getHeight() - alert.getHeight()) / 2));
    alert.close();
    Alert placed(Alert::AlertType::INFORMATION, "Hello");
    placed.initOwner(&stage);
    placed.setX(10);
    placed.setY(20);
    placed.show();
    frame();
    EXPECT_EQ(placed.getX(), 10);
    EXPECT_EQ(placed.getY(), 20);
}

#include <format>

// Buttons, titles and results of dialogs as in JavaFX 21 on Linux (tools/javafx-probes/DialogLab.java): the order
// of the buttons from left to right, `*` for the default button and `^` for one that cancels, the node with the focus,
// and what Enter, Escape and the space bar give.
namespace
{
    std::string named(const std::optional<ButtonType>& type)
    {
        if (!type)
            return "null";
        static const char* const data[] = {"LEFT", "RIGHT", "HELP", "HELP_2", "YES", "NO", "NEXT_FORWARD", "BACK_PREVIOUS", "FINISH", "APPLY", "CANCEL_CLOSE", "OK_DONE", "OTHER", "BIG_GAP", "SMALL_GAP"};
        return type->getText() + "(" + data[type->getButtonData().ordinal()] + ")";
    }
}

class DialogsLikeJavaFX : public Dialogs
{
protected:
    /// What a dialog shows, and what three keys give; the dialog is made anew for each key.
    template <typename Make, typename Result>
    std::string tried(Make make, Result result)
    {
        std::string text;
        for (const KeyCode key : {KeyCode::ENTER, KeyCode::ESCAPE, KeyCode::SPACE})
        {
            auto dialog = make();
            dialog->show();
            frame();
            if (text.empty())
            {
                std::vector<std::shared_ptr<Button>> buttons;
                if (const auto bar = dialog->getDialogPane()->lookup(".button-bar"))
                    for (const auto& node : bar->lookupAll(".button"))
                        if (auto button = std::dynamic_pointer_cast<Button>(node))
                            buttons.push_back(button);
                std::ranges::sort(buttons, {}, [](const auto& button) { return button->localToScene(Point2D(0, 0)).getX(); });
                text = "[";
                for (std::size_t i = 0; i < buttons.size(); ++i)
                    text += (i > 0 ? " " : "") + buttons[i]->getText() + (buttons[i]->isDefaultButton() ? "*" : "") + (buttons[i]->isCancelButton() ? "^" : "");
                const auto* owner = dialog->getDialogPane()->getScene() != nullptr ? dialog->getDialogPane()->getScene()->getFocusOwner() : nullptr;
                const auto* labeled = dynamic_cast<const Labeled*>(owner);
                text += "] title '" + dialog->getTitle() + "' header '" + dialog->getHeaderText() + "' focus " + (labeled != nullptr ? labeled->getText() : owner != nullptr ? "other" : "null") + ":";
            }
            type(key);
            frame();
            text += std::string(" ") + (key == KeyCode::ENTER ? "Enter" : key == KeyCode::ESCAPE ? "Escape" : "Space") + "=" + (dialog->isShowing() ? "open" : result(*dialog));
            if (dialog->isShowing())
                dialog->getDialogPane()->getScene()->getWindow()->hide();
            frame();
        }
        return text;
    }
    std::string alert(Alert::AlertType type, std::vector<ButtonType> buttons = {})
    {
        return tried([&] { return buttons.empty() ? std::make_shared<Alert>(type, "text") : std::make_shared<Alert>(type, "text", buttons); }, [](Alert& dialog) { return named(dialog.getResult()); });
    }
};

TEST_F(DialogsLikeJavaFX, Alerts)
{
    using Type = Alert::AlertType;
    EXPECT_EQ(alert(Type::NONE), "[] title '' header '' focus null: Enter=open Escape=open Space=open");
    EXPECT_EQ(alert(Type::INFORMATION), "[OK*] title 'Message' header 'Message' focus OK: Enter=OK(OK_DONE) Escape=null Space=OK(OK_DONE)");
    EXPECT_EQ(alert(Type::WARNING), "[OK*] title 'Warning' header 'Warning' focus OK: Enter=OK(OK_DONE) Escape=null Space=OK(OK_DONE)");
    EXPECT_EQ(alert(Type::CONFIRMATION), "[Cancel^ OK*] title 'Confirmation' header 'Confirmation' focus OK: Enter=OK(OK_DONE) Escape=Cancel(CANCEL_CLOSE) Space=OK(OK_DONE)");
    EXPECT_EQ(alert(Type::ERROR), "[OK*] title 'Error' header 'Error' focus OK: Enter=OK(OK_DONE) Escape=null Space=OK(OK_DONE)");
    EXPECT_EQ(alert(Type::CONFIRMATION, {ButtonType::YES, ButtonType::NO}), "[No^ Yes*] title 'Confirmation' header 'Confirmation' focus Yes: Enter=Yes(YES) Escape=No(NO) Space=Yes(YES)");
    EXPECT_EQ(alert(Type::CONFIRMATION, {ButtonType::YES, ButtonType::NO, ButtonType::CANCEL}),
              "[No^ Yes* Cancel^] title 'Confirmation' header 'Confirmation' focus Yes: Enter=Yes(YES) Escape=Cancel(CANCEL_CLOSE) Space=Yes(YES)");
    EXPECT_EQ(alert(Type::NONE, {ButtonType::CLOSE, ButtonType::APPLY, ButtonType::FINISH, ButtonType::NEXT, ButtonType::PREVIOUS, ButtonType::OK, ButtonType::CANCEL, ButtonType::YES, ButtonType::NO}),
              "[No^ Yes Apply Close^ Cancel^ Previous Next Finish* OK] title '' header '' focus Finish: Enter=Finish(FINISH) Escape=Cancel(CANCEL_CLOSE) Space=Finish(FINISH)");
    EXPECT_EQ(alert(Type::NONE, {ButtonType("Mine"), ButtonType("Left", ButtonBar::ButtonData::LEFT), ButtonType("Help", ButtonBar::ButtonData::HELP), ButtonType("Other", ButtonBar::ButtonData::OTHER)}),
              "[Left Help Mine Other] title '' header '' focus Left: Enter=Left(LEFT) Escape=open Space=Left(LEFT)"); // JavaFX: no focus until the first key
}

TEST_F(DialogsLikeJavaFX, OtherDialogs)
{
    EXPECT_EQ(tried([] { return std::make_shared<TextInputDialog>("initial"); }, [](TextInputDialog& dialog) { return dialog.getResult().value_or("null"); }),
              "[Cancel^ OK*] title 'Confirmation' header 'Confirmation' focus other: Enter=initial Escape=null Space=open");
    EXPECT_EQ(tried([] { return std::make_shared<ChoiceDialog<std::string>>("b", "a", "b", "c"); }, [](ChoiceDialog<std::string>& dialog) { return dialog.getResult().value_or("null"); }),
              "[Cancel^ OK*] title 'Confirmation' header 'Confirmation' focus other: Enter=b Escape=null Space=open");
    EXPECT_EQ(tried(
                  [] {
                      auto dialog = std::make_shared<Dialog<std::string>>();
                      dialog->setContentText("plain");
                      return dialog;
                  },
                  [](Dialog<std::string>& dialog) { return dialog.getResult().value_or("null"); }),
              "[] title '' header '' focus null: Enter=open Escape=open Space=open");
    EXPECT_EQ(tried(
                  [] {
                      auto dialog = std::make_shared<Dialog<std::string>>();
                      dialog->getDialogPane()->getButtonTypes().add(ButtonType::OK);
                      dialog->setResultConverter([](const std::optional<ButtonType>& used) { return std::optional<std::string>("converted " + named(used)); });
                      return dialog;
                  },
                  [](Dialog<std::string>& dialog) { return dialog.getResult().value_or("null"); }),
              "[OK*] title '' header '' focus OK: Enter=converted OK(OK_DONE) Escape=converted null Space=converted OK(OK_DONE)");
}

// JavaFX 21, tools/javafx-probes/PopupSheetsLab.java (popupsheets-fx.txt): a popup and a dialog have the style sheets of
// their owner's scene as they are when they show, no more: a sheet the owner dropped goes from them too, and so does one
// put on the popup's scene itself. CNAUI added the owner's sheets and never took any away.
TEST_F(Dialogs, StyleSheetsOfTheOwnerLikeJavaFX)
{
    const std::string dark = "data:text/css,.root { -fx-base: #202020; }", light = "data:text/css,.root { -fx-base: #f0f0f0; }";
    const auto names = [&](const auto& list) {
        std::string s = "[";
        for (const auto& sheet : list)
            s += std::string(s.size() > 1 ? ", " : "") + (sheet == dark ? "dark.css" : sheet == light ? "light.css" : sheet);
        return s + "]";
    };
    auto button = std::static_pointer_cast<Button>(std::static_pointer_cast<VBox>(scene->getRoot())->getChildren().get(0));
    ContextMenu menu;
    menu.getItems().add(std::make_shared<MenuItem>("item"));
    Dialog<std::string> dialog;
    dialog.initOwner(&stage);
    dialog.getDialogPane()->getButtonTypes().add(ButtonType::OK);
    dialog.getDialogPane()->getStylesheets().add(dark); // a sheet of the dialog's own
    std::string shown;
    for (const auto& sheets : {std::vector<std::string>{dark}, std::vector<std::string>{light}, std::vector<std::string>{}})
    {
        scene->getStylesheets().setAll(sheets);
        menu.show(*button, 10, 10);
        frame();
        shown += "owner " + names(scene->getStylesheets()) + ": menu scene " + names(menu.getScene()->getStylesheets()) + "\n";
        menu.hide();
        dialog.show();
        frame();
        shown += "    dialog scene " + names(dialog.getDialogPane()->getScene()->getStylesheets()) + ", dialog pane " + names(dialog.getDialogPane()->getStylesheets()) + "\n";
        dialog.close();
        frame();
    }
    scene->getStylesheets().setAll(dark);
    menu.show(*button, 10, 10);
    menu.hide();
    menu.getScene()->getStylesheets().add(light);
    menu.show(*button, 10, 10);
    frame();
    shown += "own sheet on the menu scene, owner [dark.css]: menu scene " + names(menu.getScene()->getStylesheets()) + "\n";
    menu.hide();
    // popupsheets-fx.txt without the parts that CNAUI has not got (the root and skin node of the menu; the scene of a
    // hidden dialog, which JavaFX drops)
    EXPECT_EQ(shown, R"(owner [dark.css]: menu scene [dark.css]
    dialog scene [dark.css], dialog pane [dark.css]
owner [light.css]: menu scene [light.css]
    dialog scene [light.css], dialog pane [dark.css]
owner []: menu scene []
    dialog scene [], dialog pane [dark.css]
own sheet on the menu scene, owner [dark.css]: menu scene [dark.css]
)");
}
