// SPDX-License-Identifier: MIT
#pragma once

#include <vector>

#include "CNAUI/collections/ObservableList.hpp"
#include "CNAUI/geometry/Rectangle2D.hpp"

namespace cnaui::stage
{
    /// A monitor of the desktop, in a standalone application. Where the platform does not tell its
    /// monitors, as inside a game, there is one screen: the content of the native window, in which stages
    /// and popups live.
    class Screen
    {
    public:
        [[nodiscard]] static Screen getPrimary();
        /// Changes when the native window gets another size. Only for reading.
        [[nodiscard]] static collections::ObservableList<Screen>& getScreens();
        [[nodiscard]] static std::vector<Screen> getScreensForRectangle(double x, double y, double width, double height);
        [[nodiscard]] static std::vector<Screen> getScreensForRectangle(const geometry::Rectangle2D& r) { return getScreensForRectangle(r.getMinX(), r.getMinY(), r.getWidth(), r.getHeight()); }

        [[nodiscard]] const geometry::Rectangle2D& getBounds() const { return bounds_; }
        /// Without the panels and docks of the desktop, where the platform tells of them; else the same as getBounds().
        [[nodiscard]] const geometry::Rectangle2D& getVisualBounds() const { return visual_; }
        /// 96 dots per inch at a scale of 1, whatever the real size of the monitor is.
        [[nodiscard]] double getDpi() const { return 96 * scale_; }
        [[nodiscard]] double getOutputScaleX() const { return scale_; }
        [[nodiscard]] double getOutputScaleY() const { return scale_; }
        friend bool operator==(const Screen&, const Screen&) = default;

        /// @internal The native window has changed.
        static void update();

    private:
        Screen(const geometry::Rectangle2D& bounds, const geometry::Rectangle2D& visual, double scale) : bounds_(bounds), visual_(visual), scale_(scale) {}
        geometry::Rectangle2D bounds_, visual_;
        double scale_;
    };
}
