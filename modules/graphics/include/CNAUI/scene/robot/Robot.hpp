// SPDX-License-Identifier: MIT
#pragma once

#include <concepts>
#include <memory>
#include <vector>

#include "CNAUI/geometry/Bounds.hpp"
#include "CNAUI/geometry/Point2D.hpp"
#include "CNAUI/scene/image/WritableImage.hpp"
#include "CNAUI/scene/input/InputEvents.hpp"
#include "CNAUI/scene/paint/Color.hpp"

namespace cnaui::detail
{
    class UiHost;
}

namespace cnaui::scene::robot
{
    /// Moves the mouse, presses keys and reads pixels, for tests and demonstrations of an application.
    ///
    /// Other than in JavaFX the robot does not touch the desktop: its mouse and its keys are those of this
    /// application only, they reach the windows of CNAUI as if the user had used them, and pictures show these
    /// windows on black. Places are screen coordinates, as everywhere. A robot belongs to the UI thread.
    class Robot
    {
    public:
        Robot() = default;

        /// A key goes to the window that has the focus. Shift, Control, Alt and Meta that are held count for what
        /// follows; a key that writes a character also types it.
        void keyPress(input::KeyCode keyCode);
        void keyRelease(input::KeyCode keyCode);
        /// Presses and releases a key.
        void keyType(input::KeyCode keyCode);

        [[nodiscard]] double getMouseX() const { return mouse_.getX(); }
        [[nodiscard]] double getMouseY() const { return mouse_.getY(); }
        [[nodiscard]] geometry::Point2D getMousePosition() const { return mouse_; }
        void mouseMove(double x, double y);
        void mouseMove(geometry::Point2D location) { mouseMove(location.getX(), location.getY()); }
        void mousePress(const std::vector<input::MouseButton>& buttons);
        void mouseRelease(const std::vector<input::MouseButton>& buttons);
        /// Presses and releases the buttons.
        void mouseClick(const std::vector<input::MouseButton>& buttons);
        template <std::same_as<input::MouseButton>... Buttons>
        void mousePress(Buttons... buttons)
        {
            mousePress(std::vector<input::MouseButton>{buttons...});
        }
        template <std::same_as<input::MouseButton>... Buttons>
        void mouseRelease(Buttons... buttons)
        {
            mouseRelease(std::vector<input::MouseButton>{buttons...});
        }
        template <std::same_as<input::MouseButton>... Buttons>
        void mouseClick(Buttons... buttons)
        {
            mouseClick(std::vector<input::MouseButton>{buttons...});
        }
        /// Turns the wheel by so many notches; a positive number scrolls down, towards the user.
        void mouseWheel(int wheelAmt);

        /// The color at a place; black where no window of the application is.
        [[nodiscard]] paint::Color getPixelColor(double x, double y);
        [[nodiscard]] paint::Color getPixelColor(geometry::Point2D location) { return getPixelColor(location.getX(), location.getY()); }
        /// A picture of an area of the screen with the windows of the application in it. @p image is used if it has the
        /// right size. @p scaleToFit has no meaning: a picture always has one pixel for each unit.
        std::shared_ptr<image::WritableImage> getScreenCapture(std::shared_ptr<image::WritableImage> image, double x, double y, double width, double height, bool scaleToFit = true);
        std::shared_ptr<image::WritableImage> getScreenCapture(std::shared_ptr<image::WritableImage> image, const geometry::Rectangle2D& region, bool scaleToFit = true)
        {
            return getScreenCapture(std::move(image), region.getMinX(), region.getMinY(), region.getWidth(), region.getHeight(), scaleToFit);
        }

    private:
        [[nodiscard]] detail::UiHost* hostAt(geometry::Point2D screen) const;
        [[nodiscard]] detail::UiHost* focusedHost() const;
        geometry::Point2D mouse_;
        input::Modifiers modifiers_;
        detail::UiHost* held_ = nullptr; ///< where a button went down
        int down_ = 0;
    };
}
