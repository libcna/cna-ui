// SPDX-License-Identifier: MIT
#pragma once

#include <algorithm>
#include <cmath>
#include <numbers>
#include <string>

namespace cnaui::geometry
{
    /// A point or a vector in space.
    class Point3D
    {
    public:
        constexpr Point3D() = default;
        constexpr Point3D(double x, double y, double z) : x_(x), y_(y), z_(z) {}
        static const Point3D ZERO;

        [[nodiscard]] constexpr double getX() const { return x_; }
        [[nodiscard]] constexpr double getY() const { return y_; }
        [[nodiscard]] constexpr double getZ() const { return z_; }
        [[nodiscard]] constexpr Point3D add(Point3D p) const { return {x_ + p.x_, y_ + p.y_, z_ + p.z_}; }
        [[nodiscard]] constexpr Point3D add(double x, double y, double z) const { return add({x, y, z}); }
        [[nodiscard]] constexpr Point3D subtract(Point3D p) const { return {x_ - p.x_, y_ - p.y_, z_ - p.z_}; }
        [[nodiscard]] constexpr Point3D subtract(double x, double y, double z) const { return subtract({x, y, z}); }
        [[nodiscard]] constexpr Point3D multiply(double factor) const { return {x_ * factor, y_ * factor, z_ * factor}; }
        [[nodiscard]] constexpr Point3D midpoint(Point3D p) const { return interpolate(p, 0.5); }
        [[nodiscard]] constexpr Point3D midpoint(double x, double y, double z) const { return midpoint({x, y, z}); }
        [[nodiscard]] constexpr Point3D interpolate(Point3D end, double t) const { return add(end.subtract(*this).multiply(std::clamp(t, 0.0, 1.0))); }
        [[nodiscard]] constexpr double dotProduct(Point3D p) const { return x_ * p.x_ + y_ * p.y_ + z_ * p.z_; }
        [[nodiscard]] constexpr double dotProduct(double x, double y, double z) const { return dotProduct({x, y, z}); }
        [[nodiscard]] constexpr Point3D crossProduct(Point3D p) const
        {
            return {y_ * p.z_ - z_ * p.y_, z_ * p.x_ - x_ * p.z_, x_ * p.y_ - y_ * p.x_};
        }
        [[nodiscard]] constexpr Point3D crossProduct(double x, double y, double z) const { return crossProduct({x, y, z}); }
        [[nodiscard]] double magnitude() const { return std::hypot(x_, y_, z_); }
        [[nodiscard]] double distance(Point3D p) const { return subtract(p).magnitude(); }
        [[nodiscard]] double distance(double x, double y, double z) const { return distance({x, y, z}); }
        [[nodiscard]] Point3D normalize() const
        {
            const double length = magnitude();
            return length == 0.0 ? Point3D() : multiply(1.0 / length);
        }
        /// Between two vectors in degrees, from 0 to 180; NaN when one of them has no length.
        [[nodiscard]] double angle(Point3D p) const
        {
            const double lengths = magnitude() * p.magnitude();
            return lengths == 0.0 ? std::nan("") : std::acos(std::clamp(dotProduct(p) / lengths, -1.0, 1.0)) * 180.0 / std::numbers::pi;
        }
        [[nodiscard]] double angle(double x, double y, double z) const { return angle({x, y, z}); }
        /// At this point between the directions to @p p1 and @p p2.
        [[nodiscard]] double angle(Point3D p1, Point3D p2) const { return p1.subtract(*this).angle(p2.subtract(*this)); }
        /// As JavaFX writes it: "Point3D [x = 1.0, y = 2.0, z = 3.0]".
        [[nodiscard]] std::string toString() const;
        friend constexpr bool operator==(Point3D, Point3D) = default;

    private:
        double x_ = 0.0, y_ = 0.0, z_ = 0.0;
    };
    inline constexpr Point3D Point3D::ZERO{};
}
