// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/scene/shape/Shape.hpp"

namespace cnaui::scene::shape
{
    /// Connected line segments. Points are x, y, x, y, ...
    class Polyline : public Shape
    {
    public:
        Polyline() : Shape({}, paint::Color::BLACK) {}
        explicit Polyline(std::vector<double> points) : Polyline() { points_.addAll(std::move(points)); }
        template <std::convertible_to<double>... Points>
            requires(sizeof...(Points) >= 2)
        explicit Polyline(Points... points) : Polyline(std::vector<double>{static_cast<double>(points)...})
        {
        }
        [[nodiscard]] collections::ObservableList<double>& getPoints() { return points_; }
        [[nodiscard]] std::string_view getTypeSelector() const override { return "Polyline"; }

    protected:
        [[nodiscard]] detail::Path2D outline() const override;

    private:
        collections::ObservableList<double> points_;
        util::ScopedSubscription listener_{points_.subscribe([this] { shapeChanged(); })};
    };
}
