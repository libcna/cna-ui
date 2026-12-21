// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/scene/shape/Shape.hpp"

namespace cnaui::scene::shape
{
    /// A straight line. It has a stroke but no fill.
    class Line : public Shape
    {
    public:
        Line() : Shape({}, paint::Color::BLACK) {}
        Line(double startX, double startY, double endX, double endY) : Line()
        {
            setStartX(startX);
            setStartY(startY);
            setEndX(endX);
            setEndY(endY);
        }
        CNAUI_PROPERTY(double, StartX, startX)
        CNAUI_PROPERTY(double, StartY, startY)
        CNAUI_PROPERTY(double, EndX, endX)
        CNAUI_PROPERTY(double, EndY, endY)
        [[nodiscard]] std::string_view getTypeSelector() const override { return "Line"; }

    protected:
        [[nodiscard]] detail::Path2D outline() const override;

    private:
        css::OwnedProperty<double> startX_{this, "startX", 0.0, [this] { shapeChanged(); }};
        css::OwnedProperty<double> startY_{this, "startY", 0.0, [this] { shapeChanged(); }};
        css::OwnedProperty<double> endX_{this, "endX", 0.0, [this] { shapeChanged(); }};
        css::OwnedProperty<double> endY_{this, "endY", 0.0, [this] { shapeChanged(); }};
    };
}
