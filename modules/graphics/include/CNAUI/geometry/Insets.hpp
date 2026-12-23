// SPDX-License-Identifier: MIT
#pragma once

#include <string>

namespace cnaui::geometry
{
    /// Inside offsets of the four sides of a rectangle.
    class Insets
    {
    public:
        constexpr Insets() = default;
        constexpr explicit Insets(double all) : Insets(all, all, all, all) {}
        constexpr Insets(double top, double right, double bottom, double left) : top_(top), right_(right), bottom_(bottom), left_(left) {}
        static const Insets EMPTY;

        [[nodiscard]] constexpr double getTop() const { return top_; }
        [[nodiscard]] constexpr double getRight() const { return right_; }
        [[nodiscard]] constexpr double getBottom() const { return bottom_; }
        [[nodiscard]] constexpr double getLeft() const { return left_; }
        /// "Insets [top=1.0, right=2.0, bottom=3.0, left=4.0]", as JavaFX writes it.
        [[nodiscard]] std::string toString() const;
        friend constexpr bool operator==(const Insets&, const Insets&) = default;
        friend constexpr Insets operator+(const Insets& a, const Insets& b)
        {
            return {a.top_ + b.top_, a.right_ + b.right_, a.bottom_ + b.bottom_, a.left_ + b.left_};
        }

    private:
        double top_ = 0, right_ = 0, bottom_ = 0, left_ = 0;
    };
    inline constexpr Insets Insets::EMPTY{};
}
