// SPDX-License-Identifier: MIT
#include "CNAUI/detail/render/Path2D.hpp"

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
