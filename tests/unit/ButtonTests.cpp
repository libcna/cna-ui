// SPDX-License-Identifier: MIT
#include "UiFixture.hpp"

#include "CNAUI/scene/control/Button.hpp"
#include "CNAUI/scene/control/CheckBox.hpp"
#include "CNAUI/scene/control/Hyperlink.hpp"
#include "CNAUI/scene/control/Label.hpp"
#include "CNAUI/scene/control/RadioButton.hpp"
#include "CNAUI/scene/layout/HBox.hpp"
#include "CNAUI/scene/layout/VBox.hpp"
#include "CNAUI/scene/shape/Rectangle.hpp"

using namespace cnaui::scene;
using namespace cnaui::scene::control;
using namespace cnaui::scene::layout;

class Buttons : public cnaui::test::UiTest
{
};

TEST_F(Buttons, FiresOnReleaseInside)
{
    auto button = std::make_shared<Button>("OK");
    int fired = 0, reachedParent = 0;
    button->setOnAction([&] { ++fired; });
    auto root = std::make_shared<VBox>(button);
    root->setOnMousePressed([&] { ++reachedParent; });
    show(root);
    EXPECT_GT(button->getWidth(), 20);
    press(center(*button));
    EXPECT_TRUE(button->isArmed());
    EXPECT_TRUE(button->isFocused());
    EXPECT_EQ(fired, 0);
    release(center(*button));
    EXPECT_EQ(fired, 1);
    EXPECT_FALSE(button->isArmed());
    EXPECT_EQ(reachedParent, 0); // controls consume mouse events
    press(center(*button));
    host.mouseMoved({390, 290});
    EXPECT_FALSE(button->isArmed());
    release({390, 290});
    EXPECT_EQ(fired, 1);
    button->setDisable(true);
    click(*button);
    EXPECT_EQ(fired, 1);
}

TEST_F(Buttons, Keyboard)
{
    auto a = std::make_shared<Button>("A"), b = std::make_shared<Button>("B"), ok = std::make_shared<Button>("_OK");
    std::string log;
    a->setOnAction([&] { log += "a"; });
    b->setOnAction([&] { log += "b"; });
    ok->setOnAction([&] { log += "o"; });
    ok->setDefaultButton(true);
    auto plain = std::make_shared<Pane>();
    plain->setFocusTraversable(true);
    show(std::make_shared<HBox>(a, b, ok, plain));
    EXPECT_TRUE(a->isFocused());
    host.keyPressed(KeyCode::SPACE);
    EXPECT_EQ(log, "");
    host.keyReleased(KeyCode::SPACE);
    EXPECT_EQ(log, "a");
    type(KeyCode::TAB);
    type(KeyCode::ENTER);
    EXPECT_EQ(log, "ab");
    plain->requestFocus();
    type(KeyCode::ENTER); // nobody uses it, so it is for the default button
    EXPECT_EQ(log, "abo");
}

TEST_F(Buttons, ActionMayRemoveTheButton)
{
    auto button = std::make_shared<Button>("Bye");
    auto root = std::make_shared<VBox>(button);
    button->setOnAction([&] {
        root->getChildren().clear();
        button.reset();
    });
    show(root);
    click(*button);
    EXPECT_EQ(button, nullptr);
}

TEST_F(Buttons, CheckBoxStates)
{
    auto box = std::make_shared<CheckBox>("Check");
    show(std::make_shared<VBox>(box));
    click(*box);
    EXPECT_TRUE(box->isSelected());
    click(*box);
    EXPECT_FALSE(box->isSelected());
    box->setAllowIndeterminate(true); // then, as in JavaFX: unchecked, undefined, checked
    click(*box);
    EXPECT_TRUE(box->isIndeterminate());
    EXPECT_FALSE(box->isSelected());
    EXPECT_TRUE(box->hasPseudoClass(cnaui::css::PseudoClass::getPseudoClass("indeterminate")));
    click(*box);
    EXPECT_FALSE(box->isIndeterminate());
    EXPECT_TRUE(box->isSelected());
    click(*box);
    EXPECT_FALSE(box->isIndeterminate());
    EXPECT_FALSE(box->isSelected());
}

TEST_F(Buttons, RadioGroup)
{
    auto group = std::make_shared<ToggleGroup>();
    std::vector<std::shared_ptr<RadioButton>> r;
    auto root = std::make_shared<VBox>();
    for (const char* name : {"one", "two", "three"})
    {
        r.push_back(std::make_shared<RadioButton>(name));
        r.back()->setToggleGroup(group);
        root->getChildren().add(r.back());
    }
    show(root);
    click(*r[1]);
    EXPECT_EQ(group->getSelectedToggle(), r[1].get());
    click(*r[1]);
    EXPECT_TRUE(r[1]->isSelected());
    type(KeyCode::DOWN);
    EXPECT_TRUE(r[2]->isSelected());
    EXPECT_TRUE(r[2]->isFocused());
    EXPECT_FALSE(r[1]->isSelected());
    r[2]->setSelected(false);
    EXPECT_EQ(group->getSelectedToggle(), nullptr);
    r[2]->setToggleGroup(nullptr);
    EXPECT_EQ(group->getToggles().size(), 2);
}

TEST_F(Buttons, LabelTruncatesAndWraps)
{
    auto label = std::make_shared<Label>("A rather long text for a small label");
    show(std::make_shared<VBox>(label), 100, 200);
    EXPECT_TRUE(label->isTextTruncated());
    const double line = label->getHeight();
    label->setWrapText(true);
    frame();
    EXPECT_FALSE(label->isTextTruncated());
    EXPECT_GT(label->getHeight(), 2 * line);
    label->setText("short");
    frame();
    EXPECT_EQ(label->getHeight(), line);
}

TEST_F(Buttons, GraphicPlaces)
{
    auto graphic = std::make_shared<shape::Rectangle>(20, 10);
    auto label = std::make_shared<Label>("x", graphic);
    show(std::make_shared<HBox>(label));
    const double beside = label->getWidth();
    label->setContentDisplay(ContentDisplay::TOP);
    frame();
    EXPECT_LT(label->getWidth(), beside);
    EXPECT_EQ(graphic->getBoundsInParent().getMinY(), 0);
    label->setContentDisplay(ContentDisplay::GRAPHIC_ONLY);
    frame();
    EXPECT_EQ(label->getWidth(), 20);
    label->setGraphic(nullptr);
    EXPECT_EQ(graphic->getParent(), nullptr);
}

TEST_F(Buttons, StylesOfThePseudoClasses)
{
    auto button = std::make_shared<Button>("OK");
    show(std::make_shared<HBox>(button));
    const auto normal = button->getBackground();
    host.mouseMoved(center(*button));
    frame();
    EXPECT_NE(button->getBackground(), normal);
    button->setStyle("-fx-base: black");
    frame();
    EXPECT_GT(button->getTextFill().asColor()->getBrightness(), 0.9); // light text on a dark button
}

TEST_F(Buttons, HandlerIsAProperty)
{
    Button a("a"), b("b");
    int fired = 0;
    EXPECT_FALSE(a.getOnAction());
    a.setOnAction([&] { ++fired; });
    EXPECT_EQ(a.onActionProperty().getName(), "onAction");
    b.onActionProperty().bind(a.onActionProperty());
    b.fire();
    EXPECT_EQ(fired, 1);
    EXPECT_TRUE(b.getOnAction() == a.getOnAction());
    a.setOnAction(nullptr);
    b.fire();
    EXPECT_EQ(fired, 1);
}

TEST_F(Buttons, DefaultsGiveWayToStyleSheets)
{
    auto button = std::make_shared<Button>("Text");
    show(std::make_shared<VBox>(button));
    EXPECT_EQ(button->getAlignment(), cnaui::geometry::Pos::CENTER);
    scene->getStylesheets().add("data:text/css,.button { -fx-alignment: center-left; -fx-focus-traversable: false; }");
    frame();
    EXPECT_EQ(button->getAlignment(), cnaui::geometry::Pos::CENTER_LEFT);
    EXPECT_FALSE(button->isFocusTraversable());
    scene->getStylesheets().clear();
    frame();
    EXPECT_EQ(button->getAlignment(), cnaui::geometry::Pos::CENTER);
    EXPECT_TRUE(button->isFocusTraversable());
}
