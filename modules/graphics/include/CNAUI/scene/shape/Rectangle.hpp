// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/scene/shape/Shape.hpp"

namespace cnaui::scene::shape
{
    /// A rectangle, optionally with round corners.
    class Rectangle : public Shape
    {
    public:
        Rectangle() {}
        Rectangle(double x, double y, double width, double height) : Rectangle()
        {
            setX(x);
            setY(y);
            setWidth(width);
            setHeight(height);
        }
        Rectangle(double width, double height) : Rectangle()
        {
            setWidth(width);
            setHeight(height);
        }
        Rectangle(double width, double height, paint::Paint fill) : Rectangle(width, height) { setFill(std::move(fill)); }
        CNAUI_PROPERTY(double, X, x)
        CNAUI_PROPERTY(double, Y, y)
        CNAUI_PROPERTY(double, Width, width)
        CNAUI_PROPERTY(double, Height, height)
        CNAUI_PROPERTY(double, ArcWidth, arcWidth)
        CNAUI_PROPERTY(double, ArcHeight, arcHeight)
        [[nodiscard]] std::string_view getTypeSelector() const override { return "Rectangle"; }

    protected:
        [[nodiscard]] detail::Path2D outline() const override;
        void paint(detail::Painter& painter) const override;

    private:
        css::OwnedProperty<double> x_{this, "x", 0.0, [this] { shapeChanged(); }};
        css::OwnedProperty<double> y_{this, "y", 0.0, [this] { shapeChanged(); }};
        css::OwnedProperty<double> width_{this, "width", 0.0, [this] { shapeChanged(); }};
        css::OwnedProperty<double> height_{this, "height", 0.0, [this] { shapeChanged(); }};
        css::StyleableProperty<double> arcWidth_{this, this, "arcWidth", "-fx-arc-width", 0.0, [this] { shapeChanged(); }};
        css::StyleableProperty<double> arcHeight_{this, this, "arcHeight", "-fx-arc-height", 0.0, [this] { shapeChanged(); }};
    };
}
