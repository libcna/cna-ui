// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/scene/shape/Shape.hpp"

namespace cnaui::scene::shape
{
    /// A closed figure with straight sides. Points are x, y, x, y, ...
    class Polygon : public Shape
    {
    public:
        Polygon() {}
        explicit Polygon(std::vector<double> points) : Polygon() { points_.addAll(std::move(points)); }
        template <std::convertible_to<double>... Points>
            requires(sizeof...(Points) >= 2)
        explicit Polygon(Points... points) : Polygon(std::vector<double>{static_cast<double>(points)...})
        {
        }
        [[nodiscard]] collections::ObservableList<double>& getPoints() { return points_; }
        [[nodiscard]] std::string_view getTypeSelector() const override { return "Polygon"; }

    protected:
        [[nodiscard]] detail::Path2D outline() const override;

    private:
        collections::ObservableList<double> points_;
        util::ScopedSubscription listener_{points_.subscribe([this] { shapeChanged(); })};
    };
}
