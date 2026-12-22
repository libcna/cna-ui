// SPDX-License-Identifier: MIT
#pragma once

#include <vector>

#include "CNAUI/collections/ObservableList.hpp"
#include "CNAUI/geometry/Rectangle2D.hpp"

namespace cnaui::stage
{
    /// The area that windows are placed in. Stages and popups live inside the native window, so this is
    /// its content area, and there is one screen only. Before a standalone application has shown its
    /// primary stage it is the monitor, so that the stage can get a size that fits.
    class Screen
    {
    public:
        [[nodiscard]] static Screen getPrimary();
        /// Changes when the native window gets another size. Only for reading.
        [[nodiscard]] static collections::ObservableList<Screen>& getScreens();
        [[nodiscard]] static std::vector<Screen> getScreensForRectangle(double x, double y, double width, double height);
        [[nodiscard]] static std::vector<Screen> getScreensForRectangle(const geometry::Rectangle2D& r) { return getScreensForRectangle(r.getMinX(), r.getMinY(), r.getWidth(), r.getHeight()); }

        [[nodiscard]] const geometry::Rectangle2D& getBounds() const { return bounds_; }
        /// Without task bars; the same as getBounds().
        [[nodiscard]] const geometry::Rectangle2D& getVisualBounds() const { return bounds_; }
        /// 96 dots per inch at a scale of 1, whatever the real size of the monitor is.
        [[nodiscard]] double getDpi() const { return 96 * scale_; }
        [[nodiscard]] double getOutputScaleX() const { return scale_; }
        [[nodiscard]] double getOutputScaleY() const { return scale_; }
        friend bool operator==(const Screen&, const Screen&) = default;

        /// @internal The native window has changed.
        static void update();

    private:
        Screen(const geometry::Rectangle2D& bounds, double scale) : bounds_(bounds), scale_(scale) {}
        geometry::Rectangle2D bounds_;
        double scale_;
    };
}
