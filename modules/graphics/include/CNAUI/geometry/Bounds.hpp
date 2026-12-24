// SPDX-License-Identifier: MIT
#pragma once

#include <algorithm>

#include "CNAUI/geometry/Point2D.hpp"
#include "CNAUI/geometry/Point3D.hpp"

namespace cnaui::geometry
{
    /// An immutable axis-aligned box in space. Combines JavaFX's Bounds, BoundingBox and Rectangle2D; a box made
    /// with four numbers lies in the plane z = 0 and has no depth. A box with negative size is empty. As in JavaFX
    /// (tools/javafx-probes/Bounds3DLab), the queries with two coordinates ask at z = 0.
    class Bounds
    {
    public:
        /// JavaFX: Rectangle2D.EMPTY, a point at 0, 0.
        static const Bounds EMPTY;
        /// An empty box.
        constexpr Bounds() : Bounds(0, 0, -1, -1) {}
        constexpr Bounds(double minX, double minY, double width, double height) : Bounds(minX, minY, 0, width, height, 0) {}
        constexpr Bounds(double minX, double minY, double minZ, double width, double height, double depth)
            : minX_(minX), minY_(minY), minZ_(minZ), width_(width), height_(height), depth_(depth)
        {
        }
        [[nodiscard]] static constexpr Bounds ofCorners(double x0, double y0, double x1, double y1)
        {
            return {x0, y0, x1 - x0, y1 - y0};
        }
        [[nodiscard]] static constexpr Bounds ofCorners(double x0, double y0, double z0, double x1, double y1, double z1)
        {
            return {x0, y0, z0, x1 - x0, y1 - y0, z1 - z0};
        }

        [[nodiscard]] constexpr double getMinX() const { return minX_; }
        [[nodiscard]] constexpr double getMinY() const { return minY_; }
        [[nodiscard]] constexpr double getMinZ() const { return minZ_; }
        [[nodiscard]] constexpr double getMaxX() const { return minX_ + width_; }
        [[nodiscard]] constexpr double getMaxY() const { return minY_ + height_; }
        [[nodiscard]] constexpr double getMaxZ() const { return minZ_ + depth_; }
        [[nodiscard]] constexpr double getWidth() const { return width_; }
        [[nodiscard]] constexpr double getHeight() const { return height_; }
        [[nodiscard]] constexpr double getDepth() const { return depth_; }
        [[nodiscard]] constexpr double getCenterX() const { return minX_ + width_ / 2; }
        [[nodiscard]] constexpr double getCenterY() const { return minY_ + height_ / 2; }
        [[nodiscard]] constexpr double getCenterZ() const { return minZ_ + depth_ / 2; }
        [[nodiscard]] constexpr bool isEmpty() const { return width_ < 0 || height_ < 0 || depth_ < 0; }

        [[nodiscard]] constexpr bool contains(double x, double y, double z) const
        {
            return !isEmpty() && x >= minX_ && x <= getMaxX() && y >= minY_ && y <= getMaxY() && z >= minZ_ && z <= getMaxZ();
        }
        [[nodiscard]] constexpr bool contains(double x, double y) const { return contains(x, y, 0); }
        [[nodiscard]] constexpr bool contains(Point2D p) const { return contains(p.getX(), p.getY()); }
        [[nodiscard]] constexpr bool contains(Point3D p) const { return contains(p.getX(), p.getY(), p.getZ()); }
        [[nodiscard]] constexpr bool contains(const Bounds& b) const
        {
            return !isEmpty() && !b.isEmpty() && b.minX_ >= minX_ && b.minY_ >= minY_ && b.minZ_ >= minZ_ && b.getMaxX() <= getMaxX() && b.getMaxY() <= getMaxY() &&
                   b.getMaxZ() <= getMaxZ();
        }
        [[nodiscard]] constexpr bool contains(double x, double y, double width, double height) const { return contains(Bounds(x, y, width, height)); }
        [[nodiscard]] constexpr bool contains(double x, double y, double z, double width, double height, double depth) const
        {
            return contains(Bounds(x, y, z, width, height, depth));
        }
        [[nodiscard]] constexpr bool intersects(double x, double y, double width, double height) const { return intersects(Bounds(x, y, width, height)); }
        [[nodiscard]] constexpr bool intersects(double x, double y, double z, double width, double height, double depth) const
        {
            return intersects(Bounds(x, y, z, width, height, depth));
        }
        [[nodiscard]] constexpr bool intersects(const Bounds& b) const
        {
            return !isEmpty() && !b.isEmpty() && b.getMaxX() >= minX_ && b.getMaxY() >= minY_ && b.getMaxZ() >= minZ_ && b.minX_ <= getMaxX() && b.minY_ <= getMaxY() &&
                   b.minZ_ <= getMaxZ();
        }
        [[nodiscard]] constexpr Bounds united(const Bounds& b) const
        {
            if (isEmpty())
                return b;
            if (b.isEmpty())
                return *this;
            return ofCorners(std::min(minX_, b.minX_), std::min(minY_, b.minY_), std::min(minZ_, b.minZ_), std::max(getMaxX(), b.getMaxX()), std::max(getMaxY(), b.getMaxY()),
                             std::max(getMaxZ(), b.getMaxZ()));
        }
        [[nodiscard]] constexpr Bounds intersected(const Bounds& b) const
        {
            if (isEmpty() || b.isEmpty())
                return {};
            const double x0 = std::max(minX_, b.minX_), y0 = std::max(minY_, b.minY_), z0 = std::max(minZ_, b.minZ_);
            const double x1 = std::min(getMaxX(), b.getMaxX()), y1 = std::min(getMaxY(), b.getMaxY()), z1 = std::min(getMaxZ(), b.getMaxZ());
            return x1 < x0 || y1 < y0 || z1 < z0 ? Bounds() : ofCorners(x0, y0, z0, x1, y1, z1);
        }
        /// Larger by @p by on each side in x and y; the depth stays.
        [[nodiscard]] constexpr Bounds expanded(double by) const { return {minX_ - by, minY_ - by, minZ_, width_ + 2 * by, height_ + 2 * by, depth_}; }
        /// As JavaFX writes a BoundingBox:
        /// "BoundingBox [minX:1.0, minY:2.0, minZ:0.0, width:30.0, height:40.0, depth:0.0, maxX:31.0, maxY:42.0, maxZ:0.0]"
        [[nodiscard]] std::string toString() const;
        friend constexpr bool operator==(const Bounds&, const Bounds&) = default;

    private:
        double minX_, minY_, minZ_, width_, height_, depth_;
    };
    inline constexpr Bounds Bounds::EMPTY{0, 0, 0, 0};
    using BoundingBox = Bounds;
    using Rectangle2D = Bounds;
}
