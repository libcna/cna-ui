// SPDX-License-Identifier: MIT
#include "UiFixture.hpp"

#include "CNAUI/scene/control/Button.hpp"
#include "CNAUI/scene/control/ContextMenu.hpp"
#include "CNAUI/scene/control/MenuBar.hpp"
#include "CNAUI/scene/control/ProgressBar.hpp"
#include "CNAUI/scene/control/Separator.hpp"
#include "CNAUI/scene/control/Slider.hpp"
#include "CNAUI/scene/control/Tooltip.hpp"
#include "CNAUI/scene/layout/VBox.hpp"

using namespace cnaui::scene;
using namespace cnaui::scene::control;
using namespace cnaui::scene::layout;

class Menus : public cnaui::test::UiTest
{
protected:
    /// The row of an item in an open menu.
    static Point2D row(ContextMenu& menu, int index)
    {
        const auto rows = menu.getScene()->getRoot()->lookupAll(".menu-item");
        return center(*rows.at(static_cast<std::size_t>(index)));
    }
};

TEST_F(Menus, ContextMenuByMouseAndKeyboard)
{
    std::string log;
    auto open = std::make_shared<MenuItem>("Open"), closed = std::make_shared<MenuItem>("Closed");
    auto check = std::make_shared<CheckMenuItem>("Check");
    open->setOnAction([&] { log += "open "; });
    closed->setDisable(true);
    check->setOnAction([&] { log += "check "; });
    auto menu = std::make_shared<ContextMenu>(open, closed, std::make_shared<SeparatorMenuItem>(), check);
    auto button = std::make_shared<Button>("Right click");
    button->setContextMenu(menu);
    show(std::make_shared<VBox>(button));
    click(*button, MouseButton::SECONDARY);
    ASSERT_TRUE(menu->isShowing());
    frame();
    click(row(*menu, 1)); // disabled
    EXPECT_TRUE(menu->isShowing());
    click(row(*menu, 0));
    EXPECT_FALSE(menu->isShowing());
    EXPECT_EQ(log, "open ");
    click(*button, MouseButton::SECONDARY);
    type(KeyCode::DOWN);
    type(KeyCode::DOWN); // over the disabled item and the separator
    type(KeyCode::ENTER);
    EXPECT_TRUE(check->isSelected());
    EXPECT_EQ(log, "open check ");
    click(*button, MouseButton::SECONDARY);
    type(KeyCode::ESCAPE);
    EXPECT_FALSE(menu->isShowing());
    click(*button, MouseButton::SECONDARY);
    click({390, 290});
    EXPECT_FALSE(menu->isShowing());
}

TEST_F(Menus, BarWithSubmenuAndAccelerators)
{
    std::string log;
    const auto item = [&](const std::string& text) {
        auto result = std::make_shared<MenuItem>(text);
        result->setOnAction([&log, text] { log += text + " "; });
        return result;
    };
    auto save = item("Save");
    save->setAccelerator(input::KeyCombination(KeyCode::S, input::KeyCombination::CONTROL_DOWN));
    auto recent = std::make_shared<Menu>("Recent", nullptr, item("a"), item("b"));
    auto file = std::make_shared<Menu>("_File", nullptr, save, recent);
    auto edit = std::make_shared<Menu>("Edit", nullptr, item("Copy"));
    recent->setOnShowing([&] { log += "showing "; });
    auto bar = std::make_shared<MenuBar>(file, edit);
    show(std::make_shared<VBox>(bar));
    EXPECT_EQ(recent->getParentMenu(), file.get());
    type(KeyCode::S, {.control = true});
    EXPECT_EQ(log, "Save ");
    auto print = item("Print");
    print->setAccelerator(input::KeyCombination(KeyCode::P, input::KeyCombination::CONTROL_DOWN));
    file->getItems().add(print);
    frame();
    type(KeyCode::P, {.control = true});
    EXPECT_EQ(log, "Save Print ");
    log.clear();
    type(KeyCode::F, {.alt = true});
    EXPECT_TRUE(file->isShowing());
    type(KeyCode::DOWN);
    type(KeyCode::RIGHT);
    EXPECT_TRUE(recent->isShowing());
    type(KeyCode::DOWN);
    type(KeyCode::ENTER);
    EXPECT_EQ(log, "showing b ");
    EXPECT_FALSE(recent->isShowing());
    EXPECT_FALSE(file->isShowing());
    type(KeyCode::F, {.alt = true});
    type(KeyCode::RIGHT); // no submenu here, so to the next menu
    EXPECT_FALSE(file->isShowing());
    EXPECT_TRUE(edit->isShowing());
    edit->hide();
    file->show();
    EXPECT_TRUE(file->isShowing());
    EXPECT_FALSE(edit->isShowing());
    file->hide();
    // Without the bar there are no accelerators.
    std::static_pointer_cast<VBox>(scene->getRoot())->getChildren().clear();
    EXPECT_TRUE(scene->getAccelerators().isEmpty());
    bar.reset();
    log.clear();
    type(KeyCode::S, {.control = true});
    type(KeyCode::F, {.alt = true});
    EXPECT_EQ(log, "");
}

TEST_F(Menus, RadioItems)
{
    auto group = std::make_shared<ToggleGroup>();
    auto a = std::make_shared<RadioMenuItem>("a"), b = std::make_shared<RadioMenuItem>("b");
    a->setToggleGroup(group);
    b->setToggleGroup(group);
    a->fire();
    b->fire();
    b->fire();
    EXPECT_FALSE(a->isSelected());
    EXPECT_TRUE(b->isSelected());
    EXPECT_EQ(group->getSelectedToggle(), b.get());
}

TEST_F(Menus, TooltipAfterAWhile)
{
    using std::chrono::milliseconds;
    auto button = std::make_shared<Button>("Help");
    auto tip = std::make_shared<Tooltip>("Explains the button");
    button->setTooltip(tip);
    show(std::make_shared<VBox>(button));
    host.mouseMoved(center(*button));
    frame();
    EXPECT_FALSE(tip->isShowing());
    frame(milliseconds(1100));
    EXPECT_TRUE(tip->isShowing());
    host.mouseMoved({390, 290});
    frame(milliseconds(300));
    frame();
    EXPECT_FALSE(tip->isShowing());
    host.mouseMoved(center(*button));
    frame(milliseconds(1100));
    EXPECT_TRUE(tip->isShowing());
    button->setTooltip(nullptr);
    EXPECT_FALSE(tip->isShowing());
}

TEST_F(Menus, SliderValues)
{
    auto s = std::make_shared<Slider>();
    show(std::make_shared<VBox>(s));
    s->requestFocus();
    s->setValue(50);
    type(KeyCode::RIGHT);
    EXPECT_EQ(s->getValue(), 60);
    type(KeyCode::HOME);
    type(KeyCode::UP); // belongs to vertical sliders
    EXPECT_EQ(s->getValue(), 0);
    s->setValue(500);
    EXPECT_EQ(s->getValue(), 100);
    s->setSnapToTicks(true);
    s->setValue(33);
    EXPECT_EQ(s->getValue(), 33);
    s->adjustValue(33);
    EXPECT_EQ(s->getValue(), 31.25);
    s->setSnapToTicks(false);
    const double y = s->getHeight() / 2;
    drag(s->localToScene(Point2D(s->getWidth() / 2, y)), s->localToScene(Point2D(s->getWidth(), y)));
    EXPECT_EQ(s->getValue(), 100);
    EXPECT_FALSE(s->isValueChanging());
    s->setMax(10);
    EXPECT_EQ(s->getValue(), 10);
}

TEST_F(Menus, ProgressAndSeparatorSizes)
{
    auto bar = std::make_shared<ProgressBar>(0.5);
    auto line = std::make_shared<Separator>();
    show(std::make_shared<VBox>(bar, line));
    EXPECT_EQ(bar->getWidth(), 100);
    const auto inner = bar->lookup(".bar");
    EXPECT_NEAR(inner->getLayoutBounds().getWidth(), 50, 1);
    bar->setProgress(5);
    frame();
    EXPECT_NEAR(inner->getLayoutBounds().getWidth(), 100, 1);
    EXPECT_FALSE(bar->isIndeterminate());
    bar->setProgress(ProgressIndicator::INDETERMINATE_PROGRESS);
    EXPECT_TRUE(bar->isIndeterminate());
    frame(std::chrono::milliseconds(400));
    EXPECT_NEAR(inner->getLayoutBounds().getWidth(), 30, 1);
    EXPECT_EQ(line->getHeight(), 3);
    EXPECT_EQ(line->getWidth(), 400);
}

TEST_F(Menus, ValidationBeforeAccelerators)
{
    int done = 0, asked = 0;
    auto paste = std::make_shared<MenuItem>("Paste");
    paste->setAccelerator(input::KeyCombination(KeyCode::V, input::KeyCombination::CONTROL_DOWN));
    paste->setOnAction([&] { ++done; });
    paste->setDisable(true);
    auto edit = std::make_shared<Menu>("Edit", nullptr, paste);
    edit->setOnMenuValidation([&] {
        ++asked;
        paste->setDisable(false);
    });
    show(std::make_shared<VBox>(std::make_shared<MenuBar>(edit)));
    type(KeyCode::V, {.control = true});
    EXPECT_EQ(asked, 1);
    EXPECT_EQ(done, 1);

    auto item = std::make_shared<RadioMenuItem>("x");
    {
        ContextMenu menu(item);
        EXPECT_EQ(item->getParentPopup(), &menu);
    }
    EXPECT_EQ(item->getParentPopup(), nullptr);
    auto group = std::make_shared<ToggleGroup>();
    item->setToggleGroup(group);
    item->setUserData(std::string("value"));
    item->setSelected(true);
    EXPECT_EQ(std::any_cast<std::string>(group->getSelectedToggle()->getUserData()), "value");
}

// The numbers are those that JavaFX 21 gives for the same steps.
TEST_F(Menus, AcceleratorsOfAContextMenuWorkInTheWholeScene)
{
    using input::KeyCombination;
    int fired = 0;
    auto a = std::make_shared<Button>("a"), b = std::make_shared<Button>("b");
    auto item = std::make_shared<MenuItem>("Copy");
    item->setAccelerator(KeyCombination(KeyCode::C, KeyCombination::CONTROL_DOWN));
    item->setOnAction([&] { ++fired; });
    auto menu = std::make_shared<ContextMenu>(item);
    a->setContextMenu(menu);
    auto box = std::make_shared<VBox>(a, b);
    show(box);
    EXPECT_EQ(scene->getAccelerators().size(), 1);
    b->requestFocus(); // the focus is somewhere else and the menu was never shown
    type(KeyCode::C, {.control = true});
    EXPECT_EQ(fired, 1);
    item->setDisable(true);
    type(KeyCode::C, {.control = true});
    EXPECT_EQ(fired, 1);
    item->setDisable(false);

    auto second = std::make_shared<MenuItem>("Second");
    second->setAccelerator(KeyCombination(KeyCode::D, KeyCombination::CONTROL_DOWN));
    menu->getItems().add(second);
    frame();
    EXPECT_EQ(scene->getAccelerators().size(), 2);
    item->setAccelerator(KeyCombination(KeyCode::E, KeyCombination::CONTROL_DOWN));
    frame();
    EXPECT_EQ(scene->getAccelerators().size(), 2);
    type(KeyCode::C, {.control = true});
    EXPECT_EQ(fired, 1);
    type(KeyCode::E, {.control = true});
    EXPECT_EQ(fired, 2);
    auto inner = std::make_shared<MenuItem>("Inner");
    inner->setAccelerator(KeyCombination(KeyCode::F, KeyCombination::CONTROL_DOWN));
    menu->getItems().add(std::make_shared<Menu>("Sub", nullptr, inner));
    frame();
    EXPECT_EQ(scene->getAccelerators().size(), 3);

    a->setContextMenu(nullptr);
    EXPECT_EQ(scene->getAccelerators().size(), 0);
    a->setContextMenu(menu); // JavaFX leaves them out here until the control comes into a scene again
    EXPECT_EQ(scene->getAccelerators().size(), 3);
    box->getChildren().remove(a);
    EXPECT_EQ(scene->getAccelerators().size(), 0);
    box->getChildren().add(a);
    EXPECT_EQ(scene->getAccelerators().size(), 3);
    frame(); // nothing that was planned is left behind
    a.reset();
    box->getChildren().clear();
    frame();
    EXPECT_EQ(scene->getAccelerators().size(), 0);
}
