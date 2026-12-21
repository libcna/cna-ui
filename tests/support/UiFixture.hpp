// SPDX-License-Identifier: MIT
#pragma once

#include <gtest/gtest.h>

#include "CNAUI/detail/UiHost.hpp"
#include "CNAUI/detail/UiThread.hpp"
#include "CNAUI/scene/Scene.hpp"
#include "CNAUI/stage/Stage.hpp"

namespace cnaui::test
{
    /// Shows scenes in a host without a window and plays the user.
    class UiTest : public ::testing::Test
    {
    protected:
        using Point2D = geometry::Point2D;
        using KeyCode = scene::input::KeyCode;
        using MouseButton = scene::input::MouseButton;
        using Modifiers = scene::input::Modifiers;

        UiTest()
        {
            detail::UiThread::instance().attach();
            stage.makePrimary(host);
        }
        ~UiTest() override
        {
            stage.setScene(nullptr);
            detail::UiThread::instance().detach();
        }

        void show(const std::shared_ptr<scene::Parent>& root, double width = 400, double height = 300)
        {
            scene = std::make_shared<scene::Scene>(root, width, height);
            stage.setScene(scene);
            stage.show();
            host.resize(width, height);
            host.setFocused(true);
            frame();
        }
        /// One frame; @p later moves the clock.
        void frame(std::chrono::milliseconds later = std::chrono::milliseconds(16))
        {
            now += later;
            detail::UiThread::instance().pump(now);
            host.pulse();
            (void)host.frame();
        }
        static Point2D center(const scene::Node& node)
        {
            const auto b = node.localToScreen(node.getLayoutBounds());
            return {b.getCenterX(), b.getCenterY()};
        }
        void press(Point2D p, MouseButton button = MouseButton::PRIMARY, const Modifiers& modifiers = {})
        {
            host.mouseMoved(p, modifiers);
            host.mousePressed(p, button, modifiers);
            frame();
        }
        void release(Point2D p, MouseButton button = MouseButton::PRIMARY, const Modifiers& modifiers = {})
        {
            host.mouseReleased(p, button, modifiers);
            frame();
        }
        void click(Point2D p, MouseButton button = MouseButton::PRIMARY, const Modifiers& modifiers = {})
        {
            press(p, button, modifiers);
            release(p, button, modifiers);
        }
        void click(const scene::Node& node, MouseButton button = MouseButton::PRIMARY, const Modifiers& modifiers = {}) { click(center(node), button, modifiers); }
        void drag(Point2D from, Point2D to)
        {
            press(from);
            host.mouseMoved({(from.getX() + to.getX()) / 2, (from.getY() + to.getY()) / 2});
            host.mouseMoved(to);
            release(to);
        }
        void type(KeyCode key, const Modifiers& modifiers = {})
        {
            host.keyPressed(key, modifiers);
            host.keyReleased(key, modifiers);
            frame();
        }
        void type(const std::string& text)
        {
            for (const char c : text)
                host.keyTyped(std::string(1, c));
            frame();
        }

        detail::HostPlatform platform;
        detail::UiHost host{platform};
        stage::Stage stage;
        std::shared_ptr<scene::Scene> scene;
        detail::UiThread::Clock::time_point now = detail::UiThread::Clock::now();
    };
}
