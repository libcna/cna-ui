// SPDX-License-Identifier: MIT
#pragma once

namespace cnaui::geometry
{
    class Dimension2D
    {
    public:
        constexpr Dimension2D(double width, double height) : width_(width), height_(height) {}
        [[nodiscard]] constexpr double getWidth() const { return width_; }
        [[nodiscard]] constexpr double getHeight() const { return height_; }
        friend constexpr bool operator==(Dimension2D, Dimension2D) = default;

    private:
        double width_, height_;
    };
}
