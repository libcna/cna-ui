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

#include "CNAUI/collections/FXCollections.hpp"
#include "CNAUI/scene/control/ChoiceBox.hpp"
#include "CNAUI/scene/control/ComboBox.hpp"
#include "CNAUI/scene/control/MenuButton.hpp"
#include "CNAUI/scene/layout/Pane.hpp"

// Where popups appear, relative to the control that they belong to, as measured in JavaFX 21
// (~/deps/cnaui-javafx-probes/PopupLab.java). Sizes of the popups depend on the font and are not compared.
TEST_F(Menus, PlacesOfPopupsLikeJavaFX)
{
    using cnaui::collections::FXCollections;
    using cnaui::geometry::Side;
    auto anchor = std::make_shared<Button>("anchor");
    anchor->setPrefSize(100, 30);
    anchor->relocate(150, 100);
    auto menu = std::make_shared<ContextMenu>(std::make_shared<MenuItem>("one"), std::make_shared<MenuItem>("two"));
    auto tipped = std::make_shared<Button>("tipped");
    tipped->setPrefSize(100, 30);
    tipped->relocate(150, 160);
    auto tip = std::make_shared<Tooltip>("the tip");
    tipped->setTooltip(tip);
    auto combo = std::make_shared<ComboBox<std::string>>(FXCollections::observableArrayList<std::string>("a", "b", "c"));
    combo->setPrefWidth(120);
    combo->relocate(150, 220);
    auto menuButton = std::make_shared<MenuButton>("menu", nullptr, std::make_shared<MenuItem>("first"), std::make_shared<MenuItem>("second"));
    menuButton->relocate(150, 280);
    auto file = std::make_shared<Menu>("File", nullptr, std::make_shared<MenuItem>("New"), std::make_shared<Menu>("Recent", nullptr, std::make_shared<MenuItem>("r1")));
    auto bar = std::make_shared<MenuBar>(file);
    bar->setPrefWidth(400);
    auto root = std::make_shared<Pane>(bar, anchor, tipped, combo, menuButton);
    show(root, 400, 420);
    frame();

    // The popups that are showing: their top left corners relative to that of a node, and their sizes.
    struct Place
    {
        double x, y, width, height;
    };
    const auto popups = [&](const Node& node) {
        const auto b = node.localToScreen(node.getLayoutBounds());
        std::vector<Place> places;
        for (auto* window : cnaui::stage::Window::getWindows())
            if (window != &stage && window->isShowing())
                places.push_back({window->getX() - b.getMinX(), window->getY() - b.getMinY(), window->getWidth(), window->getHeight()});
        return places;
    };
    const auto expectAt = [&](const Node& node, double x, double y, const char* what) {
        const auto places = popups(node);
        ASSERT_EQ(places.size(), 1U) << what;
        EXPECT_NEAR(places[0].x, x, 1.5) << what;
        EXPECT_NEAR(places[0].y, y, 1.5) << what;
    };
    const auto size = [&] {
        menu->show(*anchor, Side::BOTTOM, 0, 0);
        frame();
        const auto places = popups(*anchor);
        menu->hide();
        frame();
        return places.empty() ? Place{} : places[0];
    }();
    ASSERT_GT(size.width, 0);
    const std::tuple<Side, double, double, const char*> sides[] = {
        {Side::TOP, 0, -size.height, "top"}, {Side::BOTTOM, 0, 30, "bottom"}, {Side::LEFT, -size.width, 0, "left"}, {Side::RIGHT, 100, 0, "right"}};
    for (const auto& [side, x, y, what] : sides)
    {
        menu->show(*anchor, side, 0, 0);
        frame();
        expectAt(*anchor, x, y, what);
        menu->hide();
        frame();
    }
    menu->show(*anchor, Side::BOTTOM, 5, 7);
    frame();
    expectAt(*anchor, 5, 37, "bottom with an offset");
    menu->hide();
    const auto corner = anchor->localToScreen(anchor->getLayoutBounds());
    menu->show(*anchor, corner.getMinX() + 20, corner.getMinY() + 10);
    frame();
    expectAt(*anchor, 20, 10, "at a place");
    menu->hide();
    anchor->setContextMenu(menu);
    click(Point2D(corner.getMinX() + 30, corner.getMinY() + 12), MouseButton::SECONDARY);
    expectAt(*anchor, 30, 12, "by the other button");
    menu->hide();
    frame();

    // A tooltip waits a second, appears 10 to the right of the mouse and 7 below it, and goes soon after the mouse.
    EXPECT_EQ(tip->getShowDelay().toMillis(), 1000);
    EXPECT_EQ(tip->getShowDuration().toMillis(), 5000);
    EXPECT_EQ(tip->getHideDelay().toMillis(), 200);
    const auto over = tipped->localToScreen(tipped->getLayoutBounds());
    host.mouseMoved({over.getMinX() + 50, over.getMinY() + 15});
    frame(std::chrono::milliseconds(350));
    EXPECT_TRUE(popups(*tipped).empty());
    frame(std::chrono::milliseconds(1050));
    frame();
    expectAt(*tipped, 60, 22, "tooltip");
    host.mouseMoved({corner.getMinX() + 50, corner.getMinY() + 15});
    frame(std::chrono::milliseconds(350));
    frame();
    EXPECT_TRUE(popups(*tipped).empty());

    // Lists and menus of controls open below them, at their left edge; the list of a combo box is as wide as the box.
    combo->show();
    frame();
    expectAt(*combo, 0, combo->getHeight(), "combo box");
    EXPECT_NEAR(popups(*combo).at(0).width, 120, 1.5);
    combo->hide();
    frame();
    menuButton->show();
    frame();
    expectAt(*menuButton, 0, menuButton->getHeight(), "menu button");
    menuButton->hide();
    frame();
    // The menu of a bar opens below its title, a submenu beside its item, one unit over the edge of the menu.
    const auto title = bar->lookup(".menu");
    ASSERT_TRUE(title);
    click(*title);
    frame();
    expectAt(*title, 0, title->getLayoutBounds().getHeight(), "menu of the bar");
    const auto first = popups(*title).at(0);
    type(KeyCode::DOWN);
    type(KeyCode::DOWN);
    type(KeyCode::RIGHT);
    frame();
    const auto both = popups(*title);
    ASSERT_EQ(both.size(), 2U);
    EXPECT_NEAR(both[1].x, first.width - 1, 1.5);
    EXPECT_GT(both[1].y, first.y + 20); // beside the second item
    EXPECT_LT(both[1].y, first.y + first.height);
}
