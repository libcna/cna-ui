// SPDX-License-Identifier: MIT
#include "UiFixture.hpp"

#include <format>

#include "CNAUI/detail/JavaFormat.hpp"
#include "CNAUI/scene/control/Accordion.hpp"
#include "CNAUI/scene/control/Button.hpp"
#include "CNAUI/scene/control/CheckBox.hpp"
#include "CNAUI/scene/control/ChoiceBox.hpp"
#include "CNAUI/scene/control/ComboBox.hpp"
#include "CNAUI/scene/control/DatePicker.hpp"
#include "CNAUI/scene/control/Label.hpp"
#include "CNAUI/scene/control/MenuBar.hpp"
#include "CNAUI/scene/control/RadioButton.hpp"
#include "CNAUI/scene/control/Spinner.hpp"
#include "CNAUI/scene/control/SplitMenuButton.hpp"
#include "CNAUI/scene/control/SplitPane.hpp"
#include "CNAUI/scene/control/TabPane.hpp"
#include "CNAUI/scene/control/TextArea.hpp"
#include "CNAUI/scene/control/TextField.hpp"
#include "CNAUI/scene/control/ToolBar.hpp"
#include "CNAUI/scene/control/TitledPane.hpp"
#include "CNAUI/scene/layout/BorderPane.hpp"
#include "CNAUI/scene/layout/GridPane.hpp"
#include "CNAUI/scene/layout/HBox.hpp"
#include "CNAUI/scene/layout/Pane.hpp"
#include "CNAUI/scene/layout/StackPane.hpp"
#include "CNAUI/scene/layout/VBox.hpp"
#include "CNAUI/scene/shape/Rectangle.hpp"

using namespace cnaui::scene;
using namespace cnaui::scene::control;
using namespace cnaui::scene::layout;

class Panes : public cnaui::test::UiTest
{
protected:
    static std::shared_ptr<Region> box(double w = 100, double h = 50)
    {
        auto result = std::make_shared<Region>();
        result->setPrefSize(w, h);
        result->setMinSize(10, 10);
        return result;
    }
    /// A pane that gives its child exactly this size.
    std::shared_ptr<Pane> sized(const std::shared_ptr<Region>& child, double w, double h)
    {
        child->setMinSize(w, h);
        child->setPrefSize(w, h);
        child->setMaxSize(w, h);
        return std::make_shared<Pane>(child);
    }
};

TEST_F(Panes, SplitPaneDividers) // numbers observed in JavaFX 21, whose dividers are as thick as ours
{
    auto a = box(), b = box(), c = box();
    auto split = std::make_shared<SplitPane>(a, b, c);
    EXPECT_EQ(split->getDividerPositions(), (std::vector<double>{0.5, 0.5}));
    show(sized(split, 400, 100), 900, 300);
    split->setDividerPositions(0.2, 0.5);
    frame();
    EXPECT_NEAR(split->getDividerPositions()[0], 0.2, 0.003);
    EXPECT_NEAR(split->getDividerPositions()[1], 0.5, 0.003);
    split->setMinWidth(800);
    split->setMaxWidth(800);
    frame();
    EXPECT_NEAR(split->getDividerPositions()[0], 0.267, 0.003);
    EXPECT_NEAR(split->getDividerPositions()[1], 0.584, 0.003);
    SplitPane::setResizableWithParent(*a, false);
    split->setMinWidth(400);
    split->setMaxWidth(400);
    frame();
    EXPECT_NEAR(split->getDividerPositions()[0], 0.535, 0.003);
    EXPECT_NEAR(split->getDividerPositions()[1], 0.668, 0.003);
    split->setDividerPosition(0, 0.9); // stops at the next one
    frame();
    EXPECT_NEAR(split->getDividerPositions()[0], 0.628, 0.003);
    EXPECT_NEAR(split->getDividerPositions()[1], 0.668, 0.003);
    EXPECT_EQ(b->getWidth(), 10);
    const auto bars = split->lookupAll(".split-pane-divider");
    const auto from = center(*bars.at(0));
    drag(from, {from.getX() - 100, from.getY()});
    frame();
    EXPECT_NEAR(b->getWidth(), 110, 1);
    split->getItems().add(box());
    EXPECT_EQ(split->getDividers().size(), 3);
    split->getItems().clear();
    frame();
    EXPECT_EQ(split->getDividers().size(), 0);
}

TEST_F(Panes, TitledPaneAndAccordion)
{
    auto one = std::make_shared<TitledPane>("one", box()), two = std::make_shared<TitledPane>("two", box(120, 70));
    auto accordion = std::make_shared<Accordion>(one, two);
    EXPECT_TRUE(one->isExpanded() && two->isExpanded());
    EXPECT_EQ(accordion->getExpandedPane(), nullptr);
    show(sized(accordion, 200, 250));
    EXPECT_FALSE(one->isExpanded() || two->isExpanded()); // JavaFX 21: the skin closes all but the expanded pane
    const double title = one->getHeight();
    EXPECT_NEAR(title, 26, 2);
    accordion->setExpandedPane(one);
    EXPECT_TRUE(one->isExpanded());
    for (int i = 0; i < 30; ++i)
        frame();
    EXPECT_EQ(one->getHeight(), 250 - title);
    click(*two->lookup(".title"));
    EXPECT_FALSE(one->isExpanded());
    EXPECT_EQ(accordion->getExpandedPane(), two);
    frame(std::chrono::milliseconds(80));
    frame(std::chrono::milliseconds(80));
    EXPECT_GT(one->getHeight(), title);
    EXPECT_GT(two->getHeight(), title); // on the way
    EXPECT_NEAR(one->getHeight() + two->getHeight(), 250, 0.01);
    for (int i = 0; i < 30; ++i)
        frame();
    EXPECT_EQ(one->getHeight(), title);
    type(KeyCode::SPACE);
    EXPECT_FALSE(two->isExpanded());
    EXPECT_EQ(accordion->getExpandedPane(), nullptr);
    type(KeyCode::UP);
    EXPECT_TRUE(one->isFocused());
    one->setCollapsible(false);
    type(KeyCode::SPACE);
    EXPECT_FALSE(one->isExpanded());
    accordion->setExpandedPane(two);
    accordion->getPanes().remove(two);
    EXPECT_EQ(accordion->getExpandedPane(), nullptr);
}

TEST_F(Panes, AccordionPrefWidthLeavesOutItsInsetsLikeJavaFX)
{
    // JavaFX 21 (tools/javafx-probes/AccordionWidthLab): the preferred width of an Accordion is that of its widest
    // pane, whatever its padding and border; its least width and its preferred height do add them. A padded
    // Accordion as the root of a scene therefore gives its panes less than they want.
    auto one = std::make_shared<TitledPane>("one", box(200, 50)), two = std::make_shared<TitledPane>("two", box(120, 70));
    auto accordion = std::make_shared<Accordion>(one, two);
    accordion->setExpandedPane(one);
    show(accordion);
    const double paneWidth = one->prefWidth(-1), paneMin = std::max(one->minWidth(-1), two->minWidth(-1));
    const double plainHeight = accordion->prefHeight(-1);
    EXPECT_EQ(accordion->prefWidth(-1), paneWidth);
    accordion->setStyle("-fx-padding: 10; -fx-border-style: solid inside; -fx-border-width: 2; -fx-border-insets: 5; -fx-border-color: blue;");
    frame();
    EXPECT_EQ(accordion->getInsets().getLeft(), 17);
    EXPECT_EQ(accordion->prefWidth(-1), paneWidth);
    EXPECT_EQ(accordion->minWidth(-1), paneMin + 34);
    EXPECT_EQ(accordion->prefHeight(-1), plainHeight + 34);
}

TEST_F(Panes, TabSelection)
{
    auto a = std::make_shared<Tab>("a", box()), b = std::make_shared<Tab>("b", box(200, 80)), c = std::make_shared<Tab>("c");
    auto pane = std::make_shared<TabPane>();
    EXPECT_EQ(pane->getSelectionModel()->getSelectedIndex(), -1);
    pane->getTabs().addAll(a, b, c);
    const auto model = pane->getSelectionModel();
    EXPECT_EQ(model->getSelectedIndex(), 0);
    EXPECT_TRUE(a->isSelected());
    show(sized(pane, 400, 200));
    std::string log;
    b->setOnSelectionChanged([&](const cnaui::event::Event&) { log += b->isSelected() ? "b+ " : "b- "; });
    const auto tabs = pane->lookupAll(".tab");
    click(*tabs.at(1));
    EXPECT_EQ(model->getSelectedItem(), b);
    EXPECT_TRUE(b->getContent()->getParent()->isVisible());
    EXPECT_FALSE(a->getContent()->getParent()->isVisible());
    type(KeyCode::RIGHT);
    EXPECT_EQ(model->getSelectedIndex(), 2);
    type(KeyCode::RIGHT);
    EXPECT_EQ(model->getSelectedIndex(), 0);
    EXPECT_EQ(log, "b+ b- ");
    b->setDisable(true);
    type(KeyCode::TAB, {.control = true});
    EXPECT_EQ(model->getSelectedIndex(), 2);
    b->setDisable(false);
    model->select(1);
    pane->getTabs().remove(b);
    EXPECT_EQ(model->getSelectedItem(), a);
    EXPECT_EQ(b->getTabPane(), nullptr);
    EXPECT_FALSE(b->isSelected());
    model->select(1);
    pane->getTabs().add(0, b);
    EXPECT_EQ(model->getSelectedIndex(), 2);
    pane->getTabs().remove(c);
    EXPECT_EQ(model->getSelectedIndex(), 1);
    EXPECT_EQ(model->getSelectedItem(), a);
    pane->getTabs().clear();
    EXPECT_EQ(model->getSelectedIndex(), -1);
    EXPECT_EQ(model->getSelectedItem(), nullptr);
}

TEST_F(Panes, TheGraphicOfATabLeavesItsHeightLikeJavaFX)
{
    // JavaFX 21 (tools/javafx-probes/TabGraphicLab): a tab is as high with a graphic of 19, 20 or 30 as with none, 26
    // at the font of 13 (31 the header); a graphic that is higher sticks out of the middle of the label.
    const auto header = [](const std::shared_ptr<TabPane>& pane) { return pane->lookup(".tab-header-area")->getLayoutBounds().getHeight(); };
    auto plain = std::make_shared<TabPane>(std::make_shared<Tab>("General", std::make_shared<Label>("content")), std::make_shared<Tab>("Address", std::make_shared<Label>("content")));
    auto icons = std::make_shared<TabPane>(std::make_shared<Tab>("General", std::make_shared<Label>("content")), std::make_shared<Tab>("Address", std::make_shared<Label>("content")));
    icons->getTabs().get(0)->setGraphic(std::make_shared<shape::Rectangle>(19, 30));
    icons->getTabs().get(1)->setGraphic(std::make_shared<shape::Rectangle>(20, 20));
    show(std::make_shared<VBox>(plain, icons));
    EXPECT_EQ(header(plain), 31);
    EXPECT_EQ(header(icons), 31);
    for (const auto& tab : icons->lookupAll(".tab"))
        EXPECT_EQ(tab->getLayoutBounds().getHeight(), 26);
    const auto& graphic = *icons->getTabs().get(1)->getGraphic();
    const auto top = graphic.localToScene(0, 0).getY() - icons->lookup(".tab")->localToScene(0, 0).getY();
    EXPECT_NEAR(top, 3, 1); // JavaFX: the label of 20 at 2 in a container at 1
}

TEST_F(Panes, TabClosing)
{
    auto a = std::make_shared<Tab>("a"), b = std::make_shared<Tab>("b");
    auto pane = std::make_shared<TabPane>(a, b);
    show(sized(pane, 400, 200));
    std::string log;
    bool allow = false;
    a->setOnCloseRequest([&](cnaui::event::Event& event) {
        log += "request ";
        if (!allow)
            event.consume();
    });
    a->setOnClosed([&](cnaui::event::Event&) { log += "closed "; });
    click(*pane->lookup(".tab-close-button"));
    EXPECT_EQ(pane->getTabs().size(), 2);
    allow = true;
    click(*pane->lookup(".tab-close-button"));
    EXPECT_EQ(pane->getTabs().size(), 1);
    EXPECT_EQ(log, "request request closed ");
    EXPECT_TRUE(b->isSelected());
    b->setClosable(false);
    frame();
    EXPECT_FALSE(pane->lookup(".tab-close-button")->isVisible());
    // At the side the row of tabs is turned around.
    pane->setSide(cnaui::geometry::Side::LEFT);
    frame();
    const auto box = pane->lookup(".tab-header-area")->getBoundsInParent();
    EXPECT_NEAR(box.getMinX(), 0, 0.01);
    EXPECT_NEAR(box.getHeight(), 200, 0.01);
    click(center(*pane->lookup(".tab")));
    EXPECT_TRUE(pane->isFocused());
}

TEST_F(Panes, ToolBarOverflow)
{
    std::string log;
    auto bar = std::make_shared<ToolBar>();
    for (const char* name : {"one", "two", "three", "four"})
    {
        auto button = std::make_shared<Button>(name);
        button->setOnAction([&log, name](const cnaui::event::ActionEvent&) { log += name; });
        bar->getItems().add(button);
    }
    bar->setMaxWidth(140); // room for two
    show(std::make_shared<VBox>(bar));
    const auto more = bar->lookup(".tool-bar-overflow-button");
    EXPECT_TRUE(more->isVisible());
    const auto last = bar->getItems().get(3);
    EXPECT_NE(last->getScene(), scene.get());
    EXPECT_GT(bar->getItems().get(1)->getLayoutX(), bar->getItems().get(0)->getLayoutBounds().getWidth() + 3); // spacing
    click(*more);
    frame();
    ASSERT_NE(last->getScene(), nullptr);
    const auto at = last->localToScreen(last->getLayoutBounds());
    click(Point2D(at.getCenterX(), at.getCenterY()));
    EXPECT_EQ(log, "four");
    bar->setMaxWidth(Region::MAX_VALUE);
    frame();
    frame();
    EXPECT_FALSE(more->isVisible());
    EXPECT_EQ(last->getScene(), scene.get());
}

TEST_F(Panes, MenuButtons)
{
    std::string log;
    auto item = std::make_shared<MenuItem>("item");
    item->setOnAction([&] { log += "item "; });
    auto menu = std::make_shared<MenuButton>("menu", nullptr, item);
    auto item2 = std::make_shared<MenuItem>("other");
    auto split = std::make_shared<SplitMenuButton>(item2);
    split->setText("split");
    split->setOnAction([&] { log += "split "; });
    menu->setOnShowing([&] { log += "showing "; });
    menu->setOnHidden([&] { log += "hidden "; });
    show(std::make_shared<VBox>(menu, split));
    click(*menu);
    EXPECT_TRUE(menu->isShowing());
    type(KeyCode::DOWN);
    type(KeyCode::ENTER);
    EXPECT_FALSE(menu->isShowing());
    EXPECT_EQ(log, "showing hidden item ");
    log.clear();
    click(split->localToScene(Point2D(10, 10)));
    EXPECT_EQ(log, "split ");
    EXPECT_FALSE(split->isShowing());
    click(*split->lookup(".arrow-button"));
    EXPECT_TRUE(split->isShowing());
    click(*split->lookup(".arrow-button")); // the click outside of the menu closes it
    EXPECT_FALSE(split->isShowing());
    EXPECT_EQ(log, "split ");
}

TEST_F(Panes, TabIsDisabledWithItsPane)
{
    auto tab = std::make_shared<Tab>("One");
    auto pane = std::make_shared<TabPane>(tab);
    EXPECT_FALSE(tab->isDisabled());
    pane->setDisable(true);
    EXPECT_TRUE(tab->isDisabled());
    EXPECT_FALSE(tab->isDisable());
    pane->getTabs().clear();
    EXPECT_FALSE(tab->isDisabled());
    tab->setDisable(true);
    EXPECT_TRUE(tab->isDisabled());
}

TEST_F(Panes, TabsAreDragged)
{
    auto a = std::make_shared<Tab>("aaaa", box()), b = std::make_shared<Tab>("bbbb", box()), c = std::make_shared<Tab>("cccc", box());
    auto pane = std::make_shared<TabPane>(a, b, c);
    show(sized(pane, 400, 200));
    const auto order = [&] {
        std::string text;
        for (const auto& tab : pane->getTabs())
            text += tab->getText().substr(0, 1);
        return text;
    };
    const auto middle = [&](int i) {
        const auto box = pane->lookupAll(".tab").at(static_cast<std::size_t>(i))->localToScreen(pane->lookupAll(".tab").at(static_cast<std::size_t>(i))->getLayoutBounds());
        return Point2D(box.getCenterX(), box.getCenterY());
    };
    const auto from = middle(0), to = middle(2);
    drag(from, to);
    EXPECT_EQ(order(), "abc"); // fixed by default
    pane->setTabDragPolicy(TabPane::TabDragPolicy::REORDER);
    press(from);
    for (double x = from.getX(); x <= to.getX(); x += 5)
        host.mouseMoved({x, from.getY()});
    EXPECT_EQ(order(), "bca");
    release(to);
    frame();
    EXPECT_TRUE(a->isSelected());
    EXPECT_EQ(pane->getSelectionModel()->getSelectedIndex(), 2);
    EXPECT_EQ(pane->lookupAll(".tab").at(2)->getTranslateX(), 0);
    pane->setSide(cnaui::geometry::Side::LEFT);
    frame();
    EXPECT_GT(middle(2).getY(), middle(0).getY());
    drag(middle(2), middle(0));
    EXPECT_EQ(order(), "abc");
}

TEST_F(Panes, GraphicsOfTabsStayUpright)
{
    auto tab = std::make_shared<Tab>("t", box());
    auto graphic = std::make_shared<Region>();
    graphic->setPrefSize(20, 10);
    graphic->setMaxSize(20, 10);
    tab->setGraphic(graphic);
    auto pane = std::make_shared<TabPane>(tab);
    show(sized(pane, 400, 200));
    const auto wide = [&] {
        const auto box = graphic->localToScene(graphic->getLayoutBounds());
        return box.getWidth() > box.getHeight();
    };
    EXPECT_TRUE(wide());
    pane->setSide(cnaui::geometry::Side::RIGHT);
    frame();
    EXPECT_TRUE(wide());
    pane->setRotateGraphic(true);
    frame();
    EXPECT_FALSE(wide());
}

TEST_F(Panes, LabelPaddingComesFromStyles)
{
    auto label = std::make_shared<Label>("text");
    show(std::make_shared<Pane>(label));
    const double w = label->getWidth(), h = label->getHeight();
    label->setStyle("-fx-label-padding: 1 2 3 4");
    frame();
    EXPECT_NEAR(label->getWidth(), w + 6, 1e-6);
    EXPECT_NEAR(label->getHeight(), h + 4, 1e-6);
    EXPECT_EQ(label->getLabelPadding(), cnaui::geometry::Insets(1, 2, 3, 4));
}

// As measured in JavaFX 21: a layout pane that is the content of a titled pane gets 0.8em of padding from the style sheet.
TEST_F(Panes, ContentOfATitledPaneGetsPadding)
{
    auto vbox = std::make_shared<VBox>(), own = std::make_shared<VBox>(), deep = std::make_shared<VBox>();
    auto grid = std::make_shared<GridPane>();
    auto region = std::make_shared<Region>();
    auto label = std::make_shared<Label>("x");
    own->setPadding(cnaui::geometry::Insets(3));
    show(std::make_shared<VBox>(std::make_shared<TitledPane>("a", vbox), std::make_shared<TitledPane>("b", grid), std::make_shared<TitledPane>("c", region),
                                std::make_shared<TitledPane>("d", label), std::make_shared<TitledPane>("e", own), std::make_shared<TitledPane>("f", std::make_shared<StackPane>(deep))),
         300, 400);
    frame();
    const double em = vbox->getScene() != nullptr ? 0.8 * label->getFont().getSize() : 0;
    EXPECT_NEAR(vbox->getPadding().getTop(), em, 0.01);
    EXPECT_NEAR(vbox->getPadding().getLeft(), em, 0.01);
    EXPECT_NEAR(grid->getPadding().getTop(), em, 0.01);
    EXPECT_EQ(region->getPadding().getTop(), 0);
    EXPECT_EQ(label->getPadding().getTop(), 0);
    EXPECT_EQ(own->getPadding().getTop(), 3); // what the program sets stays
    EXPECT_EQ(deep->getPadding().getTop(), 0); // only the content itself
}

// The order in which Tab goes through a form, as recorded in JavaFX 21 with the same controls.
TEST_F(Panes, TabOrderOfAForm)
{
    using cnaui::collections::FXCollections;
    auto name = std::make_shared<TextField>("Ada"), port = std::make_shared<TextField>("8080");
    auto language = std::make_shared<ComboBox<std::string>>(FXCollections::observableArrayList<std::string>("English", "Czech"));
    auto startup = std::make_shared<ChoiceBox<std::string>>(FXCollections::observableArrayList<std::string>("Empty", "Last"));
    auto backups = std::make_shared<Spinner<int>>(0, 20, 3);
    auto since = std::make_shared<DatePicker>(std::chrono::year(2024) / 2 / 29);
    auto autosave = std::make_shared<CheckBox>("Save automatically");
    auto endings = std::make_shared<ToggleGroup>();
    auto unixEnds = std::make_shared<RadioButton>("Unix"), windowsEnds = std::make_shared<RadioButton>("Windows");
    unixEnds->setToggleGroup(endings);
    windowsEnds->setToggleGroup(endings);
    unixEnds->setSelected(true);
    auto form = std::make_shared<GridPane>();
    form->addRow(0, std::make_shared<Label>("Name"), name);
    form->addRow(1, std::make_shared<Label>("Port"), port);
    form->addRow(2, std::make_shared<Label>("Language"), language);
    form->addRow(3, std::make_shared<Label>("At start"), startup);
    form->addRow(4, std::make_shared<Label>("Backups"), backups);
    form->addRow(5, std::make_shared<Label>("Since"), since);
    form->add(autosave, 1, 6);
    form->addRow(7, std::make_shared<Label>("Line ends"), std::make_shared<HBox>(12, unixEnds, windowsEnds));
    auto tabs = std::make_shared<TabPane>(std::make_shared<Tab>("General", form), std::make_shared<Tab>("Other", std::make_shared<Label>("x")));
    auto summary = std::make_shared<TextArea>("summary");
    summary->setEditable(false);
    auto apply = std::make_shared<Button>("Apply"), reset = std::make_shared<Button>("Reset");
    apply->setDisable(true);
    reset->setDisable(true);
    show(std::make_shared<VBox>(std::make_shared<MenuBar>(std::make_shared<Menu>("View")), tabs, summary, std::make_shared<HBox>(apply, reset)), 520, 520);
    frame();

    const auto owner = [&]() -> std::string {
        Node* node = scene->getFocusOwner();
        const std::pair<Node*, const char*> known[] = {{tabs.get(), "tabs"},       {name.get(), "name"},         {port.get(), "port"},          {language.get(), "language"}, {startup.get(), "startup"},
                                                         {backups.get(), "backups"}, {since.get(), "since"},       {autosave.get(), "autosave"},  {unixEnds.get(), "unix"},     {windowsEnds.get(), "windows"},
                                                         {summary.get(), "summary"}, {apply.get(), "apply"}};
        for (; node != nullptr; node = node->getParent()) // an editor inside a control counts as the control
            for (const auto& [which, text] : known)
                if (which == node)
                    return text;
        return "other";
    };
    std::string order = owner();
    for (int i = 0; i < 11; ++i)
    {
        type(KeyCode::TAB);
        order += " " + owner();
    }
    EXPECT_EQ(order, "tabs name port language startup backups since autosave unix summary tabs name");
    std::string back;
    for (int i = 0; i < 3; ++i)
    {
        type(KeyCode::TAB, {.shift = true});
        back += owner() + " ";
    }
    EXPECT_EQ(back, "tabs summary unix ");

    // A group without a selected toggle is visited whole, and so are toggles without a group.
    auto first = std::make_shared<Button>("first"), last = std::make_shared<Button>("last");
    auto none = std::make_shared<ToggleGroup>(), some = std::make_shared<ToggleGroup>(), toggles = std::make_shared<ToggleGroup>();
    auto a1 = std::make_shared<RadioButton>("a1"), a2 = std::make_shared<RadioButton>("a2"), b1 = std::make_shared<RadioButton>("b1"), b2 = std::make_shared<RadioButton>("b2"),
         b3 = std::make_shared<RadioButton>("b3"), free = std::make_shared<RadioButton>("free");
    auto c1 = std::make_shared<ToggleButton>("c1"), c2 = std::make_shared<ToggleButton>("c2");
    a1->setToggleGroup(none);
    a2->setToggleGroup(none);
    b1->setToggleGroup(some);
    b2->setToggleGroup(some);
    b3->setToggleGroup(some);
    c1->setToggleGroup(toggles);
    c2->setToggleGroup(toggles);
    b2->setSelected(true);
    c1->setSelected(true);
    show(std::make_shared<VBox>(first, a1, a2, b1, b2, b3, c1, c2, free, last), 240, 320);
    first->requestFocus();
    const auto text = [&] { return dynamic_cast<Labeled*>(scene->getFocusOwner())->getText(); };
    std::string visited;
    for (int i = 0; i < 7; ++i)
    {
        type(KeyCode::TAB);
        visited += text() + " ";
    }
    EXPECT_EQ(visited, "a1 a2 b2 c1 free last first ");
    visited.clear();
    for (int i = 0; i < 4; ++i)
    {
        type(KeyCode::TAB, {.shift = true});
        visited += text() + " ";
    }
    EXPECT_EQ(visited, "last free c1 b2 ");
}

// JavaFX 21, tools/javafx-probes/BorderOverflowLab.java (borderoverflow-fx.txt): a BorderPane gives its center at least
// its least size and lets it reach out past its right and bottom edge, moving the right and bottom parts out too; a
// StackPane centres a child larger than itself, which then begins left of it.
TEST_F(Panes, CentersThatDoNotFitLikeJavaFX)
{
    const auto box = [](double min, double pref) {
        auto r = std::make_shared<Region>();
        r->setMinWidth(min);
        r->setPrefWidth(pref);
        r->setPrefHeight(50);
        return r;
    };
    auto tree = box(200, 236), sample = box(760, 760), side = box(100, 150);
    auto title = std::make_shared<Label>("Title");
    auto area = std::make_shared<StackPane>(sample);
    auto right = std::make_shared<BorderPane>(area, title, side, nullptr, nullptr);
    auto outer = std::make_shared<BorderPane>(right, nullptr, nullptr, nullptr, tree);
    auto stackOnly = std::make_shared<StackPane>(box(760, 760));
    auto root = std::make_shared<VBox>(outer, std::make_shared<Pane>(stackOnly));
    show(root, 900, 300);
    stackOnly->resize(500, 60);
    stackOnly->layout();
    std::string shown;
    const std::vector<std::pair<std::string, std::shared_ptr<Region>>> parts = {{"tree", tree}, {"right", right}, {"title", title}, {"area", area}, {"sample", sample}, {"side", side}};
    for (const auto& [name, part] : parts)
        shown += name + " at " + std::format("{:.2f}", part->getLayoutX()) + " width " + std::format("{:.2f}", part->getWidth()) + "\n";
    const auto& inner = static_cast<Region&>(*stackOnly->getChildren().get(0));
    shown += "stack 500 wide: child at " + std::format("{:.2f}", inner.getLayoutX()) + " width " + std::format("{:.2f}", inner.getWidth()) + "\n";

    // The same BorderPane as the root of a scene narrower than its least width (the browser of the Ensemble8 samples).
    auto tree2 = box(200, 236), sample2 = box(760, 760), side2 = box(100, 150);
    auto right2 = std::make_shared<BorderPane>(std::make_shared<StackPane>(sample2), std::make_shared<Label>("Title"), side2, nullptr, nullptr);
    auto outer2 = std::make_shared<BorderPane>(right2, nullptr, nullptr, nullptr, tree2);
    show(outer2, 900, 300);
    shown += "as root 900 wide: outer width " + std::format("{:.2f}", outer2->getWidth()) + ", tree at " + std::format("{:.2f}", tree2->getLayoutX()) + " width " +
             std::format("{:.2f}", tree2->getWidth()) + ", right at " + std::format("{:.2f}", right2->getLayoutX()) + " width " + std::format("{:.2f}", right2->getWidth()) + "\n";

    // And one too low for its center.
    auto top3 = box(10, 10), bottom3 = box(10, 10), center3 = box(10, 10), left3 = box(30, 30);
    top3->setPrefHeight(40);
    bottom3->setPrefHeight(30);
    center3->setMinHeight(400);
    center3->setPrefHeight(400);
    left3->setPrefHeight(100);
    auto outer3 = std::make_shared<BorderPane>(center3, top3, nullptr, bottom3, left3);
    show(outer3, 300, 200);
    shown += "as root 200 high: center at " + std::format("{:.2f},{:.2f}", center3->getLayoutX(), center3->getLayoutY()) + " size " +
             std::format("{:.2f}x{:.2f}", center3->getWidth(), center3->getHeight()) + ", left at " + std::format("{:.2f}", left3->getLayoutY()) + " height " +
             std::format("{:.2f}", left3->getHeight()) + ", bottom at " + std::format("{:.2f}", bottom3->getLayoutY()) + "\n";
    EXPECT_EQ(shown, R"(tree at 0.00 width 236.00
right at 236.00 width 910.00
title at 0.00 width 29.00
area at 0.00 width 760.00
sample at 0.00 width 760.00
side at 760.00 width 150.00
stack 500 wide: child at -130.00 width 760.00
as root 900 wide: outer width 900.00, tree at 0.00 width 236.00, right at 236.00 width 910.00
as root 200 high: center at 30.00,40.00 size 270.00x400.00, left at 40.00 height 400.00, bottom at 440.00
)");
}

// JavaFX 21, tools/javafx-probes/SplitRemoveLab.java (splitremove-fx.txt): items removed from a SplitPane that is showing
// take their dividers with them, the rest keep their places; a divider keeps the middle of its bar at a whole pixel.
// CNAUI threw "Index 0, Size 0" here.
TEST_F(Panes, ItemsComeAndGoInAShownSplitPane)
{
    // The bars follow the dividers whatever order the listeners of the items run in: removing or adding an item of a
    // shown SplitPane lays out without "Index 0, Size 0", with one bar per divider.
    const auto region = [] { return std::make_shared<Region>(); };
    auto split = std::make_shared<SplitPane>(region(), region());
    show(split, 400, 100);
    const auto check = [&](int items) {
        frame();
        EXPECT_EQ(split->getItems().size(), items);
        EXPECT_EQ(split->getDividers().size(), std::max(0, items - 1));
        EXPECT_EQ(static_cast<int>(split->lookupAll(".split-pane-divider").size()), std::max(0, items - 1));
    };
    check(2);
    split->getItems().add(region());
    check(3);
    split->getItems().add(1, region());
    check(4);
    split->getItems().removeAt(2);
    check(3);
    split->getItems().removeAt(0);
    check(2);
    split->getItems().clear();
    check(0);
    split->getItems().add(region());
    check(1);
    split->getItems().addAll(region(), region());
    check(3);
    split->getItems().setAll(std::vector<NodePtr>{region(), region()});
    check(2);
}

TEST_F(Panes, ItemsLeaveASplitPaneLikeJavaFX)
{
    const auto named = [](const char* name) {
        auto r = std::make_shared<Region>();
        r->setId(name);
        return r;
    };
    auto a = named("a"), b = named("b"), c = named("c");
    auto split = std::make_shared<SplitPane>(a, b, c);
    show(split, 400, 100);
    const auto state = [&] {
        std::string s = "dividers " + std::to_string(split->getDividers().size()) + " [";
        const auto positions = split->getDividerPositions();
        for (std::size_t i = 0; i < positions.size(); ++i)
            s += (i > 0 ? ", " : "") + cnaui::detail::javaText(positions[i]);
        s += "], widths";
        for (const auto& item : split->getItems())
            s += " " + item->getId() + "=" + std::format("{:.1f}", static_cast<const Region&>(*item).getWidth());
        return s;
    };
    split->setDividerPositions(0.3, 0.6);
    frame();
    std::string shown = "three: " + state() + "\n";
    split->getItems().remove(b);
    frame();
    shown += "b removed: " + state() + "\n";
    split->getItems().remove(c);
    frame();
    shown += "c removed: " + state() + "\n";
    split->getItems().remove(a);
    frame();
    shown += "a removed: " + state() + "\n";
    split->getItems().addAll(a, b);
    frame();
    shown += "a and b added: " + state() + "\n";
    EXPECT_EQ(shown, R"(three: dividers 2 [0.2989949748743719, 0.6005025125628141], widths a=116.0 b=114.0 c=156.0
b removed: dividers 1 [0.2989949748743719], widths a=116.0 c=276.0
c removed: dividers 0 [], widths a=398.0
a removed: dividers 0 [], widths
a and b added: dividers 1 [0.5], widths a=196.0 b=196.0
)");
}
