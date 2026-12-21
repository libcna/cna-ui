// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/scene/shape/Shape.hpp"

namespace cnaui::scene::shape
{
    /// A cubic Bezier curve.
    class CubicCurve : public Shape
    {
    public:
        CubicCurve() {}
        CubicCurve(double startX, double startY, double controlX1, double controlY1, double controlX2, double controlY2, double endX, double endY) : CubicCurve()
        {
            setStartX(startX);
            setStartY(startY);
            setControlX1(controlX1);
            setControlY1(controlY1);
            setControlX2(controlX2);
            setControlY2(controlY2);
            setEndX(endX);
            setEndY(endY);
        }
        CNAUI_PROPERTY(double, StartX, startX)
        CNAUI_PROPERTY(double, StartY, startY)
        CNAUI_PROPERTY(double, ControlX1, controlX1)
        CNAUI_PROPERTY(double, ControlY1, controlY1)
        CNAUI_PROPERTY(double, ControlX2, controlX2)
        CNAUI_PROPERTY(double, ControlY2, controlY2)
        CNAUI_PROPERTY(double, EndX, endX)
        CNAUI_PROPERTY(double, EndY, endY)
        [[nodiscard]] std::string_view getTypeSelector() const override { return "CubicCurve"; }

    protected:
        [[nodiscard]] detail::Path2D outline() const override;

    private:
        css::OwnedProperty<double> startX_{this, "startX", 0.0, [this] { shapeChanged(); }};
        css::OwnedProperty<double> startY_{this, "startY", 0.0, [this] { shapeChanged(); }};
        css::OwnedProperty<double> controlX1_{this, "controlX1", 0.0, [this] { shapeChanged(); }};
        css::OwnedProperty<double> controlY1_{this, "controlY1", 0.0, [this] { shapeChanged(); }};
        css::OwnedProperty<double> controlX2_{this, "controlX2", 0.0, [this] { shapeChanged(); }};
        css::OwnedProperty<double> controlY2_{this, "controlY2", 0.0, [this] { shapeChanged(); }};
        css::OwnedProperty<double> endX_{this, "endX", 0.0, [this] { shapeChanged(); }};
        css::OwnedProperty<double> endY_{this, "endY", 0.0, [this] { shapeChanged(); }};
    };
}
