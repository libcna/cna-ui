// SPDX-License-Identifier: MIT
#include "CNAUI/scene/canvas/Canvas.hpp"

#include <algorithm>
#include <cmath>
#include <numbers>

#include "CNAUI/detail/render/Raster.hpp"
#include "CNAUI/detail/render/SoftwareRenderer.hpp"
#include "CNAUI/detail/render/SvgPath.hpp"
#include "CNAUI/detail/text/TextLayout.hpp"
#include "CNAUI/scene/Scene.hpp"
#include "CNAUI/stage/Window.hpp"

namespace cnaui::scene::canvas
{
    using detail::Painter;
    using detail::Path2D;
    using geometry::Point2D;
    using transform::Matrix;

    Canvas::Canvas(double width, double height)
        : width_(this, "width", width,
                 [this] {
                     context_.crop();
                     geometryChanged();
                 }),
          height_(this, "height", height,
                  [this] {
                      context_.crop();
                      geometryChanged();
                  }),
          context_(*this)
    {
        setNodeOrientation(geometry::NodeOrientation::LEFT_TO_RIGHT); // as in JavaFX: a drawing is not mirrored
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

    void GraphicsContext::setMiterLimit(double limit)
    {
        if (limit > 0 && std::isfinite(limit))
            state_.line.miterLimit = limit;
    }
    void GraphicsContext::setLineDashes(std::vector<double> dashes)
    {
        bool lengths = false;
        for (const double dash : dashes)
        {
            if (!(dash >= 0) || !std::isfinite(dash))
                return;
            lengths = lengths || dash > 0;
        }
        if (!lengths)
            dashes.clear();
        else if (dashes.size() % 2 == 1)
            dashes.insert(dashes.end(), dashes.begin(), dashes.begin() + static_cast<std::ptrdiff_t>(dashes.size()));
        state_.line.dashes = std::move(dashes);
    }
    void GraphicsContext::setLineDashOffset(double offset)
    {
        if (std::isfinite(offset))
            state_.line.dashOffset = offset;
    }

    double GraphicsContext::resolution() const
    {
        const auto* scene = canvas_.getScene();
        const auto* window = scene != nullptr ? scene->getWindow() : nullptr;
        return window != nullptr ? std::max(1.0, window->getOutputScaleX()) : 1.0;
    }

    std::function<void(Painter&)> GraphicsContext::picture(const Bounds& area, const effect::Effect* effect, const std::function<void(Painter&)>& paint) const
    {
        const double scale = resolution(), reach = effect != nullptr && std::isfinite(effect->reach()) ? effect->reach() : 0;
        const Bounds needed = area.intersected(all().expanded(reach + 2));
        if (needed.isEmpty())
            return [](Painter&) {};
        const Bounds device = Matrix::scaling(scale, scale).transform(needed);
        const int left = static_cast<int>(std::floor(device.getMinX())), top = static_cast<int>(std::floor(device.getMinY()));
        detail::Raster image(left, top, static_cast<int>(std::ceil(device.getMaxX())) - left, static_cast<int>(std::ceil(device.getMaxY())) - top);
        detail::DrawList list;
        Painter painter(list, Bounds(0, 0, image.width, image.height));
        const Matrix toPixels = Matrix::scaling(scale, scale);
        painter.concat(Matrix::translation(-left, -top) * toPixels);
        paint(painter);
        detail::drawSoftware(list, image.pixels, image.width, image.height);
        if (effect != nullptr)
            image = effect->apply({toPixels, scale, area}, image);
        image = image.cropped(0, 0, static_cast<int>(std::ceil(canvas_.getWidth() * scale)), static_cast<int>(std::ceil(canvas_.getHeight() * scale)));
        if (image.empty())
            return [](Painter&) {};
        const auto texture = std::make_shared<detail::TextureSource>(image.width, image.height, std::move(image.pixels));
        const Bounds from(0, 0, texture->width(), texture->height()), to(0, 0, texture->width() / scale, texture->height() / scale);
        return [texture, from, to](Painter& p) { p.drawImage(texture, from, to); };
    }

    void GraphicsContext::record(const Bounds& content, std::function<void(Painter&)> draw)
    {
        auto placed = [draw = std::move(draw), t = state_.transform](Painter& painter) {
            painter.concat(t);
            draw(painter);
        };
        std::function<void(Painter&)> what = std::move(placed);
        if (state_.effect)
            what = picture(state_.transform.transform(content), state_.effect.get(), what);
        commands_.push_back({[what = std::move(what), alpha = state_.alpha, clips = state_.clips, blend = state_.blend](Painter& painter) {
                                 for (const auto& clip : clips)
                                     painter.clip(clip);
                                 painter.multiplyOpacity(alpha);
                                 painter.setBlendMode(blend);
                                 what(painter);
                             },
                             {all()},
                             state_.blend != effect::BlendMode::SRC_OVER});
        canvas_.requestRepaint();
    }

    void GraphicsContext::applyEffect(const std::shared_ptr<effect::Effect>& effect)
    {
        if (!effect || all().isEmpty())
            return;
        auto image = picture(all(), effect.get(), [this](Painter& painter) { replay(painter); });
        bitmap_.reset();
        commands_.clear();
        commands_.push_back({std::move(image), {all()}});
        canvas_.requestRepaint();
    }

    std::shared_ptr<image::PixelWriter> GraphicsContext::getPixelWriter()
    {
        const auto target = [this]() -> std::shared_ptr<detail::TextureSource> {
            const int width = std::max(1, static_cast<int>(std::ceil(canvas_.getWidth()))), height = std::max(1, static_cast<int>(std::ceil(canvas_.getHeight())));
            const Bounds place(0, 0, width, height);
            const bool current = bitmap_ && commands_.size() == 1 && commands_.front().visible == std::vector{place} && bitmap_->width() == width && bitmap_->height() == height;
            if (!current)
            {
                std::vector<detail::Pixel> pixels(static_cast<std::size_t>(width) * static_cast<std::size_t>(height));
                detail::DrawList list;
                Painter painter(list, place);
                replay(painter);
                detail::drawSoftware(list, pixels, width, height);
                bitmap_ = std::make_shared<detail::TextureSource>(width, height, std::move(pixels));
                commands_.clear();
                commands_.push_back({[bitmap = bitmap_, place](Painter& p) { p.drawImage(bitmap, place, place); }, {place}});
            }
            canvas_.requestRepaint();
            return bitmap_;
        };
        return std::make_shared<image::PixelWriter>(target, nullptr);
    }

    void Canvas::paint(Painter& painter) const
    {
        const bool blends = std::ranges::any_of(context_.commands_, [](const auto& command) { return command.blends; });
        if (blends)
            painter.drawLayer({getLayoutBounds(), nullptr, 0, {}}, [this](Painter& p) { context_.replay(p); });
        else
            context_.replay(painter);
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

    void GraphicsContext::crop()
    {
        const Bounds area = all();
        for (auto& command : commands_)
        {
            std::vector<Bounds> rest;
            for (const auto& v : command.visible)
                if (const Bounds cut = v.intersected(area); !cut.isEmpty() && cut.getWidth() > 0 && cut.getHeight() > 0)
                    rest.push_back(cut);
            command.visible = std::move(rest);
        }
        std::erase_if(commands_, [](const Command& command) { return command.visible.empty(); });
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
        if (state_.clips.empty() && state_.alpha >= 1 && !state_.effect && state_.blend == effect::BlendMode::SRC_OVER && color != nullptr && color->getOpacity() >= 1 && state_.transform.isAxisAligned() && state_.transform.transform(box).contains(all()))
            commands_.clear();
        record(box, [box, fill = state_.fill](Painter& p) { p.fillRect(box, fill); });
    }

    void GraphicsContext::fillPath(const Path2D& path)
    {
        record(path.bounds(), [path, fill = state_.fill, rule = state_.fillRule](Painter& p) { p.fill(path, fill, rule); });
    }
    void GraphicsContext::strokePath(const Path2D& path)
    {
        const auto& line = state_.line;
        const double reach = line.width * (line.join == shape::StrokeLineJoin::MITER ? std::max(1.0, line.miterLimit) : 1.0);
        record(path.bounds().expanded(reach), [path, stroke = state_.stroke, line, box = path.bounds()](Painter& p) { p.stroke(path, line, stroke, box); });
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

    namespace
    {
        std::vector<double> firstOf(std::span<const double> values, int count) { return {values.begin(), values.begin() + std::clamp(count, 0, static_cast<int>(values.size()))}; }
    }
    void GraphicsContext::fillPolygon(std::span<const double> x, std::span<const double> y, int count) { fillPolygon(firstOf(x, count), firstOf(y, count)); }
    void GraphicsContext::strokePolygon(std::span<const double> x, std::span<const double> y, int count) { strokePolygon(firstOf(x, count), firstOf(y, count)); }
    void GraphicsContext::strokePolyline(std::span<const double> x, std::span<const double> y, int count) { strokePolyline(firstOf(x, count), firstOf(y, count)); }

    void GraphicsContext::fillText(const std::string& text, double x, double y) { drawText(text, x, y, 0, false); }
    void GraphicsContext::fillText(const std::string& text, double x, double y, double maxWidth) { drawText(text, x, y, maxWidth, false); }
    void GraphicsContext::strokeText(const std::string& text, double x, double y) { drawText(text, x, y, 0, true); }
    void GraphicsContext::strokeText(const std::string& text, double x, double y, double maxWidth) { drawText(text, x, y, maxWidth, true); }
    void GraphicsContext::drawText(const std::string& text, double x, double y, double maxWidth, bool stroked)
    {
        const auto layout = std::make_shared<detail::TextLayout>(text, state_.font);
        const double squeeze = maxWidth > 0 && layout->width() > maxWidth ? maxWidth / layout->width() : 1;
        const double left = state_.textAlign == text::TextAlignment::CENTER ? -layout->width() / 2 : state_.textAlign == text::TextAlignment::RIGHT ? -layout->width() : 0;
        const double top = state_.textBaseline == geometry::VPos::TOP      ? 0
                           : state_.textBaseline == geometry::VPos::CENTER ? -layout->height() / 2
                           : state_.textBaseline == geometry::VPos::BOTTOM ? -layout->height()
                                                                           : -layout->baseline();
        const Bounds box(left, top, layout->width(), layout->height());
        const Matrix place = Matrix::translation(x, y) * Matrix::scaling(squeeze, 1);
        if (stroked)
        {
            Path2D letters;
            letters.append(layout->outline(-1, left, top), place);
            return strokePath(letters);
        }
        record(place.transform(box.expanded(layout->height() / 2)), [layout, left, top, place, fill = state_.fill](Painter& p) {
            p.concat(place);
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
            record(Bounds(dx, dy, dw, dh), [image, smooth = state_.smoothing, from = Bounds(sx, sy, sw, sh), to = Bounds(dx, dy, dw, dh)](Painter& p) { p.drawImage(image->texture(), from, to, smooth); });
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
        const double angle = startAngle * std::numbers::pi / 180;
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
        if (radius <= 0 || half < 1e-6 || half > std::numbers::pi / 2 - 1e-6)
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
