// SPDX-License-Identifier: MIT
#include "UiFixture.hpp"

#include <cmath>
#include <limits>

#include "CNAUI/scene/layout/Pane.hpp"
#include "CNAUI/scene/shape/Rectangle.hpp"
#include "CNAUI/stage/PopupWindow.hpp"

using namespace cnaui::scene;
using cnaui::scene::input::KeyCombination;
using cnaui::scene::layout::Pane;
using cnaui::stage::Popup;
using cnaui::stage::PopupWindow;
using cnaui::stage::Stage;
using cnaui::stage::Window;

class Windows : public cnaui::test::UiTest
{
protected:
    static std::shared_ptr<Scene> content(double width, double height)
    {
        auto pane = std::make_shared<Pane>();
        pane->setPrefSize(width, height);
        return std::make_shared<Scene>(pane);
    }
};

TEST_F(Windows, ListOfWindows)
{
    const int before = Window::getWindows().size();
    show(std::make_shared<Pane>());
    EXPECT_EQ(Window::getWindows().size(), before + 1);
    {
        Stage other;
        other.setScene(content(100, 50));
        EXPECT_EQ(Window::getWindows().size(), before + 1);
        other.show();
        EXPECT_TRUE(Window::getWindows().contains(&other));
    }
    EXPECT_EQ(Window::getWindows().size(), before + 1);
    host.resize(400, 300, 2);
    EXPECT_EQ(stage.getOutputScaleX(), 2);
}

TEST_F(Windows, SizeLimits)
{
    show(std::make_shared<Pane>());
    Stage other;
    EXPECT_EQ(other.getMaxWidth(), std::numeric_limits<double>::max());
    other.setScene(content(200, 100));
    other.setMaxWidth(150);
    other.setMinHeight(180);
    other.show();
    EXPECT_EQ(other.getWidth(), 150);
    EXPECT_EQ(other.getHeight(), 180);
    other.setWidth(500);
    EXPECT_EQ(other.getWidth(), 150);
    other.setMinWidth(160); // the minimum wins
    EXPECT_EQ(other.getWidth(), 160);
    EXPECT_EQ(other.getScene()->getWidth(), 158); // without the frame
}

TEST_F(Windows, ResizingByTheEdges)
{
    show(std::make_shared<Pane>());
    Stage other;
    other.setScene(content(150, 100));
    other.setX(100);
    other.setY(60);
    other.setMinWidth(130);
    other.show();
    const double width = other.getWidth(), height = other.getHeight();
    drag({100 + width + 3, 60 + height + 3}, {100 + width + 23, 60 + height + 13});
    EXPECT_EQ(other.getWidth(), width + 20);
    EXPECT_EQ(other.getHeight(), height + 10);
    EXPECT_EQ(other.getX(), 100);
    // The right edge stays even when the limit stops the left one.
    drag({98, 110}, {390, 115});
    EXPECT_EQ(other.getWidth(), 130);
    EXPECT_EQ(other.getX(), 100 + width + 20 - 130);
    EXPECT_EQ(other.getHeight(), height + 10);
    other.setResizable(false);
    const double right = other.getX() + 130;
    drag({right + 3, 110}, {right + 40, 110});
    EXPECT_EQ(other.getWidth(), 130);
}

TEST_F(Windows, MaximizeAndRestore)
{
    show(std::make_shared<Pane>());
    Stage other;
    other.setScene(content(150, 100));
    other.setX(20);
    other.setY(30);
    other.show();
    const double width = other.getWidth();
    other.setMaximized(true);
    EXPECT_EQ(other.getX(), 0);
    EXPECT_EQ(other.getWidth(), 400);
    host.resize(500, 350);
    EXPECT_EQ(other.getWidth(), 500);
    other.setMaximized(false);
    EXPECT_EQ(other.getX(), 20);
    EXPECT_EQ(other.getWidth(), width);
}

TEST_F(Windows, OrderAndFocus)
{
    show(std::make_shared<Pane>());
    Stage first, second;
    first.setScene(content(100, 50));
    second.setScene(content(100, 50));
    first.show();
    second.show();
    EXPECT_TRUE(second.isFocused());
    second.toBack();
    EXPECT_TRUE(first.isFocused());
    second.requestFocus();
    EXPECT_TRUE(second.isFocused());
}

TEST_F(Windows, FullScreenEndsWithAKey)
{
    show(std::make_shared<Pane>());
    stage.setFullScreen(true);
    stage.setFullScreenExitKeyCombination(KeyCombination::NO_MATCH);
    type(KeyCode::ESCAPE);
    EXPECT_TRUE(stage.isFullScreen());
    stage.setFullScreenExitKeyCombination(KeyCombination(KeyCode::Q, KeyCombination::CONTROL_DOWN));
    type(KeyCode::ESCAPE);
    EXPECT_TRUE(stage.isFullScreen());
    type(KeyCode::Q, {.control = true});
    EXPECT_FALSE(stage.isFullScreen());
    stage.setFullScreenExitKeyCombination(KeyCombination());
    stage.setFullScreen(true);
    type(KeyCode::ESCAPE);
    EXPECT_FALSE(stage.isFullScreen());
}

// The numbers are those of JavaFX 21.
TEST_F(Windows, PopupAnchor)
{
    show(std::make_shared<Pane>());
    Popup popup;
    EXPECT_TRUE(std::isnan(popup.getAnchorX()));
    auto box = std::make_shared<shape::Rectangle>(50, 30);
    popup.getContent().add(box);
    popup.setAnchorLocation(PopupWindow::AnchorLocation::CONTENT_BOTTOM_RIGHT);
    popup.show(stage, 200, 200);
    EXPECT_EQ(popup.getX(), 150);
    EXPECT_EQ(popup.getY(), 170);
    EXPECT_EQ(popup.getAnchorX(), 200);
    EXPECT_EQ(popup.getAnchorY(), 200);
    popup.setAnchorX(210);
    EXPECT_EQ(popup.getX(), 160);
    popup.setX(100);
    EXPECT_EQ(popup.getAnchorX(), 150);
    popup.setWidth(70);
    EXPECT_EQ(popup.getX(), 80);
    int hidden = 0;
    popup.setAutoHide(true);
    popup.setOnAutoHide([&](cnaui::event::Event&) { ++hidden; });
    click({390, 290});
    EXPECT_EQ(hidden, 1);
}
