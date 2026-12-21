// SPDX-License-Identifier: MIT
#pragma once

#include <optional>

#include "CNAUI/scene/paint/Color.hpp"

namespace cnaui::scene::effect
{
    /// A soft shadow of a node. Rounded rectangles, that is regions, get an exact shadow; for other
    /// nodes it follows the bounding box. See docs/api-compatibility for the other effects.
    class DropShadow
    {
    public:
        DropShadow() : DropShadow(10, paint::Color::BLACK) {}
        DropShadow(double radius, const paint::Color& color) : DropShadow(radius, 0, 0, color) {}
        DropShadow(double radius, double offsetX, double offsetY, const paint::Color& color)
            : radius_(radius), offsetX_(offsetX), offsetY_(offsetY), color_(color)
        {
        }
        [[nodiscard]] double getRadius() const { return radius_; }
        [[nodiscard]] double getOffsetX() const { return offsetX_; }
        [[nodiscard]] double getOffsetY() const { return offsetY_; }
        [[nodiscard]] double getSpread() const { return spread_; }
        void setSpread(double spread) { spread_ = spread; }
        [[nodiscard]] const paint::Color& getColor() const { return color_; }
        friend bool operator==(const DropShadow&, const DropShadow&) = default;

    private:
        double radius_, offsetX_, offsetY_, spread_ = 0;
        paint::Color color_;
    };

    /// The effect of a node, or none.
    using Effect = std::optional<DropShadow>;
}
