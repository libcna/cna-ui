// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/scene/shape/Shape.hpp"

namespace cnaui::scene::shape
{
    /// A quadratic Bezier curve.
    class QuadCurve : public Shape
    {
    public:
        QuadCurve() {}
        QuadCurve(double startX, double startY, double controlX, double controlY, double endX, double endY) : QuadCurve()
        {
            setStartX(startX);
            setStartY(startY);
            setControlX(controlX);
            setControlY(controlY);
            setEndX(endX);
            setEndY(endY);
        }
        CNAUI_PROPERTY(double, StartX, startX)
        CNAUI_PROPERTY(double, StartY, startY)
        CNAUI_PROPERTY(double, ControlX, controlX)
        CNAUI_PROPERTY(double, ControlY, controlY)
        CNAUI_PROPERTY(double, EndX, endX)
        CNAUI_PROPERTY(double, EndY, endY)
        [[nodiscard]] std::string_view getTypeSelector() const override { return "QuadCurve"; }

    protected:
        [[nodiscard]] detail::Path2D outline() const override;

    private:
        css::OwnedProperty<double> startX_{this, "startX", 0.0, [this] { shapeChanged(); }};
        css::OwnedProperty<double> startY_{this, "startY", 0.0, [this] { shapeChanged(); }};
        css::OwnedProperty<double> controlX_{this, "controlX", 0.0, [this] { shapeChanged(); }};
        css::OwnedProperty<double> controlY_{this, "controlY", 0.0, [this] { shapeChanged(); }};
        css::OwnedProperty<double> endX_{this, "endX", 0.0, [this] { shapeChanged(); }};
        css::OwnedProperty<double> endY_{this, "endY", 0.0, [this] { shapeChanged(); }};
    };
}
