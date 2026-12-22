// SPDX-License-Identifier: MIT
// The expected behaviour was observed in JavaFX 21.
#include "UiFixture.hpp"

#include "CNAUI/scene/control/Alert.hpp"
#include "CNAUI/scene/control/Button.hpp"
#include "CNAUI/scene/control/ChoiceDialog.hpp"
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
