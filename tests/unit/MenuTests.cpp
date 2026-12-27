// SPDX-License-Identifier: MIT
#include "UiFixture.hpp"

#include <format>

#include "CNAUI/scene/control/Button.hpp"
#include "CNAUI/scene/control/ContextMenu.hpp"
#include "CNAUI/scene/control/MenuBar.hpp"
#include "CNAUI/scene/control/ProgressBar.hpp"
#include "CNAUI/scene/control/Separator.hpp"
#include "CNAUI/scene/control/Slider.hpp"
#include "CNAUI/scene/control/Tooltip.hpp"
#include "CNAUI/scene/layout/VBox.hpp"
#include "CNAUI/scene/shape/Rectangle.hpp"

#include <cstdio>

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

// JavaFX 21, tools/javafx-probes/MenuWidthLab.java (menu-fx.txt): the size of a context menu, and the place and size of
// every row and of its parts, with radio, check, plain and custom items, an accelerator, a submenu and a graphic, at 9, 13
// and 20 pixels. Places are those inside the box of the rows, as JavaFX has them. The empty menu is left out: JavaFX shows
// a window of 0 by 0, CNAUI none.
TEST_F(Menus, SizesOfContextMenusLikeJavaFX)
{
    const char* const javafx = R"fx(radio One Two Three: 74.00 x 80.00
  menu-item at 0.00 0.00 72.00 x 24.00
    left-container at 5.00 6.00 16.30 x 12.00
    label at 22.00 4.00 33.47 x 16.00
  menu-item at 0.00 24.00 72.00 x 24.00
    left-container at 5.00 6.00 16.30 x 12.00
    label at 22.00 4.00 33.53 x 16.00
  menu-item at 0.00 48.00 72.00 x 24.00
    left-container at 5.00 6.00 16.30 x 12.00
    label at 22.00 4.00 44.52 x 16.00
radio a b: 45.00 x 56.00
  menu-item at 0.00 0.00 43.00 x 24.00
    left-container at 5.00 6.00 16.30 x 12.00
    label at 22.00 4.00 14.97 x 16.00
  menu-item at 0.00 24.00 43.00 x 24.00
    left-container at 5.00 6.00 16.30 x 12.00
    label at 22.00 4.00 15.25 x 16.00
radio long: 155.00 x 56.00
  menu-item at 0.00 0.00 153.00 x 24.00
    left-container at 5.00 6.00 16.30 x 12.00
    label at 22.00 4.00 33.47 x 16.00
  menu-item at 0.00 24.00 153.00 x 24.00
    left-container at 5.00 6.00 16.30 x 12.00
    label at 22.00 4.00 125.71 x 16.00
plain One Two Three: 57.00 x 80.00
  menu-item at 0.00 0.00 55.00 x 24.00
    label at 5.00 4.00 33.47 x 16.00
  menu-item at 0.00 24.00 55.00 x 24.00
    label at 5.00 4.00 33.53 x 16.00
  menu-item at 0.00 48.00 55.00 x 24.00
    label at 5.00 4.00 44.52 x 16.00
check Three: 74.00 x 32.00
  menu-item at 0.00 0.00 72.00 x 24.00
    left-container at 5.00 6.00 16.30 x 12.00
    label at 22.00 4.00 44.52 x 16.00
radio selected: 63.00 x 56.00
  menu-item at 0.00 0.00 61.00 x 24.00
    left-container at 5.00 6.00 16.30 x 12.00
    label at 22.00 4.00 33.47 x 16.00
  menu-item at 0.00 24.00 61.00 x 24.00
    left-container at 5.00 6.00 16.30 x 12.00
    label at 22.00 4.00 33.53 x 16.00
check selected: 63.00 x 56.00
  menu-item at 0.00 0.00 61.00 x 24.00
    left-container at 5.00 6.00 16.30 x 12.00
    label at 22.00 4.00 33.47 x 16.00
  menu-item at 0.00 24.00 61.00 x 24.00
    left-container at 5.00 6.00 16.30 x 12.00
    label at 22.00 4.00 33.53 x 16.00
accelerator: 104.00 x 56.00
  menu-item at 0.00 0.00 102.00 x 24.00
    label at 5.00 4.00 38.91 x 16.00
    accelerator-text at 48.00 4.00 49.28 x 16.00
  menu-item at 0.00 24.00 102.00 x 24.00
    label at 5.00 4.00 41.72 x 16.00
submenu: 66.00 x 56.00
  menu-item at 0.00 0.00 64.00 x 24.00
    label at 5.00 4.00 39.51 x 16.00
    right-container at 48.00 6.00 11.50 x 12.00
  menu-item at 0.00 24.00 64.00 x 24.00
    label at 5.00 4.00 41.72 x 16.00
graphic: 70.00 x 56.00
  menu-item at 0.00 0.00 68.00 x 24.00
    graphic-container at 5.00 7.00 14.30 x 10.00
    label at 20.00 4.00 41.72 x 16.00
  menu-item at 0.00 24.00 68.00 x 24.00
    label at 20.00 4.00 42.41 x 16.00
separator: 55.00 x 59.00
  menu-item at 0.00 0.00 53.00 x 24.00
    label at 5.00 4.00 41.72 x 16.00
  separator at 0.00 24.00 53.00 x 3.00
  menu-item at 0.00 27.00 53.00 x 24.00
    label at 5.00 4.00 42.41 x 16.00
radio One Two Three at 9: 53.00 x 57.00
  menu-item at 0.00 0.00 51.00 x 17.00
    left-container at 4.00 4.00 11.20 x 8.20
    label at 16.00 3.00 23.33 x 11.00
  menu-item at 0.00 17.00 51.00 x 17.00
    left-container at 4.00 4.00 11.20 x 8.20
    label at 16.00 3.00 23.36 x 11.00
  menu-item at 0.00 34.00 51.00 x 17.00
    left-container at 4.00 4.00 11.20 x 8.20
    label at 16.00 3.00 30.98 x 11.00
plain One Two Three at 9: 41.00 x 57.00
  menu-item at 0.00 0.00 39.00 x 17.00
    label at 4.00 3.00 23.33 x 11.00
  menu-item at 0.00 17.00 39.00 x 17.00
    label at 4.00 3.00 23.36 x 11.00
  menu-item at 0.00 34.00 39.00 x 17.00
    label at 4.00 3.00 30.98 x 11.00
radio One Two Three at 20: 113.00 x 131.00
  menu-item at 0.00 0.00 109.00 x 39.00
    left-container at 8.00 10.00 25.00 x 18.40
    label at 33.00 7.00 50.72 x 25.00
  menu-item at 0.00 39.00 109.00 x 39.00
    left-container at 8.00 10.00 25.00 x 18.40
    label at 33.00 7.00 50.81 x 25.00
  menu-item at 0.00 78.00 109.00 x 39.00
    left-container at 8.00 10.00 25.00 x 18.40
    label at 33.00 7.00 67.72 x 25.00
plain One Two Three at 20: 88.00 x 131.00
  menu-item at 0.00 0.00 84.00 x 39.00
    label at 8.00 7.00 50.72 x 25.00
  menu-item at 0.00 39.00 84.00 x 39.00
    label at 8.00 7.00 50.81 x 25.00
  menu-item at 0.00 78.00 84.00 x 39.00
    label at 8.00 7.00 67.72 x 25.00
)fx";
    std::vector<std::pair<std::string, std::shared_ptr<ContextMenu>>> menus;
    const auto add = [&](std::string name, std::vector<MenuItemPtr> items) {
        auto menu = std::make_shared<ContextMenu>();
        menu->getItems().setAll(std::move(items));
        menus.emplace_back(std::move(name), menu);
        return menu;
    };
    const auto radio = [](const char* text, bool on = false) {
        auto item = std::make_shared<RadioMenuItem>(text);
        item->setSelected(on);
        return item;
    };
    const auto check = [](const char* text, bool on = false) {
        auto item = std::make_shared<CheckMenuItem>(text);
        item->setSelected(on);
        return item;
    };
    const auto plain = [](const char* text) { return std::make_shared<MenuItem>(text); };
    add("radio One Two Three", {radio("One"), radio("Two"), radio("Three")});
    add("radio a b", {radio("a"), radio("b")});
    add("radio long", {radio("One"), radio("A rather long item")});
    add("plain One Two Three", {plain("One"), plain("Two"), plain("Three")});
    add("check Three", {check("Three")});
    add("radio selected", {radio("One"), radio("Two", true)});
    add("check selected", {check("One"), check("Two", true)});
    auto saved = plain("Save");
    saved->setAccelerator(input::KeyCombination::keyCombination("Shortcut+S"));
    add("accelerator", {saved, plain("Open")});
    add("submenu", {std::make_shared<Menu>("More", nullptr, plain("x")), plain("Open")});
    add("graphic", {std::make_shared<MenuItem>("Open", std::make_shared<shape::Rectangle>(10, 10)), plain("Close")});
    add("separator", {plain("Open"), std::make_shared<SeparatorMenuItem>(), plain("Close")});
    for (const int size : {9, 20})
    {
        const std::string style = "-fx-font-family: 'DejaVu Sans'; -fx-font-size: " + std::to_string(size) + "px;";
        add("radio One Two Three at " + std::to_string(size), {radio("One"), radio("Two"), radio("Three")})->setStyle(style);
        add("plain One Two Three at " + std::to_string(size), {plain("One"), plain("Two"), plain("Three")})->setStyle(style);
    }
    auto anchor = std::make_shared<Button>("anchor");
    show(std::make_shared<VBox>(anchor), 300, 200);
    std::string log;
    const auto put = [&log](const char* indent, const char* what, const Node& node) {
        char text[200];
        const auto bounds = node.getLayoutBounds();
        std::snprintf(text, sizeof text, "%s%s at %.2f %.2f %.2f x %.2f\n", indent, what, node.getLayoutX(), node.getLayoutY(), bounds.getWidth(), bounds.getHeight());
        log += text;
    };
    for (const auto& [name, menu] : menus)
    {
        menu->show(*anchor, cnaui::geometry::Side::BOTTOM, 0, 0);
        frame();
        char text[200];
        std::snprintf(text, sizeof text, "%s: %.2f x %.2f\n", name.c_str(), menu->getWidth(), menu->getHeight());
        log += text;
        const auto& box = dynamic_cast<const Region&>(*menu->getScene()->getRoot());
        for (const auto& row : box.getChildrenUnmodifiable())
        {
            // The rows lie in the box of JavaFX, which begins where the padding of the menu ends.
            const double dx = box.snappedLeftInset(), dy = box.snappedTopInset();
            char place[200];
            const auto bounds = row->getLayoutBounds();
            const bool separator = row->getStyleClass().contains("separator-menu-item");
            std::snprintf(place, sizeof place, "  %s at %.2f %.2f %.2f x %.2f\n", separator ? "separator" : "menu-item", row->getLayoutX() - dx, row->getLayoutY() - dy,
                          bounds.getWidth(), bounds.getHeight());
            log += place;
            if (separator)
                continue;
            for (const auto& part : dynamic_cast<const Parent&>(*row).getChildrenUnmodifiable())
                for (const char* kind : {"left-container", "graphic-container", "label", "accelerator-text", "right-container"})
                    if (part->getStyleClass().contains(kind) && (std::string(kind) != "label" || !part->getStyleClass().contains("accelerator-text")))
                        put("    ", kind, *part);
        }
        menu->hide();
        frame();
    }
    EXPECT_EQ(log, javafx);
}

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
    type(KeyCode::DOWN); // the disabled item is marked too, as in JavaFX 21 (MenuKeysLab); Enter there does nothing
    type(KeyCode::ENTER);
    EXPECT_TRUE(menu->isShowing());
    type(KeyCode::DOWN); // over the separator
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
    type(KeyCode::F, {.alt = true}); // opens the menu with no item marked, as in JavaFX 21 (MenuKeysLab)
    EXPECT_TRUE(file->isShowing());
    type(KeyCode::DOWN);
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
    // fire() only sends the action; choosing the item in a menu selects it, as in JavaFX 21 (tools/javafx-probes/MenuItemLab).
    a->fire();
    EXPECT_FALSE(a->isSelected());
    auto menu = std::make_shared<ContextMenu>(a, b);
    auto button = std::make_shared<Button>("Right click");
    button->setContextMenu(menu);
    show(std::make_shared<VBox>(button));
    for (const int index : {0, 1, 1})
    {
        click(*button, MouseButton::SECONDARY);
        frame();
        click(row(*menu, index));
    }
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
    EXPECT_NEAR(inner->getLayoutBounds().getWidth(), 60, 1); // the length of JavaFX's moving bar (BarAnimationLab)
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
// (tools/javafx-probes/PopupLab.java). Sizes of the popups depend on the font and are not compared.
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

// JavaFX 21, tools/javafx-probes/MenuBarClickLab-fx.txt: a click on the title of a closed menu opens it, a click on the title of
// the open menu closes it, a click elsewhere closes it and reaches what is there; the pointer on the way to another title opens
// that menu, so the click there closes it.
TEST_F(Menus, AClickOnTheTitleOfTheOpenMenuClosesItLikeJavaFX)
{
    auto file = std::make_shared<Menu>("File", nullptr, std::make_shared<MenuItem>("Open"), std::make_shared<MenuItem>("Save"));
    auto edit = std::make_shared<Menu>("Edit", nullptr, std::make_shared<MenuItem>("Cut"), std::make_shared<MenuItem>("Copy"));
    auto bar = std::make_shared<MenuBar>(file, edit);
    auto gap = std::make_shared<Region>();
    gap->setPrefHeight(120);
    auto button = std::make_shared<Button>("Button");
    int fired = 0;
    button->setOnAction([&fired] { ++fired; });
    show(std::make_shared<VBox>(bar, gap, button), 300, 250);
    const auto titles = bar->lookupAll(".menu-button");
    ASSERT_GE(titles.size(), 2U);
    const auto state = [&] { return std::format("File {}, Edit {}, fired {}", file->isShowing() ? "open" : "closed", edit->isShowing() ? "open" : "closed", fired); };
    const auto clickAndWait = [this](const cnaui::scene::Node& node) {
        click(node);
        frame();
    };
    clickAndWait(*titles[0]);
    EXPECT_EQ(state(), "File open, Edit closed, fired 0");
    clickAndWait(*titles[0]);
    EXPECT_EQ(state(), "File closed, Edit closed, fired 0");
    clickAndWait(*titles[0]);
    EXPECT_EQ(state(), "File open, Edit closed, fired 0");
    clickAndWait(*button);
    EXPECT_EQ(state(), "File closed, Edit closed, fired 1");
    clickAndWait(*titles[0]);
    clickAndWait(*titles[1]);
    EXPECT_EQ(state(), "File closed, Edit closed, fired 1");
    clickAndWait(*button);
    EXPECT_EQ(state(), "File closed, Edit closed, fired 2");
}

#include "CNAUI/scene/control/CheckMenuItem.hpp"
#include "CNAUI/scene/control/SeparatorMenuItem.hpp"

// The keyboard in a menu bar, as tools/javafx-probes/MenuKeysLab.java finds in JavaFX 21: F10 and Alt with a mnemonic, arrows
// through the bar, the items and a submenu (disabled items are marked too), Enter and Space, Escape. After each key: the menus
// that show, the marked item of each open menu, the bar button that is lit (:hover), the focus owner and what was fired.
TEST_F(Menus, KeyboardInTheBarLikeJavaFX)
{
    std::string fired;
    const auto item = [&fired](const std::string& text) {
        auto made = std::make_shared<MenuItem>(text);
        made->setOnAction([&fired, text] { fired += text + " "; });
        return made;
    };
    auto disabled = item("Disabled");
    disabled->setDisable(true);
    auto recent = std::make_shared<Menu>("Recent", nullptr, item("a"), item("b"));
    auto file = std::make_shared<Menu>("_File", nullptr, item("New"), disabled, std::make_shared<SeparatorMenuItem>(), recent, item("Exit"));
    auto wrap = std::make_shared<CheckMenuItem>("Wrap");
    wrap->setOnAction([&fired, raw = wrap.get()] { fired += std::string("Wrap=") + (raw->isSelected() ? "true" : "false") + " "; });
    auto edit = std::make_shared<Menu>("_Edit", nullptr, item("Cut"), wrap);
    auto help = std::make_shared<Menu>("Help", nullptr, item("About"));
    const std::vector<Menu*> menus = {file.get(), recent.get(), edit.get(), help.get()};
    auto bar = std::make_shared<MenuBar>(file, edit, help);
    auto below = std::make_shared<Button>("below");
    show(std::make_shared<VBox>(bar, below), 400, 300);
    below->requestFocus();
    frame();
    const auto state = [&] {
        std::string s = "showing [";
        for (const auto* menu : menus)
            if (menu->isShowing())
                s += (s.back() == '[' ? "" : ", ") + menu->getText();
        s += "] marked [";
        bool first = true;
        for (auto* window : cnaui::stage::Window::getWindows())
            if (dynamic_cast<ContextMenu*>(window) != nullptr && window->isShowing())
                for (const auto& row : window->getScene()->getRoot()->lookupAll(".menu-item"))
                    if (row->isFocused() || row->hasPseudoClass(cnaui::css::PseudoClass::getPseudoClass("focused")))
                    {
                        const auto label = std::dynamic_pointer_cast<Label>(row->lookup(".label"));
                        s += (first ? "" : ", ") + (label ? label->getText() : std::string("?"));
                        first = false;
                    }
        s += "] hover [";
        first = true;
        for (const auto& button : bar->lookupAll(".menu-button"))
            if (button->hasPseudoClass(cnaui::css::PseudoClass::getPseudoClass("hover")))
            {
                const auto label = std::dynamic_pointer_cast<Label>(button->lookup(".label"));
                s += (first ? "" : ", ") + (label ? label->getText() : std::string("?"));
                first = false;
            }
        s += "] owner " + (scene->getFocusOwner() ? std::string(scene->getFocusOwner()->getTypeSelector()) : std::string("null"));
        if (!fired.empty())
        {
            fired.pop_back();
            s += " fired " + fired;
            fired.clear();
        }
        return s;
    };
    const std::vector<std::string> keys = {"F10", "DOWN", "DOWN", "DOWN", "RIGHT", "DOWN", "LEFT", "RIGHT", "ENTER",
                                           "F10", "RIGHT", "DOWN", "SPACE", "ESCAPE", "ESCAPE", "F10", "LEFT", "LEFT", "ESCAPE",
                                           "ALT+F", "UP", "UP", "ESCAPE", "ALT+E", "DOWN", "DOWN", "ENTER", "F10", "F10",
                                           "ALT+F", "RIGHT", "RIGHT", "DOWN", "LEFT", "DOWN", "DOWN", "DOWN", "ESCAPE",
                                           "ALT+F", "END", "HOME", "DOWN", "DOWN", "DOWN", "DOWN", "DOWN", "DOWN", "DOWN", "RIGHT", "ESCAPE", "ESCAPE", "ESCAPE",
                                           "F10", "ENTER", "ESCAPE", "F10", "SPACE", "ESCAPE", "F10", "UP", "ESCAPE", "ALT+F", "DOWN", "DOWN", "ENTER", "ESCAPE",
                                           "ALT+F", "DOWN", "END", "HOME", "UP", "PAGE_DOWN", "ESCAPE", "F10", "DOWN", "UP", "ESCAPE"};
    std::string log;
    for (const auto& key : keys)
    {
        if (key == "ALT+F")
            type(KeyCode::F, {.alt = true});
        else if (key == "ALT+E")
            type(KeyCode::E, {.alt = true});
        else
            type(key == "F10" ? KeyCode::F10 : key == "DOWN" ? KeyCode::DOWN : key == "UP" ? KeyCode::UP : key == "LEFT" ? KeyCode::LEFT : key == "RIGHT" ? KeyCode::RIGHT
                 : key == "ENTER" ? KeyCode::ENTER : key == "SPACE" ? KeyCode::SPACE : key == "HOME" ? KeyCode::HOME : key == "END" ? KeyCode::END
                 : key == "PAGE_DOWN" ? KeyCode::PAGE_DOWN : KeyCode::ESCAPE);
        frame();
        log += key + ": " + state() + "\n";
    }
    // As in JavaFX but for one line: F10 and Down mark the first item every time here; JavaFX marked it the first time and
    // not the last ("DOWN: showing [_File] marked [] hover [_File] owner Button" near the end), see differences.md.
    EXPECT_EQ(log, R"(F10: showing [] marked [] hover [_File] owner Button
DOWN: showing [_File] marked [New] hover [_File] owner Button
DOWN: showing [_File] marked [Disabled] hover [_File] owner Button
DOWN: showing [_File] marked [Recent] hover [_File] owner Button
RIGHT: showing [_File, Recent] marked [Recent, a] hover [_File] owner Button
DOWN: showing [_File, Recent] marked [Recent, b] hover [_File] owner Button
LEFT: showing [_File] marked [Recent] hover [_File] owner Button
RIGHT: showing [_File, Recent] marked [Recent, a] hover [_File] owner Button
ENTER: showing [] marked [] hover [] owner Button fired a
F10: showing [] marked [] hover [_File] owner Button
RIGHT: showing [] marked [] hover [_Edit] owner Button
DOWN: showing [_Edit] marked [Cut] hover [_Edit] owner Button
SPACE: showing [] marked [] hover [] owner Button fired Cut
ESCAPE: showing [] marked [] hover [] owner Button
ESCAPE: showing [] marked [] hover [] owner Button
F10: showing [] marked [] hover [_File] owner Button
LEFT: showing [] marked [] hover [Help] owner Button
LEFT: showing [] marked [] hover [_Edit] owner Button
ESCAPE: showing [] marked [] hover [] owner Button
ALT+F: showing [_File] marked [] hover [_File] owner Button
UP: showing [_File] marked [Exit] hover [_File] owner Button
UP: showing [_File] marked [Recent] hover [_File] owner Button
ESCAPE: showing [] marked [] hover [] owner Button
ALT+E: showing [_Edit] marked [] hover [_Edit] owner Button
DOWN: showing [_Edit] marked [Cut] hover [_Edit] owner Button
DOWN: showing [_Edit] marked [Wrap] hover [_Edit] owner Button
ENTER: showing [] marked [] hover [] owner Button fired Wrap=true
F10: showing [] marked [] hover [_File] owner Button
F10: showing [] marked [] hover [] owner Button
ALT+F: showing [_File] marked [] hover [_File] owner Button
RIGHT: showing [_Edit] marked [] hover [_Edit] owner Button
RIGHT: showing [Help] marked [] hover [Help] owner Button
DOWN: showing [Help] marked [About] hover [Help] owner Button
LEFT: showing [_Edit] marked [] hover [_Edit] owner Button
DOWN: showing [_Edit] marked [Cut] hover [_Edit] owner Button
DOWN: showing [_Edit] marked [Wrap] hover [_Edit] owner Button
DOWN: showing [_Edit] marked [Cut] hover [_Edit] owner Button
ESCAPE: showing [] marked [] hover [] owner Button
ALT+F: showing [_File] marked [] hover [_File] owner Button
END: showing [_File] marked [] hover [_File] owner Button
HOME: showing [_File] marked [] hover [_File] owner Button
DOWN: showing [_File] marked [New] hover [_File] owner Button
DOWN: showing [_File] marked [Disabled] hover [_File] owner Button
DOWN: showing [_File] marked [Recent] hover [_File] owner Button
DOWN: showing [_File] marked [Exit] hover [_File] owner Button
DOWN: showing [_File] marked [New] hover [_File] owner Button
DOWN: showing [_File] marked [Disabled] hover [_File] owner Button
DOWN: showing [_File] marked [Recent] hover [_File] owner Button
RIGHT: showing [_File, Recent] marked [Recent, a] hover [_File] owner Button
ESCAPE: showing [_File] marked [Recent] hover [_File] owner Button
ESCAPE: showing [] marked [] hover [] owner Button
ESCAPE: showing [] marked [] hover [] owner Button
F10: showing [] marked [] hover [_File] owner Button
ENTER: showing [] marked [] hover [_File] owner Button
ESCAPE: showing [] marked [] hover [] owner Button
F10: showing [] marked [] hover [_File] owner Button
SPACE: showing [] marked [] hover [_File] owner Button
ESCAPE: showing [] marked [] hover [] owner Button
F10: showing [] marked [] hover [_File] owner Button
UP: showing [] marked [] hover [_File] owner Button
ESCAPE: showing [] marked [] hover [] owner Button
ALT+F: showing [_File] marked [] hover [_File] owner Button
DOWN: showing [_File] marked [New] hover [_File] owner Button
DOWN: showing [_File] marked [Disabled] hover [_File] owner Button
ENTER: showing [_File] marked [Disabled] hover [_File] owner Button
ESCAPE: showing [] marked [] hover [] owner Button
ALT+F: showing [_File] marked [] hover [_File] owner Button
DOWN: showing [_File] marked [New] hover [_File] owner Button
END: showing [_File] marked [New] hover [_File] owner Button
HOME: showing [_File] marked [New] hover [_File] owner Button
UP: showing [_File] marked [Exit] hover [_File] owner Button
PAGE_DOWN: showing [_File] marked [Exit] hover [_File] owner Button
ESCAPE: showing [] marked [] hover [] owner Button
F10: showing [] marked [] hover [_File] owner Button
DOWN: showing [_File] marked [New] hover [_File] owner Button
UP: showing [_File] marked [Exit] hover [_File] owner Button
ESCAPE: showing [] marked [] hover [] owner Button
)");
}
