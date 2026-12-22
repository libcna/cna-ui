// SPDX-License-Identifier: MIT
#include <gtest/gtest.h>

#include "CNAUI/scene/control/ScrollPane.hpp"
#include "CNAUI/scene/layout/Pane.hpp"
#include "CNAUI/scene/shape/Rectangle.hpp"
#include "../support/UiFixture.hpp"

using namespace cnaui::scene;
using namespace cnaui::scene::input;
using cnaui::geometry::Point2D;
using State = TouchPoint::State;

namespace
{
    class Touch : public cnaui::test::UiTest
    {
    protected:
        void SetUp() override
        {
            left = std::make_shared<shape::Rectangle>(0, 0, 100, 100);
            right = std::make_shared<shape::Rectangle>(200, 0, 100, 100);
            root = std::make_shared<layout::Pane>(left, right);
        }
        /// Moves fingers from places to others in steps.
        void drag(const std::vector<std::pair<Point2D, Point2D>>& ways, int steps, std::chrono::milliseconds each = std::chrono::milliseconds(16))
        {
            const auto send = [&](State state, double t) {
                std::vector<cnaui::detail::TouchInput> fingers;
                int id = 40;
                for (const auto& [from, to] : ways)
                    fingers.push_back({id++, state, from + (to - from) * t});
                host.touched(fingers);
                frame(each);
            };
            send(State::PRESSED, 0);
            for (int i = 1; i <= steps; ++i)
                send(State::MOVED, static_cast<double>(i) / steps);
            send(State::RELEASED, 1);
        }
        std::shared_ptr<shape::Rectangle> left, right;
        std::shared_ptr<layout::Pane> root;
    };
}

TEST_F(Touch, EachFingerHasItsTarget)
{
    show(root);
    std::string seen;
    const auto note = [&](const char* name) {
        return [&seen, name](TouchEvent& event) {
            const auto point = event.getTouchPoint();
            seen += std::string(name) + std::to_string(point.getId()) + " " + std::string(event.getEventType().getName()) + " " + std::to_string(static_cast<int>(point.getX())) + " of " +
                    std::to_string(event.getTouchCount()) + " set " + std::to_string(event.getEventSetId()) + "; ";
        };
    };
    left->addEventHandler(TouchEvent::ANY, note("L"));
    right->addEventHandler(TouchEvent::ANY, note("R"));
    host.touched({{7, State::PRESSED, {10, 10}}});
    host.touched({{7, State::STATIONARY, {10, 10}}, {9, State::PRESSED, {220, 10}}});
    host.touched({{7, State::STATIONARY, {10, 10}}, {9, State::STATIONARY, {220, 10}}}); // nothing new
    host.touched({{7, State::MOVED, {240, 10}}, {9, State::STATIONARY, {220, 10}}});      // stays with its first node
    host.touched({{7, State::RELEASED, {240, 10}}, {9, State::STATIONARY, {220, 10}}});
    host.touched({{9, State::RELEASED, {220, 10}}});
    EXPECT_EQ(seen, "L1 TOUCH_PRESSED 10 of 1 set 1; L1 TOUCH_STATIONARY 10 of 2 set 2; R2 TOUCH_PRESSED 220 of 2 set 2; L1 TOUCH_MOVED 240 of 2 set 3; R2 TOUCH_STATIONARY 220 of 2 set 3; "
                    "L1 TOUCH_RELEASED 240 of 2 set 4; R2 TOUCH_STATIONARY 220 of 2 set 4; R2 TOUCH_RELEASED 220 of 1 set 5; ");
}

TEST_F(Touch, FingersCanBeGrabbedAndLetGo)
{
    show(root);
    std::string seen;
    left->setOnTouchPressed([&](TouchEvent& event) {
        EXPECT_EQ(event.getTouchPoint().getGrabbed(), left.get());
        EXPECT_TRUE(event.getTouchPoint().belongsTo(root.get()));
        event.getTouchPoint().ungrab();
    });
    left->setOnTouchMoved([&](TouchEvent&) { seen += "L"; });
    right->setOnTouchMoved([&](TouchEvent& event) {
        seen += "R";
        event.getTouchPoint().grab();
    });
    host.touched({{1, State::PRESSED, {10, 10}}});
    host.touched({{1, State::MOVED, {220, 10}}});
    host.touched({{1, State::MOVED, {20, 10}}});
    EXPECT_EQ(seen, "RR");
}

TEST_F(Touch, OneFingerScrolls)
{
    show(root);
    std::string types;
    double sum = 0, total = 0;
    left->addEventHandler(ScrollEvent::ANY, [&](ScrollEvent& event) {
        types += event.getEventType().getName().back(); // STARTED, SCROLL, FINISHED
        sum += event.getDeltaY();
        total = event.getTotalDeltaY();
        EXPECT_TRUE(event.isDirect());
        EXPECT_EQ(event.getTouchCount(), 1);
    });
    drag({{{50, 20}, {50, 80}}}, 6, std::chrono::milliseconds(200));
    EXPECT_NEAR(sum, 60, 1e-6);
    EXPECT_NEAR(total, 60, 1e-6);
    EXPECT_EQ(types, "DLLLLLD");
}

TEST_F(Touch, ScrollPaneFollowsTheFinger)
{
    auto pane = std::make_shared<control::ScrollPane>();
    pane->setContent(std::make_shared<shape::Rectangle>(90, 1000));
    pane->setPrefSize(150, 200);
    show(std::make_shared<layout::Pane>(pane));
    drag({{{50, 150}, {50, 50}}}, 5);
    const double hidden = 1000 - pane->getViewportBounds().getHeight();
    EXPECT_NEAR(pane->getVvalue() * hidden, 100, 1);
}

TEST_F(Touch, TwoFingersZoomAndRotate)
{
    show(root);
    double zoom = 1, totalZoom = 0, angle = 0, totalAngle = 0;
    int began = 0, ended = 0;
    left->setOnZoomStarted([&](ZoomEvent&) { ++began; });
    left->setOnZoom([&](ZoomEvent& event) { zoom *= event.getZoomFactor(); });
    left->setOnZoomFinished([&](ZoomEvent& event) { ++ended; totalZoom = event.getTotalZoomFactor(); });
    left->setOnRotationStarted([&](RotateEvent&) { ++began; });
    left->setOnRotate([&](RotateEvent& event) { angle += event.getAngle(); });
    left->setOnRotationFinished([&](RotateEvent& event) { ++ended; totalAngle = event.getTotalAngle(); });
    drag({{{40, 50}, {20, 50}}, {{60, 50}, {80, 50}}}, 8);
    EXPECT_NEAR(zoom, 3, 1e-6);
    EXPECT_NEAR(totalZoom, 3, 1e-6);
    EXPECT_EQ(angle, 0);
    drag({{{30, 50}, {50, 30}}, {{70, 50}, {50, 70}}}, 8); // from left and right to top and bottom: clockwise
    EXPECT_NEAR(angle, 90, 1e-6);
    EXPECT_NEAR(totalAngle, 90, 1e-6);
    EXPECT_EQ(began, ended);
}

TEST_F(Touch, QuickMovementsAreSwipes)
{
    show(root);
    std::string seen;
    root->addEventHandler(SwipeEvent::ANY, [&](SwipeEvent& event) { seen += std::string(event.getEventType().getName()) + std::to_string(event.getTouchCount()) + " "; });
    drag({{{90, 50}, {10, 52}}}, 4);
    drag({{{50, 10}, {55, 90}}, {{60, 10}, {65, 90}}}, 4);
    drag({{{10, 50}, {90, 50}}}, 4, std::chrono::milliseconds(200)); // slow
    drag({{{10, 10}, {90, 90}}}, 4);                                  // diagonal
    EXPECT_EQ(seen, "SWIPE_LEFT1 SWIPE_DOWN2 ");
}
