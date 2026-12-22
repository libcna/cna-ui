// SPDX-License-Identifier: MIT
// Expected values were observed in JavaFX 21 unless a comment says otherwise.
#include <gtest/gtest.h>

#include "CNAUI/geometry/NodeOrientation.hpp"
#include "CNAUI/scene/canvas/Canvas.hpp"
#include "CNAUI/scene/control/Button.hpp"
#include "CNAUI/scene/control/ComboBox.hpp"
#include "CNAUI/scene/control/ContextMenu.hpp"
#include "CNAUI/scene/control/ListView.hpp"
#include "CNAUI/scene/control/RadioButton.hpp"
#include "CNAUI/scene/control/ScrollPane.hpp"
#include "CNAUI/scene/control/Slider.hpp"
#include "CNAUI/scene/control/SplitPane.hpp"
#include "CNAUI/scene/control/TabPane.hpp"
#include "CNAUI/scene/control/TextField.hpp"
#include "CNAUI/scene/control/ToggleGroup.hpp"
#include "CNAUI/scene/control/TreeView.hpp"
#include "CNAUI/scene/layout/HBox.hpp"
#include "CNAUI/scene/layout/VBox.hpp"
#include "CNAUI/scene/shape/Rectangle.hpp"
#include "CNAUI/scene/text/TextFlow.hpp"
#include "../support/UiFixture.hpp"

using namespace cnaui::scene;
using namespace cnaui::scene::control;
using cnaui::geometry::NodeOrientation;
using cnaui::geometry::Point2D;
using input::KeyCode;

namespace
{
    class Orientations : public cnaui::test::UiTest
    {
    protected:
        void showMirrored(const std::shared_ptr<Parent>& root, double width = 400, double height = 300)
        {
            show(root, width, height);
            scene->setNodeOrientation(NodeOrientation::RIGHT_TO_LEFT);
            frame();
        }
        static double left(const Node& node) { return node.localToScene(node.getLayoutBounds()).getMinX(); }
        static double right(const Node& node) { return node.localToScene(node.getLayoutBounds()).getMaxX(); }
    };
}

TEST_F(Orientations, MirrorsEverythingButTextsAndImages)
{
    auto box = std::make_shared<shape::Rectangle>(30, 10);
    auto text = std::make_shared<text::Text>("Hello");
    auto canvas = std::make_shared<canvas::Canvas>(20, 10);
    auto inner = std::make_shared<layout::Pane>(std::make_shared<shape::Rectangle>(5, 5));
    inner->setNodeOrientation(NodeOrientation::LEFT_TO_RIGHT);
    inner->setPrefSize(50, 20);
    auto row = std::make_shared<layout::HBox>(10, box, text, canvas, inner);
    show(row);
    EXPECT_EQ(scene->getNodeOrientation(), NodeOrientation::INHERIT);
    EXPECT_EQ(scene->getEffectiveNodeOrientation(), NodeOrientation::LEFT_TO_RIGHT);
    scene->setNodeOrientation(NodeOrientation::RIGHT_TO_LEFT);
    frame();
    EXPECT_EQ(box->getEffectiveNodeOrientation(), NodeOrientation::RIGHT_TO_LEFT);
    EXPECT_EQ(box->getLayoutX(), 0); // the layout does not notice
    EXPECT_EQ(box->localToScene(Point2D(0, 0)).getX(), 400);
    EXPECT_EQ(box->getLocalToParentTransform().getMxx(), 1);
    EXPECT_FALSE(text->usesMirroring());
    EXPECT_EQ(text->getEffectiveNodeOrientation(), NodeOrientation::RIGHT_TO_LEFT);
    EXPECT_EQ(text->getLocalToParentTransform().getMxx(), -1);
    EXPECT_EQ(text->getLocalToSceneTransform().getMxx(), 1);
    EXPECT_NEAR(right(*text), 360, 0.01);
    EXPECT_EQ(canvas->getEffectiveNodeOrientation(), NodeOrientation::LEFT_TO_RIGHT);
    EXPECT_EQ(canvas->getLocalToSceneTransform().getMxx(), 1);
    EXPECT_EQ(inner->getLocalToSceneTransform().getMxx(), 1);
    EXPECT_EQ(left(*inner->getChildren().get(0)), left(*inner));
    // Back again.
    scene->setNodeOrientation(NodeOrientation::INHERIT);
    frame();
    EXPECT_EQ(left(*box), 0);
    EXPECT_EQ(text->getLocalToParentTransform().getMxx(), 1);
    // Outside of the tree a node has no parent to inherit from.
    row->setNodeOrientation(NodeOrientation::RIGHT_TO_LEFT);
    EXPECT_EQ(box->getEffectiveNodeOrientation(), NodeOrientation::RIGHT_TO_LEFT);
    row->getChildren().remove(box);
    EXPECT_EQ(box->getEffectiveNodeOrientation(), NodeOrientation::LEFT_TO_RIGHT);
}

TEST_F(Orientations, TheMirrorComesAfterTheOtherTransformations)
{
    auto inner = std::make_shared<layout::Pane>();
    inner->setNodeOrientation(NodeOrientation::LEFT_TO_RIGHT);
    inner->setMinSize(100, 20);
    inner->setMaxSize(100, 20);
    inner->setRotate(30);
    inner->setTranslateX(7);
    showMirrored(std::make_shared<layout::VBox>(inner));
    const auto& m = inner->getLocalToParentTransform();
    EXPECT_NEAR(m.getMxx(), -0.866, 0.001);
    EXPECT_NEAR(m.getMxy(), -0.5, 0.001);
    EXPECT_NEAR(m.getTx(), 105.301, 0.001);
    EXPECT_NEAR(m.getMyx(), -0.5, 0.001);
    EXPECT_NEAR(m.getTy(), 26.340, 0.001);
}

TEST_F(Orientations, TextsBeginAtTheRight)
{
    auto one = std::make_shared<text::Text>("one"), two = std::make_shared<text::Text>("two"), last = std::make_shared<text::Text>("last");
    auto flow = std::make_shared<text::TextFlow>(one, two), other = std::make_shared<text::TextFlow>(last);
    other->setTextAlignment(text::TextAlignment::RIGHT);
    auto field = std::make_shared<TextField>("abcdef");
    showMirrored(std::make_shared<layout::VBox>(flow, other, field));
    EXPECT_NEAR(right(*two), 400, 1);
    EXPECT_LT(left(*one), left(*two)); // Latin text still runs to the right
    EXPECT_NEAR(left(*last), 0, 1);
    // The place of a click and the arrow keys follow what is seen.
    const auto b = field->localToScene(field->getLayoutBounds());
    click({b.getMaxX() - 9, b.getCenterY()});
    EXPECT_EQ(field->getCaretPosition(), 6);
    click({b.getMinX() + 5, b.getCenterY()});
    EXPECT_EQ(field->getCaretPosition(), 0);
    type(KeyCode::RIGHT);
    EXPECT_EQ(field->getCaretPosition(), 1);
}

TEST_F(Orientations, LongTextFollowsTheCaret)
{
    auto field = std::make_shared<TextField>(std::string(100, 'm'));
    field->setMaxWidth(100);
    showMirrored(std::make_shared<layout::VBox>(field));
    field->requestFocus();
    for (const int position : {100, 0, 50})
    {
        field->positionCaret(position);
        frame();
        const auto b = field->localToScene(field->getLayoutBounds());
        bool found = false; // some place inside of the field is the one of the caret
        for (double x = b.getMinX() + 8; x < b.getMaxX() - 8 && !found; x += 2)
        {
            frame(std::chrono::seconds(1)); // no double click
            click({x, b.getCenterY()});
            found = std::abs(field->getCaretPosition() - position) <= 1;
            field->positionCaret(position);
            frame();
        }
        EXPECT_TRUE(found) << position;
    }
}

TEST_F(Orientations, ArrowKeysFollowWhatIsSeen)
{
    auto slider = std::make_shared<Slider>(0, 100, 50);
    auto tabs = std::make_shared<TabPane>(std::make_shared<Tab>("a"), std::make_shared<Tab>("b"), std::make_shared<Tab>("c"));
    tabs->getSelectionModel()->select(1);
    auto b1 = std::make_shared<Button>("1"), b2 = std::make_shared<Button>("2"), b3 = std::make_shared<Button>("3");
    auto r1 = std::make_shared<RadioButton>("1"), r2 = std::make_shared<RadioButton>("2");
    auto group = std::make_shared<ToggleGroup>();
    r1->setToggleGroup(group);
    r2->setToggleGroup(group);
    r2->setSelected(true);
    auto item = std::make_shared<TreeItem<std::string>>("root");
    item->getChildren().add(std::make_shared<TreeItem<std::string>>("child"));
    auto tree = std::make_shared<TreeView<std::string>>(item);
    tree->setPrefHeight(80);
    auto pane = std::make_shared<ScrollPane>(std::make_shared<shape::Rectangle>(1000, 20));
    pane->setPrefSize(200, 50);
    showMirrored(std::make_shared<layout::VBox>(slider, tabs, std::make_shared<layout::HBox>(b1, b2, b3), std::make_shared<layout::HBox>(r1, r2), tree, pane), 400, 500);
    slider->requestFocus();
    type(KeyCode::RIGHT);
    EXPECT_EQ(slider->getValue(), 40);
    tabs->requestFocus();
    type(KeyCode::RIGHT);
    EXPECT_EQ(tabs->getSelectionModel()->getSelectedIndex(), 0);
    b2->requestFocus();
    type(KeyCode::RIGHT);
    EXPECT_TRUE(b1->isFocused());
    type(KeyCode::LEFT);
    EXPECT_TRUE(b2->isFocused());
    r2->requestFocus();
    type(KeyCode::RIGHT);
    EXPECT_TRUE(r1->isSelected());
    tree->requestFocus();
    tree->getSelectionModel()->select(0);
    type(KeyCode::LEFT);
    EXPECT_TRUE(item->isExpanded());
    type(KeyCode::RIGHT);
    EXPECT_FALSE(item->isExpanded());
    pane->requestFocus();
    type(KeyCode::RIGHT);
    EXPECT_EQ(pane->getHvalue(), 0);
    type(KeyCode::LEFT);
    EXPECT_GT(pane->getHvalue(), 0);
}

TEST_F(Orientations, MouseWorksInMirroredControls)
{
    auto slider = std::make_shared<Slider>(0, 100, 0);
    auto split = std::make_shared<SplitPane>(std::make_shared<layout::Pane>(), std::make_shared<layout::Pane>());
    split->setPrefSize(400, 100);
    showMirrored(std::make_shared<layout::VBox>(slider, split));
    const auto b = slider->localToScene(slider->getLayoutBounds());
    click({b.getMinX() + 5, b.getCenterY()});
    EXPECT_GT(slider->getValue(), 95); // the end is at the left
    split->setDividerPosition(0, 0.25);
    frame();
    const double y = split->localToScene(split->getLayoutBounds()).getCenterY();
    drag({300, y}, {100, y});
    EXPECT_NEAR(split->getDividerPositions().front(), 0.75, 0.02);
}

TEST_F(Orientations, PopupsAlignWithTheRightEdge)
{
    auto combo = std::make_shared<ComboBox<std::string>>();
    combo->getItems().addAll("a", "a very very very very long entry");
    combo->setPrefWidth(60);
    auto button = std::make_shared<Button>("Menu");
    showMirrored(std::make_shared<layout::VBox>(combo, button));
    combo->show();
    frame();
    cnaui::stage::Window* popup = nullptr;
    for (auto* window : cnaui::stage::Window::getWindows())
        if (window != &stage)
            popup = window;
    ASSERT_NE(popup, nullptr);
    EXPECT_GT(popup->getWidth(), 100);
    EXPECT_NEAR(popup->getX() + popup->getWidth(), 400, 1);
    combo->hide();
    ContextMenu menu(std::make_shared<MenuItem>("An item that is wider than the button"));
    menu.show(*button, cnaui::geometry::Side::BOTTOM, 0, 0);
    frame();
    EXPECT_EQ(menu.getScene()->getEffectiveNodeOrientation(), NodeOrientation::RIGHT_TO_LEFT);
    EXPECT_NEAR(menu.getX() + menu.getWidth(), 400, 1);
}

TEST_F(Orientations, StyleSheetsCanAskForTheDirection)
{
    auto box = std::make_shared<layout::Pane>();
    show(std::make_shared<layout::VBox>(box));
    scene->getStylesheets().add("data:text/css,.box:dir(rtl) { -fx-opacity: 0.25; } .box:dir(ltr) { -fx-opacity: 0.75; }");
    box->getStyleClass().add("box");
    frame();
    EXPECT_EQ(box->getOpacity(), 0.75);
    scene->setNodeOrientation(NodeOrientation::RIGHT_TO_LEFT);
    frame();
    EXPECT_EQ(box->getOpacity(), 0.25);
}

// Not about orientation, but about the same handlers: the scene turns a wheel with Shift sideways.
TEST_F(Orientations, ShiftAndWheelScrollSideways)
{
    auto pane = std::make_shared<ScrollPane>(std::make_shared<shape::Rectangle>(1000, 1000));
    pane->setPrefSize(200, 200);
    show(std::make_shared<layout::VBox>(pane));
    input::Modifiers shift;
    shift.shift = true;
    host.scrolled({50, 50}, 0, -40, shift);
    frame();
    EXPECT_GT(pane->getHvalue(), 0);
    EXPECT_EQ(pane->getVvalue(), 0);
    // To the left with a finger, seen in a mirrored pane, goes back to the start.
    scene->setNodeOrientation(NodeOrientation::RIGHT_TO_LEFT);
    frame();
    host.scrolled({250, 50}, -40, 0);
    frame();
    EXPECT_EQ(pane->getHvalue(), 0);
}
