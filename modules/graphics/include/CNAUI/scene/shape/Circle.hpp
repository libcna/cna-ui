// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/scene/shape/Shape.hpp"

namespace cnaui::scene::shape
{
    /// A circle.
    class Circle : public Shape
    {
    public:
        Circle() {}
        Circle(double centerX, double centerY, double radius) : Circle()
        {
            setCenterX(centerX);
            setCenterY(centerY);
            setRadius(radius);
        }
        Circle(double centerX, double centerY, double radius, paint::Paint fill) : Circle(centerX, centerY, radius) { setFill(std::move(fill)); }
        explicit Circle(double radius) : Circle()
        {
            setRadius(radius);
        }
        Circle(double radius, paint::Paint fill) : Circle(radius) { setFill(std::move(fill)); }
        CNAUI_PROPERTY(double, CenterX, centerX)
        CNAUI_PROPERTY(double, CenterY, centerY)
        CNAUI_PROPERTY(double, Radius, radius)
        [[nodiscard]] std::string_view getTypeSelector() const override { return "Circle"; }

    protected:
        [[nodiscard]] detail::Path2D outline() const override;

    private:
        css::OwnedProperty<double> centerX_{this, "centerX", 0.0, [this] { shapeChanged(); }};
        css::OwnedProperty<double> centerY_{this, "centerY", 0.0, [this] { shapeChanged(); }};
        css::OwnedProperty<double> radius_{this, "radius", 0.0, [this] { shapeChanged(); }};
    };
}
