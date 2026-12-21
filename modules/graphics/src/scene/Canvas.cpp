// SPDX-License-Identifier: MIT
#include "CNAUI/scene/canvas/Canvas.hpp"

#include <algorithm>
#include <cmath>

#include "CNAUI/detail/render/SvgPath.hpp"
#include "CNAUI/detail/text/TextLayout.hpp"

namespace cnaui::scene::canvas
{
    using detail::Painter;
    using detail::Path2D;
    using geometry::Point2D;
    using transform::Affine;

    Canvas::Canvas(double width, double height)
        : width_(this, "width", width, [this] { geometryChanged(); }), height_(this, "height", height, [this] { geometryChanged(); }), context_(*this)
    {
    }

    GraphicsContext::Bounds GraphicsContext::all() const { return {0, 0, canvas_.getWidth(), canvas_.getHeight()}; }

    void GraphicsContext::save() { saved_.push_back(state_); }
    void GraphicsContext::restore()
    {
        if (saved_.empty())
            return;
        state_ = std::move(saved_.back());
        saved_.pop_back();
    }
    void GraphicsContext::setLineWidth(double width)
    {
        if (width > 0 && std::isfinite(width))
            state_.line.width = width;
    }

    void GraphicsContext::record(std::function<void(Painter&)> draw)
    {
        commands_.push_back({[draw = std::move(draw), t = state_.transform, alpha = state_.alpha, clips = state_.clips](Painter& painter) {
                                 for (const auto& clip : clips)
                                     painter.clip(clip);
                                 painter.multiplyOpacity(alpha);
                                 painter.concat(t);
                                 draw(painter);
                             },
                             {all()}});
        canvas_.requestRepaint();
    }

    void GraphicsContext::replay(Painter& painter) const
    {
        for (const auto& command : commands_)
            for (const auto& area : command.visible)
            {
                const Painter::Scope scope(painter);
                painter.clip(area);
                command.draw(painter);
            }
    }

    void GraphicsContext::hide(const Bounds& hole)
    {
        for (auto& command : commands_)
        {
            std::vector<Bounds> rest;
            for (const auto& v : command.visible)
            {
                const Bounds cut = v.intersected(hole);
                if (cut.isEmpty() || cut.getWidth() <= 0 || cut.getHeight() <= 0)
                {
                    rest.push_back(v);
                    continue;
                }
                const auto keep = [&](double x0, double y0, double x1, double y1) {
                    if (x1 - x0 > 1e-9 && y1 - y0 > 1e-9)
                        rest.push_back(Bounds::ofCorners(x0, y0, x1, y1));
                };
                keep(v.getMinX(), v.getMinY(), v.getMaxX(), cut.getMinY());
                keep(v.getMinX(), cut.getMinY(), cut.getMinX(), cut.getMaxY());
                keep(cut.getMaxX(), cut.getMinY(), v.getMaxX(), cut.getMaxY());
                keep(v.getMinX(), cut.getMaxY(), v.getMaxX(), v.getMaxY());
            }
            command.visible = std::move(rest);
        }
        std::erase_if(commands_, [](const Command& c) { return c.visible.empty(); });
        canvas_.requestRepaint();
    }

    void GraphicsContext::clearRect(double x, double y, double w, double h)
    {
        if (w > 0 && h > 0)
            hide(state_.transform.transform(Bounds(x, y, w, h)));
    }

    void GraphicsContext::fillRect(double x, double y, double w, double h)
    {
        const Bounds box(x, y, w, h);
        const auto* color = state_.fill.asColor();
        if (state_.clips.empty() && state_.alpha >= 1 && color != nullptr && color->getOpacity() >= 1 && state_.transform.isAxisAligned() && state_.transform.transform(box).contains(all()))
            commands_.clear();
        record([box, fill = state_.fill](Painter& p) { p.fillRect(box, fill); });
    }

    void GraphicsContext::fillPath(const Path2D& path)
    {
        record([path, fill = state_.fill, rule = state_.fillRule](Painter& p) { p.fill(path, fill, rule); });
    }
    void GraphicsContext::strokePath(const Path2D& path)
    {
        record([path, stroke = state_.stroke, line = state_.line, box = path.bounds()](Painter& p) { p.stroke(path, line, stroke, box); });
    }

    namespace
    {
        Path2D oval(double x, double y, double w, double h)
        {
            Path2D p;
            p.addEllipse(x + w / 2, y + h / 2, w / 2, h / 2);
            return p;
        }
        Path2D arcPath(double x, double y, double w, double h, double start, double extent, shape::ArcType closure)
        {
            Path2D p;
            p.addArc(x + w / 2, y + h / 2, w / 2, h / 2, start, extent);
            if (closure == shape::ArcType::ROUND)
                p.lineTo(x + w / 2, y + h / 2);
            if (closure != shape::ArcType::OPEN)
                p.close();
            return p;
        }
        Path2D points(const std::vector<double>& x, const std::vector<double>& y, bool closed)
        {
            Path2D p;
            for (std::size_t i = 0; i < std::min(x.size(), y.size()); ++i)
                i == 0 ? p.moveTo(x[i], y[i]) : p.lineTo(x[i], y[i]);
            if (closed && !p.empty())
                p.close();
            return p;
        }
        Path2D roundRect(double x, double y, double w, double h, double aw, double ah)
        {
            Path2D p;
            p.addRoundRect({x, y, w, h}, std::min(aw, w) / 2, std::min(ah, h) / 2);
            return p;
        }
    }

    void GraphicsContext::strokeRect(double x, double y, double w, double h)
    {
        Path2D p;
        p.addRect({x, y, w, h});
        strokePath(p);
    }
    void GraphicsContext::fillRoundRect(double x, double y, double w, double h, double aw, double ah) { fillPath(roundRect(x, y, w, h, aw, ah)); }
    void GraphicsContext::strokeRoundRect(double x, double y, double w, double h, double aw, double ah) { strokePath(roundRect(x, y, w, h, aw, ah)); }
    void GraphicsContext::fillOval(double x, double y, double w, double h) { fillPath(oval(x, y, w, h)); }
    void GraphicsContext::strokeOval(double x, double y, double w, double h) { strokePath(oval(x, y, w, h)); }
    void GraphicsContext::fillArc(double x, double y, double w, double h, double start, double extent, shape::ArcType closure) { fillPath(arcPath(x, y, w, h, start, extent, closure)); }
    void GraphicsContext::strokeArc(double x, double y, double w, double h, double start, double extent, shape::ArcType closure) { strokePath(arcPath(x, y, w, h, start, extent, closure)); }
    void GraphicsContext::strokeLine(double x1, double y1, double x2, double y2) { strokePath(points({x1, x2}, {y1, y2}, false)); }
    void GraphicsContext::fillPolygon(const std::vector<double>& x, const std::vector<double>& y) { fillPath(points(x, y, true)); }
    void GraphicsContext::strokePolygon(const std::vector<double>& x, const std::vector<double>& y) { strokePath(points(x, y, true)); }
    void GraphicsContext::strokePolyline(const std::vector<double>& x, const std::vector<double>& y) { strokePath(points(x, y, false)); }

    void GraphicsContext::fillText(const std::string& text, double x, double y) { fillText(text, x, y, 0); }
    void GraphicsContext::fillText(const std::string& text, double x, double y, double maxWidth)
    {
        const auto layout = std::make_shared<detail::TextLayout>(text, state_.font);
        const double squeeze = maxWidth > 0 && layout->width() > maxWidth ? maxWidth / layout->width() : 1;
        const double left = state_.textAlign == text::TextAlignment::CENTER ? -layout->width() / 2 : state_.textAlign == text::TextAlignment::RIGHT ? -layout->width() : 0;
        const double top = state_.textBaseline == geometry::VPos::TOP      ? 0
                           : state_.textBaseline == geometry::VPos::CENTER ? -layout->height() / 2
                           : state_.textBaseline == geometry::VPos::BOTTOM ? -layout->height()
                                                                           : -layout->baseline();
        record([layout, x, y, left, top, squeeze, fill = state_.fill](Painter& p) {
            p.concat(Affine::translation(x, y) * Affine::scaling(squeeze, 1));
            layout->paint(p, left, top, fill);
        });
    }

    void GraphicsContext::drawImage(const std::shared_ptr<image::Image>& image, double x, double y)
    {
        if (image)
            drawImage(image, x, y, image->getWidth(), image->getHeight());
    }
    void GraphicsContext::drawImage(const std::shared_ptr<image::Image>& image, double x, double y, double w, double h)
    {
        if (image)
            drawImage(image, 0, 0, image->getWidth(), image->getHeight(), x, y, w, h);
    }
    void GraphicsContext::drawImage(const std::shared_ptr<image::Image>& image, double sx, double sy, double sw, double sh, double dx, double dy, double dw, double dh)
    {
        if (image && !image->isError())
            record([image, from = Bounds(sx, sy, sw, sh), to = Bounds(dx, dy, dw, dh)](Painter& p) { p.drawImage(image->texture(), from, to); });
    }

    // ---- The current path ---------------------------------------------------------------------

    void GraphicsContext::moveTo(double x, double y)
    {
        const Point2D p = state_.transform.transform(Point2D(x, y));
        path_.moveTo(p.getX(), p.getY());
    }
    void GraphicsContext::lineTo(double x, double y)
    {
        const Point2D p = state_.transform.transform(Point2D(x, y));
        path_.empty() ? path_.moveTo(p.getX(), p.getY()) : path_.lineTo(p.getX(), p.getY());
    }
    void GraphicsContext::quadraticCurveTo(double cx, double cy, double x, double y)
    {
        const auto& t = state_.transform;
        const Point2D c = t.transform(Point2D(cx, cy)), p = t.transform(Point2D(x, y));
        path_.quadTo(c.getX(), c.getY(), p.getX(), p.getY());
    }
    void GraphicsContext::bezierCurveTo(double c1x, double c1y, double c2x, double c2y, double x, double y)
    {
        const auto& t = state_.transform;
        const Point2D c1 = t.transform(Point2D(c1x, c1y)), c2 = t.transform(Point2D(c2x, c2y)), p = t.transform(Point2D(x, y));
        path_.cubicTo(c1.getX(), c1.getY(), c2.getX(), c2.getY(), p.getX(), p.getY());
    }
    void GraphicsContext::arc(double centerX, double centerY, double radiusX, double radiusY, double startAngle, double length)
    {
        Path2D p;
        p.addArc(centerX, centerY, radiusX, radiusY, startAngle, length);
        const double angle = startAngle * M_PI / 180;
        lineTo(centerX + radiusX * std::cos(angle), centerY - radiusY * std::sin(angle));
        // The arc goes on from there, so the figure stays one piece.
        for (const auto& line : p.flatten(state_.transform))
            for (const auto& point : line.points)
                path_.lineTo(point.getX(), point.getY());
    }
    void GraphicsContext::arcTo(double x1, double y1, double x2, double y2, double radius)
    {
        const Point2D corner(x1, y1);
        if (path_.empty() || state_.transform.determinant() == 0)
        {
            lineTo(x1, y1);
            return;
        }
        const Point2D from = state_.transform.createInverse().transform(path_.currentPoint());
        const Point2D a = (from - corner).normalize(), b = (Point2D(x2, y2) - corner).normalize();
        const double cosine = std::clamp(a.getX() * b.getX() + a.getY() * b.getY(), -1.0, 1.0), half = std::acos(cosine) / 2;
        if (radius <= 0 || half < 1e-6 || half > M_PI / 2 - 1e-6)
        {
            lineTo(x1, y1);
            return;
        }
        const double along = radius / std::tan(half);
        const Point2D start = corner + a * along, end = corner + b * along;
        lineTo(start.getX(), start.getY());
        Path2D p;
        p.moveTo(start.getX(), start.getY());
        p.arcTo(radius, radius, 0, false, a.getX() * b.getY() - a.getY() * b.getX() < 0, end.getX(), end.getY());
        for (const auto& line : p.flatten(state_.transform))
            for (const auto& point : line.points)
                path_.lineTo(point.getX(), point.getY());
    }
    void GraphicsContext::rect(double x, double y, double w, double h)
    {
        Path2D p;
        p.addRect({x, y, w, h});
        path_.append(p, state_.transform);
    }
    void GraphicsContext::appendSVGPath(const std::string& data) { path_.append(detail::parseSvgPath(data), state_.transform); }

    Path2D GraphicsContext::localPath() const
    {
        Path2D p;
        if (state_.transform.determinant() != 0)
            p.append(path_, state_.transform.createInverse());
        return p;
    }
    void GraphicsContext::fill() { fillPath(localPath()); }
    void GraphicsContext::stroke() { strokePath(localPath()); }
    void GraphicsContext::clip()
    {
        if (!path_.empty())
            state_.clips.push_back(path_);
    }
}
