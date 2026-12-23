// SPDX-License-Identifier: MIT
#pragma once

#include <algorithm>
#include <cmath>
#include <numbers>
#include <string>

namespace cnaui::geometry
{
    class Point2D
    {
    public:
        constexpr Point2D() = default;
        constexpr Point2D(double x, double y) : x_(x), y_(y) {}
        static const Point2D ZERO;

        [[nodiscard]] constexpr double getX() const { return x_; }
        [[nodiscard]] constexpr double getY() const { return y_; }
        [[nodiscard]] constexpr Point2D add(Point2D p) const { return {x_ + p.x_, y_ + p.y_}; }
        [[nodiscard]] constexpr Point2D add(double x, double y) const { return {x_ + x, y_ + y}; }
        [[nodiscard]] constexpr Point2D subtract(Point2D p) const { return {x_ - p.x_, y_ - p.y_}; }
        [[nodiscard]] constexpr Point2D subtract(double x, double y) const { return {x_ - x, y_ - y}; }
        [[nodiscard]] constexpr Point2D multiply(double factor) const { return {x_ * factor, y_ * factor}; }
        [[nodiscard]] constexpr Point2D midpoint(Point2D p) const { return {(x_ + p.x_) / 2, (y_ + p.y_) / 2}; }
        [[nodiscard]] constexpr Point2D midpoint(double x, double y) const { return midpoint(Point2D(x, y)); }
        [[nodiscard]] constexpr double dotProduct(double x, double y) const { return x_ * x + y_ * y; }
        [[nodiscard]] constexpr double dotProduct(Point2D p) const { return x_ * p.x_ + y_ * p.y_; }
        [[nodiscard]] double magnitude() const { return std::hypot(x_, y_); }
        [[nodiscard]] double distance(Point2D p) const { return subtract(p).magnitude(); }
        [[nodiscard]] double distance(double x, double y) const { return distance(Point2D(x, y)); }
        [[nodiscard]] Point2D normalize() const
        {
            const double length = magnitude();
            return length == 0.0 ? Point2D() : Point2D(x_ / length, y_ / length);
        }
        [[nodiscard]] constexpr Point2D interpolate(Point2D end, double t) const { return add(end.subtract(*this).multiply(std::clamp(t, 0.0, 1.0))); }
        [[nodiscard]] constexpr Point2D interpolate(double x, double y, double t) const { return interpolate({x, y}, t); }
        /// Between two vectors in degrees, from 0 to 180; NaN when one of them has no length.
        [[nodiscard]] double angle(Point2D p) const
        {
            // One root of the product, as in JavaFX: two equal directions are 0 degrees exactly.
            const double lengths = std::sqrt((x_ * x_ + y_ * y_) * (p.x_ * p.x_ + p.y_ * p.y_));
            return lengths == 0.0 ? std::nan("") : std::acos(std::clamp(dotProduct(p) / lengths, -1.0, 1.0)) * 180.0 / std::numbers::pi;
        }
        [[nodiscard]] double angle(double x, double y) const { return angle({x, y}); }
        /// At this point between the directions to @p p1 and @p p2.
        [[nodiscard]] double angle(Point2D p1, Point2D p2) const { return p1.subtract(*this).angle(p2.subtract(*this)); }
        /// "Point2D [x = 1.0, y = 2.5]", as JavaFX writes it.
        [[nodiscard]] std::string toString() const;
        friend constexpr bool operator==(Point2D, Point2D) = default;
        friend constexpr Point2D operator+(Point2D a, Point2D b) { return a.add(b); }
        friend constexpr Point2D operator-(Point2D a, Point2D b) { return a.subtract(b); }
        friend constexpr Point2D operator*(Point2D a, double f) { return a.multiply(f); }

    private:
        double x_ = 0.0;
        double y_ = 0.0;
    };
    inline constexpr Point2D Point2D::ZERO{};
}
