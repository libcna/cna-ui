// SPDX-License-Identifier: MIT
#include "UiFixture.hpp"

#include <cmath>
#include <limits>

#include "CNAUI/stage/Screen.hpp"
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

TEST_F(Windows, AlwaysOnTop)
{
    show(std::make_shared<Pane>());
    Stage top, other;
    top.setScene(content(100, 50));
    top.setAlwaysOnTop(true);
    top.show();
    other.setScene(content(100, 50));
    other.show();
    EXPECT_EQ(host.layers(), (std::vector<Window*>{&other, &top}));
    other.toFront();
    EXPECT_EQ(host.layers(), (std::vector<Window*>{&other, &top}));
    top.setAlwaysOnTop(false);
    other.toFront();
    EXPECT_EQ(host.layers(), (std::vector<Window*>{&top, &other}));
    other.hide();
    other.initModality(cnaui::stage::Modality::APPLICATION_MODAL);
    top.setAlwaysOnTop(true);
    other.show(); // a dialog must be reachable
    EXPECT_EQ(host.layers(), (std::vector<Window*>{&top, &other}));
}

TEST_F(Windows, PlaceOfTheScene)
{
    show(std::make_shared<Pane>());
    EXPECT_EQ(scene->getY(), 0);
    Stage other(cnaui::stage::StageStyle::UNIFIED);
    other.setScene(content(100, 50));
    other.show();
    EXPECT_GT(other.getScene()->getY(), 0);
    EXPECT_EQ(other.getScene()->getY() + 50 + other.getScene()->getX(), other.getHeight());
}

TEST_F(Windows, ScreenIsTheContentOfTheWindow)
{
    using cnaui::stage::Screen;
    show(std::make_shared<Pane>(), 400, 300);
    EXPECT_EQ(Screen::getPrimary().getBounds(), cnaui::geometry::Rectangle2D(0, 0, 400, 300));
    int changes = 0;
    auto watch = Screen::getScreens().subscribe([&] { ++changes; });
    host.resize(500, 300, 2);
    EXPECT_EQ(changes, 1);
    EXPECT_EQ(Screen::getPrimary().getVisualBounds().getWidth(), 500);
    EXPECT_EQ(Screen::getPrimary().getOutputScaleX(), 2);
    EXPECT_EQ(Screen::getScreensForRectangle(10, 10, 5, 5).size(), 1U);
    EXPECT_TRUE(Screen::getScreensForRectangle(900, 10, 5, 5).empty());
    watch.unsubscribe();
}

TEST_F(Windows, OwnersOfPopups)
{
    auto root = std::make_shared<Pane>();
    auto node = std::make_shared<cnaui::scene::shape::Rectangle>(10, 10);
    root->getChildren().add(node);
    show(root);
    Popup popup;
    popup.getContent().add(std::make_shared<cnaui::scene::shape::Rectangle>(5, 5));
    int changes = 0;
    popup.ownerWindowProperty().addListener([&](const cnaui::beans::Observable&) { ++changes; (void)popup.getOwnerWindow(); });
    popup.show(*node, 0, 0);
    EXPECT_EQ(popup.ownerWindowProperty().get(), &stage);
    EXPECT_EQ(popup.ownerNodeProperty().get(), node.get());
    EXPECT_EQ(changes, 1);
    root->getChildren().clear();
    node.reset();
    EXPECT_EQ(popup.getOwnerNode(), nullptr);
}

namespace
{
    class FullScreenPlatform final : public cnaui::detail::HostPlatform
    {
    public:
        bool setFullScreen(bool) override { return true; }
    };
}

TEST(FullScreen, Hint)
{
    cnaui::detail::UiThread::instance().attach();
    {
        FullScreenPlatform platform;
        cnaui::detail::UiHost host(platform);
        Stage stage;
        stage.makePrimary(host);
        stage.setScene(std::make_shared<Scene>(std::make_shared<Pane>(), 400, 300));
        stage.show();
        host.resize(400, 300);
        stage.setFullScreen(true);
        host.resize(800, 600);
        host.pulse();
        ASSERT_EQ(host.layers().size(), 1U);
        const auto* hint = host.layers().front();
        EXPECT_NEAR(hint->getX() + hint->getWidth() / 2, 400, 1);
        cnaui::detail::UiThread::instance().pump(cnaui::detail::UiThread::Clock::now() + std::chrono::seconds(5));
        EXPECT_TRUE(host.layers().empty());
        stage.setFullScreen(false);
        stage.setFullScreenExitHint("");
        stage.setFullScreen(true);
        EXPECT_TRUE(host.layers().empty());
        stage.setFullScreenExitHint("Leave with Esc");
        stage.setFullScreen(false);
        stage.setFullScreen(true);
        EXPECT_EQ(host.layers().size(), 1U);
        stage.setFullScreen(false);
        EXPECT_TRUE(host.layers().empty());
    }
    cnaui::detail::UiThread::instance().detach();
}

TEST_F(Windows, CloseRequestOfTheApplication) // JavaFX 21
{
    using cnaui::stage::WindowEvent;
    show(std::make_shared<Pane>());
    Stage other;
    other.setScene(content(100, 50));
    other.show();
    std::string log;
    other.setOnCloseRequest([&](WindowEvent& event) {
        log += event.getEventType() == WindowEvent::WINDOW_CLOSE_REQUEST ? "request " : "? ";
        event.consume();
    });
    other.setOnHidden([&](WindowEvent&) { log += "hidden "; });
    other.fireEvent(WindowEvent(other, WindowEvent::WINDOW_CLOSE_REQUEST));
    EXPECT_TRUE(other.isShowing());
    other.setOnCloseRequest(nullptr);
    other.fireEvent(WindowEvent(other, WindowEvent::WINDOW_CLOSE_REQUEST));
    EXPECT_FALSE(other.isShowing());
    EXPECT_EQ(log, "request hidden ");
}

TEST_F(Windows, PopupWithoutAPlace) // JavaFX 21
{
    show(std::make_shared<Pane>(), 300, 200);
    Popup popup;
    popup.getContent().add(std::make_shared<shape::Rectangle>(20, 20));
    popup.show(stage);
    EXPECT_TRUE(popup.isShowing());
    EXPECT_EQ(popup.getX(), 140);
    EXPECT_EQ(popup.getY(), 60);
    popup.hide();
    popup.setAnchorX(30);
    popup.setAnchorY(40);
    popup.show(stage);
    EXPECT_EQ(popup.getX(), 30);
    EXPECT_EQ(popup.getY(), 40);
}

// As in JavaFX, where a window that is showing is not collected: nobody has to hold a stage that is shown.
TEST_F(Windows, AStageMadeSharedLivesWhileItIsShown)
{
    show(std::make_shared<layout::Pane>());
    std::weak_ptr<Stage> watch;
    int hidden = 0;
    {
        auto dialog = std::make_shared<Stage>();
        dialog->setScene(std::make_shared<Scene>(std::make_shared<layout::Pane>(), 100, 80));
        dialog->setOnHidden([&](auto&) { ++hidden; });
        dialog->show();
        watch = dialog;
    }
    frame();
    ASSERT_FALSE(watch.expired());
    EXPECT_TRUE(watch.lock()->isShowing());
    watch.lock()->close();
    EXPECT_EQ(hidden, 1);
    frame();
    EXPECT_TRUE(watch.expired()); // gone a moment after it was closed

    // Shown again and closed by its own handler.
    {
        auto again = std::make_shared<Stage>();
        again->setScene(std::make_shared<Scene>(std::make_shared<layout::Pane>(), 100, 80));
        again->setOnShown([raw = again.get()](auto&) { raw->hide(); });
        again->show();
        watch = again;
    }
    frame();
    EXPECT_TRUE(watch.expired());

    // A stage that is not held by shared pointers is hidden with its object, as before.
    {
        Stage local;
        local.setScene(std::make_shared<Scene>(std::make_shared<layout::Pane>(), 100, 80));
        local.setOnHidden([&](auto&) { ++hidden; });
        local.show();
    }
    EXPECT_EQ(hidden, 2);
}
