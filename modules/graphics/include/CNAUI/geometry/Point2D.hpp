// SPDX-License-Identifier: MIT
#pragma once

#include <cmath>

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
        [[nodiscard]] constexpr Point2D multiply(double factor) const { return {x_ * factor, y_ * factor}; }
        [[nodiscard]] constexpr Point2D midpoint(Point2D p) const { return {(x_ + p.x_) / 2, (y_ + p.y_) / 2}; }
        [[nodiscard]] constexpr double dotProduct(Point2D p) const { return x_ * p.x_ + y_ * p.y_; }
        [[nodiscard]] double magnitude() const { return std::hypot(x_, y_); }
        [[nodiscard]] double distance(Point2D p) const { return subtract(p).magnitude(); }
        [[nodiscard]] Point2D normalize() const
        {
            const double length = magnitude();
            return length == 0.0 ? Point2D() : multiply(1.0 / length);
        }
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
