// SPDX-License-Identifier: MIT
#pragma once

#include <vector>

#include "CNAUI/geometry/Bounds.hpp"
#include "CNAUI/scene/shape/StrokeLineCap.hpp"
#include "CNAUI/scene/shape/StrokeLineJoin.hpp"
#include "CNAUI/scene/transform/Transform.hpp"

namespace cnaui::detail
{
    using geometry::Bounds;
    using geometry::Point2D;
    using scene::transform::Matrix;

    /// A geometric outline of lines and curves, in the local coordinates of a node.
    class Path2D
    {
    public:
        struct Polyline
        {
            std::vector<Point2D> points;
            bool closed = false;
        };

        void moveTo(double x, double y);
        void lineTo(double x, double y);
        void quadTo(double cx, double cy, double x, double y);
        void cubicTo(double c1x, double c1y, double c2x, double c2y, double x, double y);
        /// SVG-style elliptical arc from the current point.
        void arcTo(double radiusX, double radiusY, double rotationDegrees, bool largeArc, bool sweep, double x, double y);
        void close();

        void addRect(const Bounds& bounds);
        void addRoundRect(const Bounds& bounds, double arcRadiusX, double arcRadiusY);
        void addEllipse(double centerX, double centerY, double radiusX, double radiusY);
        /// JavaFX Arc: angles in degrees, counterclockwise from three o'clock.
        void addArc(double centerX, double centerY, double radiusX, double radiusY, double startAngle, double length, bool startNew = true);
        void append(const Path2D& other, const Matrix& transform);

        [[nodiscard]] bool empty() const { return commands_.empty(); }
        /// Whether this is exactly one rectangle made by addRect().
        [[nodiscard]] bool isRect() const { return rect_ && commands_.size() == 5; }
        [[nodiscard]] Point2D currentPoint() const { return points_.empty() ? Point2D() : points_.back(); }
        /// Tight box around the curves, empty for an empty path.
        [[nodiscard]] Bounds bounds() const;
        /// The box around all that a centred stroke of @p width reaches, with its caps, joins and miter limit, worked out
        /// from the curves themselves (their exact directions at ends and corners), without dashes.
        [[nodiscard]] Bounds strokeBounds(double width, scene::shape::StrokeLineCap cap, scene::shape::StrokeLineJoin join, double miterLimit) const;
        /// The same for the stroke drawn here and then taken elsewhere by the 2D transform @p transform: the box there around
        /// what it reaches.
        [[nodiscard]] Bounds strokeBounds(double width, scene::shape::StrokeLineCap cap, scene::shape::StrokeLineJoin join, double miterLimit,
                                          const Matrix& transform) const;
        [[nodiscard]] bool contains(double x, double y, bool evenOdd = false) const;

        /// Transforms and approximates the curves within @p tolerance units of the target space.
        [[nodiscard]] std::vector<Polyline> flatten(const Matrix& transform, double tolerance = 0.1) const;

    private:
        enum class Command : unsigned char { Move, Line, Quad, Cubic, Close };
        std::vector<Command> commands_;
        std::vector<Point2D> points_;
        Point2D start_;
        bool rect_ = false;
    };

    [[nodiscard]] bool isConvex(const std::vector<Point2D>& polygon);
}
