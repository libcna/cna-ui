// SPDX-License-Identifier: MIT
#pragma once

#include <algorithm>

#include "CNAUI/geometry/Point2D.hpp"

namespace cnaui::geometry
{
    /// An immutable axis-aligned box. Combines JavaFX's Bounds, BoundingBox and Rectangle2D; depth
    /// does not exist because CNAUI is two-dimensional. A box with negative size is empty.
    class Bounds
    {
    public:
        /// JavaFX: Rectangle2D.EMPTY, a point at 0, 0.
        static const Bounds EMPTY;
        /// An empty box.
        constexpr Bounds() : Bounds(0, 0, -1, -1) {}
        constexpr Bounds(double minX, double minY, double width, double height)
            : minX_(minX), minY_(minY), width_(width), height_(height)
        {
        }
        [[nodiscard]] static constexpr Bounds ofCorners(double x0, double y0, double x1, double y1)
        {
            return {x0, y0, x1 - x0, y1 - y0};
        }

        [[nodiscard]] constexpr double getMinX() const { return minX_; }
        [[nodiscard]] constexpr double getMinY() const { return minY_; }
        [[nodiscard]] constexpr double getMaxX() const { return minX_ + width_; }
        [[nodiscard]] constexpr double getMaxY() const { return minY_ + height_; }
        [[nodiscard]] constexpr double getWidth() const { return width_; }
        [[nodiscard]] constexpr double getHeight() const { return height_; }
        [[nodiscard]] constexpr double getCenterX() const { return minX_ + width_ / 2; }
        [[nodiscard]] constexpr double getCenterY() const { return minY_ + height_ / 2; }
        [[nodiscard]] constexpr bool isEmpty() const { return width_ < 0 || height_ < 0; }

        [[nodiscard]] constexpr bool contains(double x, double y) const
        {
            return !isEmpty() && x >= minX_ && x <= getMaxX() && y >= minY_ && y <= getMaxY();
        }
        [[nodiscard]] constexpr bool contains(Point2D p) const { return contains(p.getX(), p.getY()); }
        [[nodiscard]] constexpr bool contains(const Bounds& b) const
        {
            return !isEmpty() && !b.isEmpty() && b.minX_ >= minX_ && b.minY_ >= minY_ && b.getMaxX() <= getMaxX() && b.getMaxY() <= getMaxY();
        }
        [[nodiscard]] constexpr bool contains(double x, double y, double width, double height) const { return contains(Bounds(x, y, width, height)); }
        [[nodiscard]] constexpr bool intersects(double x, double y, double width, double height) const { return intersects(Bounds(x, y, width, height)); }
        [[nodiscard]] constexpr bool intersects(const Bounds& b) const
        {
            return !isEmpty() && !b.isEmpty() && b.getMaxX() >= minX_ && b.getMaxY() >= minY_ && b.minX_ <= getMaxX() && b.minY_ <= getMaxY();
        }
        [[nodiscard]] constexpr Bounds united(const Bounds& b) const
        {
            if (isEmpty())
                return b;
            if (b.isEmpty())
                return *this;
            return ofCorners(std::min(minX_, b.minX_), std::min(minY_, b.minY_), std::max(getMaxX(), b.getMaxX()), std::max(getMaxY(), b.getMaxY()));
        }
        [[nodiscard]] constexpr Bounds intersected(const Bounds& b) const
        {
            if (isEmpty() || b.isEmpty())
                return {};
            const double x0 = std::max(minX_, b.minX_), y0 = std::max(minY_, b.minY_);
            const double x1 = std::min(getMaxX(), b.getMaxX()), y1 = std::min(getMaxY(), b.getMaxY());
            return x1 < x0 || y1 < y0 ? Bounds() : ofCorners(x0, y0, x1, y1);
        }
        [[nodiscard]] constexpr Bounds expanded(double by) const { return {minX_ - by, minY_ - by, width_ + 2 * by, height_ + 2 * by}; }
        /// As JavaFX writes a BoundingBox, with the third dimension that is always 0 here:
        /// "BoundingBox [minX:1.0, minY:2.0, minZ:0.0, width:30.0, height:40.0, depth:0.0, maxX:31.0, maxY:42.0, maxZ:0.0]"
        [[nodiscard]] std::string toString() const;
        friend constexpr bool operator==(const Bounds&, const Bounds&) = default;

    private:
        double minX_, minY_, width_, height_;
    };
    inline constexpr Bounds Bounds::EMPTY{0, 0, 0, 0};
    using BoundingBox = Bounds;
    using Rectangle2D = Bounds;
}
