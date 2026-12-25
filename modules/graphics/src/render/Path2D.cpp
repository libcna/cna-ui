// SPDX-License-Identifier: MIT
#include "CNAUI/detail/render/Path2D.hpp"
#include <limits>

#include <algorithm>
#include <cmath>
#include <numbers>

namespace cnaui::detail
{
    void Path2D::moveTo(double x, double y)
    {
        commands_.push_back(Command::Move);
        points_.emplace_back(x, y);
        start_ = {x, y};
    }

    void Path2D::lineTo(double x, double y)
    {
        if (commands_.empty())
            return moveTo(x, y);
        commands_.push_back(Command::Line);
        points_.emplace_back(x, y);
    }

    void Path2D::quadTo(double cx, double cy, double x, double y)
    {
        if (commands_.empty())
            moveTo(cx, cy);
        commands_.push_back(Command::Quad);
        points_.emplace_back(cx, cy);
        points_.emplace_back(x, y);
    }

    void Path2D::cubicTo(double c1x, double c1y, double c2x, double c2y, double x, double y)
    {
        if (commands_.empty())
            moveTo(c1x, c1y);
        commands_.push_back(Command::Cubic);
        points_.emplace_back(c1x, c1y);
        points_.emplace_back(c2x, c2y);
        points_.emplace_back(x, y);
    }

    void Path2D::close()
    {
        if (commands_.empty() || commands_.back() == Command::Close)
            return;
        commands_.push_back(Command::Close);
        points_.push_back(start_); // the current point after closing
    }

    void Path2D::arcTo(double rx, double ry, double rotationDegrees, bool largeArc, bool sweep, double x, double y)
    {
        // Endpoint to center conversion as described in SVG 1.1, appendix F.6.
        const Point2D from = currentPoint();
        rx = std::abs(rx);
        ry = std::abs(ry);
        if (from == Point2D(x, y))
            return;
        if (rx == 0 || ry == 0)
            return lineTo(x, y);
        const double phi = rotationDegrees * std::numbers::pi / 180, cosPhi = std::cos(phi), sinPhi = std::sin(phi);
        const double dx = (from.getX() - x) / 2, dy = (from.getY() - y) / 2;
        const double px = cosPhi * dx + sinPhi * dy, py = -sinPhi * dx + cosPhi * dy;
        const double excess = px * px / (rx * rx) + py * py / (ry * ry);
        if (excess > 1)
        {
            rx *= std::sqrt(excess);
            ry *= std::sqrt(excess);
        }
        const double numerator = rx * rx * ry * ry - rx * rx * py * py - ry * ry * px * px;
        double factor = std::sqrt(std::max(0.0, numerator / (rx * rx * py * py + ry * ry * px * px)));
        if (largeArc == sweep)
            factor = -factor;
        const double ux = factor * rx * py / ry, uy = -factor * ry * px / rx;
        const double cx = cosPhi * ux - sinPhi * uy + (from.getX() + x) / 2, cy = sinPhi * ux + cosPhi * uy + (from.getY() + y) / 2;
        const double begin = std::atan2((py - uy) / ry, (px - ux) / rx);
        double extent = std::atan2((-py - uy) / ry, (-px - ux) / rx) - begin;
        if (sweep && extent < 0)
            extent += 2 * std::numbers::pi;
        else if (!sweep && extent > 0)
            extent -= 2 * std::numbers::pi;

        const Matrix toUser(cosPhi * rx, -sinPhi * ry, cx, sinPhi * rx, cosPhi * ry, cy);
        const int segments = std::max(1, static_cast<int>(std::ceil(std::abs(extent) / (std::numbers::pi / 2) - 1e-9)));
        const double step = extent / segments, handle = 4.0 / 3.0 * std::tan(step / 4);
        for (int i = 0; i < segments; ++i)
        {
            const double a = begin + i * step, b = a + step;
            const auto c1 = toUser.transform({std::cos(a) - handle * std::sin(a), std::sin(a) + handle * std::cos(a)});
            const auto c2 = toUser.transform({std::cos(b) + handle * std::sin(b), std::sin(b) - handle * std::cos(b)});
            const auto end = i + 1 == segments ? Point2D(x, y) : toUser.transform({std::cos(b), std::sin(b)});
            cubicTo(c1.getX(), c1.getY(), c2.getX(), c2.getY(), end.getX(), end.getY());
        }
    }

    void Path2D::addRect(const Bounds& b)
    {
        rect_ = commands_.empty();
        moveTo(b.getMinX(), b.getMinY());
        lineTo(b.getMaxX(), b.getMinY());
        lineTo(b.getMaxX(), b.getMaxY());
        lineTo(b.getMinX(), b.getMaxY());
        close();
    }

    void Path2D::addRoundRect(const Bounds& b, double rx, double ry)
    {
        rx = std::min(rx, b.getWidth() / 2);
        ry = std::min(ry, b.getHeight() / 2);
        if (rx <= 0 || ry <= 0)
            return addRect(b);
        const double x0 = b.getMinX(), y0 = b.getMinY(), x1 = b.getMaxX(), y1 = b.getMaxY();
        moveTo(x0 + rx, y0);
        lineTo(x1 - rx, y0);
        arcTo(rx, ry, 0, false, true, x1, y0 + ry);
        lineTo(x1, y1 - ry);
        arcTo(rx, ry, 0, false, true, x1 - rx, y1);
        lineTo(x0 + rx, y1);
        arcTo(rx, ry, 0, false, true, x0, y1 - ry);
        lineTo(x0, y0 + ry);
        arcTo(rx, ry, 0, false, true, x0 + rx, y0);
        close();
    }

    void Path2D::addEllipse(double cx, double cy, double rx, double ry)
    {
        moveTo(cx + rx, cy);
        arcTo(rx, ry, 0, false, true, cx, cy + ry);
        arcTo(rx, ry, 0, false, true, cx - rx, cy);
        arcTo(rx, ry, 0, false, true, cx, cy - ry);
        arcTo(rx, ry, 0, false, true, cx + rx, cy);
        close();
    }

    void Path2D::addArc(double cx, double cy, double rx, double ry, double startAngle, double length, bool startNew)
    {
        const auto at = [&](double degrees) {
            const double r = degrees * std::numbers::pi / 180;
            return Point2D(cx + rx * std::cos(r), cy - ry * std::sin(r));
        };
        length = std::clamp(length, -360.0, 360.0);
        const Point2D first = at(startAngle);
        startNew ? moveTo(first.getX(), first.getY()) : lineTo(first.getX(), first.getY());
        const int parts = std::max(1, static_cast<int>(std::ceil(std::abs(length) / 90)));
        for (int i = 1; i <= parts; ++i)
        {
            const Point2D end = at(startAngle + length * i / parts);
            arcTo(rx, ry, 0, false, length < 0, end.getX(), end.getY());
        }
    }

    void Path2D::append(const Path2D& other, const Matrix& transform)
    {
        commands_.insert(commands_.end(), other.commands_.begin(), other.commands_.end());
        for (const auto& p : other.points_)
            points_.push_back(transform.transform(p));
        start_ = transform.transform(other.start_);
    }

    namespace
    {
        /// One piece of an outline: a line (two points), a quadratic (three) or a cubic curve (four).
        struct Piece
        {
            std::vector<Point2D> p;
            [[nodiscard]] Point2D at(double t) const
            {
                const double u = 1 - t;
                if (p.size() == 2)
                    return p[0] * u + p[1] * t;
                if (p.size() == 3)
                    return p[0] * (u * u) + p[1] * (2 * u * t) + p[2] * (t * t);
                return p[0] * (u * u * u) + p[1] * (3 * u * u * t) + p[2] * (3 * u * t * t) + p[3] * (t * t * t);
            }
            /// The direction at t, of length 1; where the derivative vanishes, towards the next point that differs.
            [[nodiscard]] Point2D direction(double t) const
            {
                const double u = 1 - t;
                Point2D d;
                if (p.size() == 2)
                    d = p[1] - p[0];
                else if (p.size() == 3)
                    d = (p[1] - p[0]) * (2 * u) + (p[2] - p[1]) * (2 * t);
                else
                    d = (p[1] - p[0]) * (3 * u * u) + (p[2] - p[1]) * (6 * u * t) + (p[3] - p[2]) * (3 * t * t);
                if (d.magnitude() < 1e-12)
                {
                    if (t < 0.5)
                        for (std::size_t i = 1; i < p.size() && d.magnitude() < 1e-12; ++i)
                            d = p[i] - p[0];
                    else
                        for (std::size_t i = p.size() - 1; i-- > 0 && d.magnitude() < 1e-12;)
                            d = p.back() - p[i];
                }
                const double length = d.magnitude();
                return length > 0 ? d * (1 / length) : Point2D();
            }
            [[nodiscard]] bool degenerate() const
            {
                return std::ranges::all_of(p, [&](const Point2D& q) { return (q - p[0]).magnitude() < 1e-12; });
            }
        };
    }

    Bounds Path2D::strokeBounds(double width, scene::shape::StrokeLineCap cap, scene::shape::StrokeLineJoin join, double miterLimit) const
    {
        return strokeBounds(width, cap, join, miterLimit, Matrix());
    }

    Bounds Path2D::strokeBounds(double width, scene::shape::StrokeLineCap cap, scene::shape::StrokeLineJoin join, double miterLimit, const Matrix& transform) const
    {
        using scene::shape::StrokeLineCap;
        using scene::shape::StrokeLineJoin;
        const double half = width / 2;
        double minX = std::numeric_limits<double>::infinity(), minY = minX, maxX = -minX, maxY = -minX;
        const auto put = [&](Point2D q) {
            minX = std::min(minX, q.getX());
            minY = std::min(minY, q.getY());
            maxX = std::max(maxX, q.getX());
            maxY = std::max(maxY, q.getY());
        };
        const auto add = [&](Point2D q) { put(transform.transform(q)); };
        // A round end or corner: a circle of half the width, which the transform makes an ellipse reaching as far as the
        // lengths of the rows of its linear part.
        const double reachX = half * std::hypot(transform.getMxx(), transform.getMxy()), reachY = half * std::hypot(transform.getMyx(), transform.getMyy());
        const auto addRound = [&](Point2D centre) {
            const Point2D there = transform.transform(centre);
            put(there + Point2D(reachX, reachY));
            put(there - Point2D(reachX, reachY));
        };
        const auto normal = [](Point2D d) { return Point2D(-d.getY(), d.getX()); };
        const auto subpath = [&](const std::vector<Piece>& pieces, bool closed) {
            std::vector<const Piece*> real;
            for (const auto& piece : pieces)
                if (!piece.degenerate())
                    real.push_back(&piece);
            if (real.empty())
                return;
            // the body: the curve moved by half the width to both sides, finely sampled
            for (const Piece* piece : real)
            {
                const int samples = piece->p.size() == 2 ? 1 : 256;
                for (int i = 0; i <= samples; ++i)
                {
                    const double t = static_cast<double>(i) / samples;
                    const Point2D q = piece->at(t), n = normal(piece->direction(t)) * half;
                    add(q + n);
                    add(q - n);
                }
            }
            // the corners
            const auto corner = [&](const Piece& in, const Piece& out) {
                const Point2D vertex = out.p.front(), a = in.direction(1), b = out.direction(0);
                const double turn = a.getX() * b.getY() - a.getY() * b.getX(), along = a.getX() * b.getX() + a.getY() * b.getY();
                if (std::abs(turn) < 1e-12 && along > 0)
                    return;
                if (join == StrokeLineJoin::ROUND)
                {
                    addRound(vertex);
                    return;
                }
                if (join != StrokeLineJoin::MITER)
                    return; // a bevel reaches no farther than the body
                // the outer side of the turn
                const double side = turn > 0 ? -1 : 1;
                const Point2D na = normal(a) * side, nb = normal(b) * side;
                const Point2D sum = na + nb;
                const double cosHalf = sum.magnitude() / 2; // cos of half the angle between the normals = sin of half the inner angle
                if (cosHalf <= 1e-12 || 1 / cosHalf > miterLimit)
                    return;
                add(vertex + sum * (1 / sum.magnitude()) * (half / cosHalf));
            };
            for (std::size_t i = 1; i < real.size(); ++i)
                corner(*real[i - 1], *real[i]);
            if (closed)
            {
                corner(*real.back(), *real.front());
                return;
            }
            // the ends
            const auto end = [&](Point2D point, Point2D outward) {
                if (cap == StrokeLineCap::ROUND)
                    addRound(point);
                else if (cap == StrokeLineCap::SQUARE)
                {
                    const Point2D n = normal(outward) * half, ahead = point + outward * half;
                    add(ahead + n);
                    add(ahead - n);
                }
            };
            end(real.front()->p.front(), real.front()->direction(0) * -1);
            end(real.back()->p.back(), real.back()->direction(1));
        };
        std::vector<Piece> pieces;
        Point2D current, start;
        std::size_t k = 0;
        for (const Command command : commands_)
        {
            switch (command)
            {
            case Command::Move:
                subpath(pieces, false);
                pieces.clear();
                current = start = points_[k++];
                break;
            case Command::Line:
                pieces.push_back({{current, points_[k]}});
                current = points_[k++];
                break;
            case Command::Quad:
                pieces.push_back({{current, points_[k], points_[k + 1]}});
                current = points_[k + 1];
                k += 2;
                break;
            case Command::Cubic:
                pieces.push_back({{current, points_[k], points_[k + 1], points_[k + 2]}});
                current = points_[k + 2];
                k += 3;
                break;
            case Command::Close:
                if ((current - start).magnitude() > 1e-12)
                    pieces.push_back({{current, start}});
                subpath(pieces, true);
                pieces.clear();
                current = start;
                break;
            }
        }
        subpath(pieces, false);
        if (minX > maxX)
            return {};
        return {minX, minY, maxX - minX, maxY - minY};
    }

    std::vector<Path2D::Polyline> Path2D::flatten(const Matrix& transform, double tolerance) const
    {
        std::vector<Polyline> result;
        Point2D current;
        const auto add = [&](Point2D p) {
            auto& points = result.back().points;
            if (points.empty() || !(points.back() == p))
                points.push_back(p);
        };
        // Segment counts follow from the bound on the second derivative of a Bezier curve.
        const auto segments = [tolerance](double deviation) {
            return std::clamp(static_cast<int>(std::ceil(std::sqrt(deviation / (8 * tolerance)))), 1, 200);
        };
        std::size_t at = 0;
        bool needsStart = true;
        for (const auto command : commands_)
        {
            if (command != Command::Move && command != Command::Close && needsStart)
            {
                result.push_back({{current}, false});
                needsStart = false;
            }
            switch (command)
            {
            case Command::Move:
                current = transform.transform(points_[at++]);
                result.push_back({{current}, false});
                needsStart = false;
                break;
            case Command::Line:
                current = transform.transform(points_[at++]);
                add(current);
                break;
            case Command::Quad: {
                const Point2D a = current, b = transform.transform(points_[at]), c = transform.transform(points_[at + 1]);
                at += 2;
                const int n = segments(2 * (a - b * 2 + c).magnitude());
                for (int i = 1; i <= n; ++i)
                {
                    const double t = static_cast<double>(i) / n, s = 1 - t;
                    add(i == n ? c : a * (s * s) + b * (2 * s * t) + c * (t * t));
                }
                current = c;
                break;
            }
            case Command::Cubic: {
                const Point2D a = current, b = transform.transform(points_[at]), c = transform.transform(points_[at + 1]), d = transform.transform(points_[at + 2]);
                at += 3;
                const int n = segments(6 * std::max((a - b * 2 + c).magnitude(), (b - c * 2 + d).magnitude()));
                for (int i = 1; i <= n; ++i)
                {
                    const double t = static_cast<double>(i) / n, s = 1 - t;
                    add(i == n ? d : a * (s * s * s) + b * (3 * s * s * t) + c * (3 * s * t * t) + d * (t * t * t));
                }
                current = d;
                break;
            }
            case Command::Close:
                ++at;
                if (!result.empty())
                {
                    auto& line = result.back();
                    line.closed = true;
                    current = line.points.front();
                    if (line.points.size() > 1 && line.points.back() == line.points.front())
                        line.points.pop_back();
                }
                needsStart = true;
                break;
            }
        }
        return result;
    }

    Bounds Path2D::bounds() const
    {
        Bounds box;
        for (const auto& line : flatten({}, 0.0005)) // finer than the hundredths that sizes are compared in
        {
            if (line.points.size() < 2 && !line.closed)
                continue;
            for (const auto& p : line.points)
                box = box.united({p.getX(), p.getY(), 0, 0});
        }
        return box;
    }

    bool Path2D::contains(double x, double y, bool evenOdd) const
    {
        int winding = 0, crossings = 0;
        for (const auto& line : flatten({}, 0.05))
            for (std::size_t i = 0; i < line.points.size(); ++i)
            {
                const Point2D a = line.points[i], b = line.points[(i + 1) % line.points.size()];
                if ((a.getY() <= y) == (b.getY() <= y))
                    continue;
                if (a.getX() + (y - a.getY()) / (b.getY() - a.getY()) * (b.getX() - a.getX()) <= x)
                    continue;
                ++crossings;
                winding += b.getY() > a.getY() ? 1 : -1;
            }
        return evenOdd ? crossings % 2 != 0 : winding != 0;
    }

    bool isConvex(const std::vector<Point2D>& polygon)
    {
        const std::size_t n = polygon.size();
        if (n < 3)
            return false;
        int sign = 0, xFlips = 0, previousX = 0;
        for (std::size_t i = 0; i < n; ++i)
        {
            const Point2D a = polygon[i], b = polygon[(i + 1) % n], c = polygon[(i + 2) % n];
            const Point2D ab = b - a, bc = c - b;
            const double cross = ab.getX() * bc.getY() - ab.getY() * bc.getX();
            const int s = cross > 1e-9 ? 1 : cross < -1e-9 ? -1 : 0;
            if (s != 0 && sign != 0 && s != sign)
                return false;
            if (s != 0)
                sign = s;
            // A star that turns only one way still runs back and forth more than once.
            const int dx = ab.getX() > 0 ? 1 : ab.getX() < 0 ? -1 : 0;
            if (dx != 0 && previousX != 0 && dx != previousX)
                ++xFlips;
            if (dx != 0)
                previousX = dx;
        }
        return sign != 0 && xFlips <= 2;
    }
}
