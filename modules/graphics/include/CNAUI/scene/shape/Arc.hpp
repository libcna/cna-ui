// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/scene/shape/Shape.hpp"

namespace cnaui::scene::shape
{
    /// A part of an ellipse; angles in degrees, counterclockwise from three o'clock.
    class Arc : public Shape
    {
    public:
        Arc() {}
        Arc(double centerX, double centerY, double radiusX, double radiusY, double startAngle, double length) : Arc()
        {
            setCenterX(centerX);
            setCenterY(centerY);
            setRadiusX(radiusX);
            setRadiusY(radiusY);
            setStartAngle(startAngle);
            setLength(length);
        }
        CNAUI_PROPERTY(double, CenterX, centerX)
        CNAUI_PROPERTY(double, CenterY, centerY)
        CNAUI_PROPERTY(double, RadiusX, radiusX)
        CNAUI_PROPERTY(double, RadiusY, radiusY)
        CNAUI_PROPERTY(double, StartAngle, startAngle)
        CNAUI_PROPERTY(double, Length, length)
        CNAUI_PROPERTY(ArcType, Type, type)
        [[nodiscard]] std::string_view getTypeSelector() const override { return "Arc"; }

    protected:
        [[nodiscard]] detail::Path2D outline() const override;

    private:
        css::OwnedProperty<double> centerX_{this, "centerX", 0.0, [this] { shapeChanged(); }};
        css::OwnedProperty<double> centerY_{this, "centerY", 0.0, [this] { shapeChanged(); }};
        css::OwnedProperty<double> radiusX_{this, "radiusX", 0.0, [this] { shapeChanged(); }};
        css::OwnedProperty<double> radiusY_{this, "radiusY", 0.0, [this] { shapeChanged(); }};
        css::OwnedProperty<double> startAngle_{this, "startAngle", 0.0, [this] { shapeChanged(); }};
        css::OwnedProperty<double> length_{this, "length", 0.0, [this] { shapeChanged(); }};
        css::OwnedProperty<ArcType> type_{this, "type", ArcType::OPEN, [this] { shapeChanged(); }};
    };
}
