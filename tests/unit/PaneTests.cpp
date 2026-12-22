// SPDX-License-Identifier: MIT
#include "UiFixture.hpp"

#include "CNAUI/scene/control/Accordion.hpp"
#include "CNAUI/scene/control/Button.hpp"
#include "CNAUI/scene/control/Label.hpp"
#include "CNAUI/scene/control/SplitMenuButton.hpp"
#include "CNAUI/scene/control/SplitPane.hpp"
#include "CNAUI/scene/control/TabPane.hpp"
#include "CNAUI/scene/control/ToolBar.hpp"
#include "CNAUI/scene/control/TitledPane.hpp"
#include "CNAUI/scene/layout/GridPane.hpp"
#include "CNAUI/scene/layout/Pane.hpp"
#include "CNAUI/scene/layout/StackPane.hpp"
#include "CNAUI/scene/layout/VBox.hpp"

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
