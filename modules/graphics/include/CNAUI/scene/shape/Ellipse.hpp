// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/scene/shape/Shape.hpp"

namespace cnaui::scene::shape
{
    /// An ellipse.
    class Ellipse : public Shape
    {
    public:
        Ellipse() {}
        Ellipse(double centerX, double centerY, double radiusX, double radiusY) : Ellipse()
        {
            setCenterX(centerX);
            setCenterY(centerY);
            setRadiusX(radiusX);
            setRadiusY(radiusY);
        }
        Ellipse(double radiusX, double radiusY) : Ellipse()
        {
            setRadiusX(radiusX);
            setRadiusY(radiusY);
        }
        CNAUI_PROPERTY(double, CenterX, centerX)
        CNAUI_PROPERTY(double, CenterY, centerY)
        CNAUI_PROPERTY(double, RadiusX, radiusX)
        CNAUI_PROPERTY(double, RadiusY, radiusY)
        [[nodiscard]] std::string_view getTypeSelector() const override { return "Ellipse"; }

    protected:
        [[nodiscard]] detail::Path2D outline() const override;

    private:
        css::OwnedProperty<double> centerX_{this, "centerX", 0.0, [this] { shapeChanged(); }};
        css::OwnedProperty<double> centerY_{this, "centerY", 0.0, [this] { shapeChanged(); }};
        css::OwnedProperty<double> radiusX_{this, "radiusX", 0.0, [this] { shapeChanged(); }};
        css::OwnedProperty<double> radiusY_{this, "radiusY", 0.0, [this] { shapeChanged(); }};
    };
}
