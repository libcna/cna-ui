// SPDX-License-Identifier: MIT
#include <algorithm>
#include <cmath>
#include <numbers>

#include "../render/PathArea.hpp"
#include "../render/PathRasterizer.hpp"
#include "CNAUI/detail/EnumNames.hpp"
#include "CNAUI/detail/JavaFormat.hpp"
#include "CNAUI/detail/render/SvgPath.hpp"
#include "CNAUI/scene/shape/Arc.hpp"
#include "CNAUI/scene/shape/Circle.hpp"
#include "CNAUI/scene/shape/CubicCurve.hpp"
#include "CNAUI/scene/shape/Ellipse.hpp"
#include "CNAUI/scene/shape/Line.hpp"
#include "CNAUI/scene/shape/Path.hpp"
#include "CNAUI/scene/shape/Polygon.hpp"
#include "CNAUI/scene/shape/Polyline.hpp"
#include "CNAUI/scene/shape/QuadCurve.hpp"
#include "CNAUI/scene/shape/Rectangle.hpp"
#include "CNAUI/scene/shape/SVGPath.hpp"
#include "CNAUI/scene/text/Text.hpp"

namespace cnaui::scene::shape
{
    using detail::Path2D;

    namespace
    {
        std::optional<std::pair<std::vector<double>, css::StyleOrigin>> readDashes(const css::StyleLookup& styles, const std::vector<double>&)
        {
            static const css::NameId name = css::nameId("-fx-stroke-dash-array");
            const auto found = styles.find(name, false);
            if (!found)
                return std::nullopt;
            std::vector<double> dashes;
            for (const auto* part : found->value.parts())
                if (const auto size = css::toSize(*part, styles.units()))
                    dashes.push_back(*size);
            return std::pair(dashes, found->origin);
        }
    }

    Shape::Shape(paint::Paint fill, paint::Paint stroke)
        : fill_(this, this, "fill", "-fx-fill", std::move(fill), [this] { requestRepaint(); }), stroke_(this, this, "stroke", "-fx-stroke", std::move(stroke), [this] { geometryChanged(); }),
          strokeWidth_(this, this, "strokeWidth", "-fx-stroke-width", 1.0, [this] { geometryChanged(); }),
          strokeType_(this, this, "strokeType", "-fx-stroke-type", StrokeType::CENTERED, [this] { geometryChanged(); }),
          strokeLineCap_(this, this, "strokeLineCap", "-fx-stroke-line-cap", StrokeLineCap::SQUARE, [this] { geometryChanged(); }),
          strokeLineJoin_(this, this, "strokeLineJoin", "-fx-stroke-line-join", StrokeLineJoin::MITER, [this] { geometryChanged(); }),
          strokeMiterLimit_(this, this, "strokeMiterLimit", "-fx-stroke-miter-limit", 10.0, [this] { geometryChanged(); }),
          strokeDashOffset_(this, this, "strokeDashOffset", "-fx-stroke-dash-offset", 0.0, [this] { requestRepaint(); }),
          cssDashes_(this, this, "strokeDashArray", "-fx-stroke-dash-array", std::vector<double>(), css::StyleableProperty<std::vector<double>>::Reader(readDashes), [this] { requestRepaint(); }),
          smooth_(this, this, "smooth", "-fx-smooth", true)
    {
        strokeDashArray_.subscribe([this] { requestRepaint(); });
    }

    const Path2D& Shape::path() const
    {
        if (!path_)
            path_ = outline();
        return *path_;
    }

    void Shape::shapeChanged()
    {
        path_.reset();
        geometryChanged();
    }

    detail::StrokeStyle Shape::strokeStyle() const
    {
        detail::StrokeStyle style;
        style.width = getStrokeWidth();
        style.type = getStrokeType();
        style.cap = getStrokeLineCap();
        style.join = getStrokeLineJoin();
        style.miterLimit = getStrokeMiterLimit();
        style.dashes = strokeDashArray_.isEmpty() ? cssDashes_.get() : strokeDashArray_.asVector();
        style.dashOffset = getStrokeDashOffset();
        return style;
    }

    double Shape::strokeReach() const
    {
        return !hasStroke() || getStrokeType() == StrokeType::INSIDE ? 0 : getStrokeType() == StrokeType::OUTSIDE ? getStrokeWidth() : getStrokeWidth() / 2;
    }

    // The numbers of these rules are those that JavaFX 21 gives; see tests/unit/ShapeTests.cpp.
    Node::Bounds Shape::transformedBounds(const transform::Matrix& matrix) const
    {
        const bool round = dynamic_cast<const Circle*>(this) != nullptr || dynamic_cast<const Ellipse*>(this) != nullptr;
        const bool upright = matrix.getMxy() == 0 && matrix.getMyx() == 0;
        // A text and a rectangle with square corners are their boxes turned (TurnedOutlineLab, CoordinateTests), the latter's
        // with its stroke and nothing more.
        if (upright || !matrix.is2D() || getEffect() || getClip() || dynamic_cast<const text::Text*>(this) != nullptr || path().empty() || path().isRect() ||
            getLayoutBounds().isEmpty())
            return Node::transformedBounds(matrix);
        if (!round)
        {
            // As measured in JavaFX 21 (tools/javafx-probes/TurnedOutlineLab): turned or sheared, the outline itself is
            // turned, not the box around it; a stroke, lines' too, is turned with it and reaches half a unit farther there.
            Path2D turned;
            turned.append(path(), matrix);
            Bounds bounds = turned.bounds();
            if (strokeReach() > 0)
            {
                const auto style = strokeStyle();
                const double width = style.type == StrokeType::OUTSIDE ? style.width * 2 : style.width;
                bounds = bounds.united(path().strokeBounds(width, style.cap, style.join, style.miterLimit, matrix)).expanded(0.5);
            }
            return bounds;
        }
        // The figure with its outline is an ellipse again, which is flattened where it will stand.
        const Bounds box = getLayoutBounds();
        if (box.isEmpty())
            return box;
        Path2D whole;
        whole.addEllipse(box.getCenterX(), box.getCenterY(), box.getWidth() / 2, box.getHeight() / 2);
        Bounds bounds;
        for (const auto& line : whole.flatten(matrix, 0.0005))
            for (const auto& point : line.points)
                bounds = bounds.united({point.getX(), point.getY(), 0, 0});
        return bounds;
    }

    Node::Bounds Shape::computeLayoutBounds() const
    {
        const Bounds box = path().bounds();
        const double reach = strokeReach();
        // A line has no inside: without a stroke it draws nothing and has no bounds, as in JavaFX 21 (TurnedOutlineLab).
        if (!hasStroke() && dynamic_cast<const Line*>(this) != nullptr)
            return {};
        if (reach <= 0)
            return box;
        if (const auto* line = dynamic_cast<const Line*>(this))
        {
            // Along itself a line reaches as far as its caps, across itself half its width. A line that is not
            // upright or level gets the same room on all sides, and a square cap the room of its corner.
            const double x1 = std::min(line->getStartX(), line->getEndX()), x2 = std::max(line->getStartX(), line->getEndX());
            const double y1 = std::min(line->getStartY(), line->getEndY()), y2 = std::max(line->getStartY(), line->getEndY());
            const double half = getStrokeWidth() / 2, ends = getStrokeLineCap() == StrokeLineCap::BUTT ? 0 : half;
            // A line of no length counts as slanted, as in JavaFX 21 (tools/javafx-probes/ShapeBoundsLab2).
            const bool point = x1 == x2 && y1 == y2;
            if (y1 == y2 && !point)
                return {x1 - ends, y1 - half, x2 - x1 + 2 * ends, 2 * half};
            if (x1 == x2 && !point)
                return {x1 - half, y1 - ends, 2 * half, y2 - y1 + 2 * ends};
            const double room = getStrokeLineCap() == StrokeLineCap::SQUARE ? half * std::numbers::sqrt2 : half;
            return {x1 - room, y1 - room, x2 - x1 + 2 * room, y2 - y1 + 2 * room};
        }
        if (box.isEmpty())
            return box;
        if (path().isRect() || dynamic_cast<const Rectangle*>(this) != nullptr || dynamic_cast<const Circle*>(this) != nullptr || dynamic_cast<const Ellipse*>(this) != nullptr)
            return box.expanded(reach);
        // Another outline: as far as its stroke really reaches with its caps and corners, and half a unit more, worked
        // out from the curves (tools/javafx-probes/ShapeBoundsLab2: arcs with a stroke within float precision).
        const auto style = strokeStyle();
        const double width = style.type == StrokeType::OUTSIDE ? style.width * 2 : style.width;
        return box.united(path().strokeBounds(width, style.cap, style.join, style.miterLimit)).expanded(0.5);
    }

    struct Shape::Combination
    {
        /// What the shape covers, in the coordinates of its parent.
        static detail::Area area(const Shape& shape)
        {
            constexpr double tolerance = 0.02;
            const auto lines = shape.path().flatten(transform::Matrix(), tolerance);
            const detail::Area figure{lines, shape.fillRule() == FillRule::EVEN_ODD};
            detail::Area result = shape.getFill().isNull() ? detail::Area() : figure;
            if (!shape.getStroke().isNull() && shape.getStrokeWidth() > 0)
            {
                auto style = shape.strokeStyle();
                if (style.type != StrokeType::CENTERED)
                    style.width *= 2;
                detail::Area border{detail::strokeOutline(lines, style)};
                if (style.type != StrokeType::CENTERED)
                    border = detail::combine(border, figure, style.type == StrokeType::INSIDE ? detail::AreaOperation::Intersection : detail::AreaOperation::Difference);
                result = detail::combine(result, border, detail::AreaOperation::Union);
            }
            for (auto& line : result.lines)
                for (auto& p : line.points)
                    p = shape.localToParent(p);
            return result;
        }
        static std::shared_ptr<Path> path(const Shape& a, const Shape& b, detail::AreaOperation operation)
        {
            std::vector<PathElementPtr> elements;
            for (const auto& line : detail::combine(area(a), area(b), operation).lines)
            {
                elements.push_back(std::make_shared<MoveTo>(line.points.front().getX(), line.points.front().getY()));
                for (std::size_t i = 1; i < line.points.size(); ++i)
                    elements.push_back(std::make_shared<LineTo>(line.points[i].getX(), line.points[i].getY()));
                elements.push_back(std::make_shared<ClosePath>());
            }
            auto result = std::make_shared<Path>(std::move(elements));
            result->setFill(paint::Color::BLACK);
            result->setStroke(nullptr);
            return result;
        }
    };
    std::shared_ptr<Path> Shape::intersect(const Shape& a, const Shape& b) { return Combination::path(a, b, detail::AreaOperation::Intersection); }
    std::shared_ptr<Path> Shape::union_(const Shape& a, const Shape& b) { return Combination::path(a, b, detail::AreaOperation::Union); }
    std::shared_ptr<Path> Shape::subtract(const Shape& a, const Shape& b) { return Combination::path(a, b, detail::AreaOperation::Difference); }

    bool Shape::clipsSimply() const
    {
        const auto* color = getFill().asColor();
        if (color == nullptr || color->getOpacity() < 1 || hasStroke())
            return false;
        const auto lines = path().flatten(transform::Matrix());
        if (lines.size() != 1)
            return false;
        // Convex: all turns go the same way, and once around.
        const auto& points = lines.front().points;
        double turned = 0, sign = 0;
        std::vector<Point2D> edges;
        for (std::size_t i = 0; i < points.size(); ++i)
            if (const Point2D edge = points[(i + 1) % points.size()] - points[i]; std::hypot(edge.getX(), edge.getY()) > 1e-6)
                edges.push_back(edge);
        for (std::size_t i = 0; i < edges.size(); ++i)
        {
            const Point2D a = edges[i], b = edges[(i + 1) % edges.size()];
            const double angle = std::atan2(a.getX() * b.getY() - a.getY() * b.getX(), a.getX() * b.getX() + a.getY() * b.getY());
            if (std::abs(angle) < 1e-6)
                continue;
            if (sign * angle < 0)
                return false;
            sign = angle;
            turned += angle;
        }
        return edges.size() >= 3 && std::abs(turned) < 6.5;
    }

    bool Shape::contains(double x, double y) const
    {
        if (!getBoundsInLocal().contains(x, y))
            return false;
        if (isPickOnBounds() || (getFill().isVisible() && path().contains(x, y, fillRule() == FillRule::EVEN_ODD)))
            return true;
        if (!hasStroke())
            return false;
        const Point2D p(x, y);
        const double reach = strokeReach(), inside = getStrokeType() == StrokeType::OUTSIDE ? 0 : getStrokeType() == StrokeType::INSIDE ? getStrokeWidth() : reach;
        const double limit = path().contains(x, y) ? inside : reach;
        for (const auto& line : path().flatten(transform::Matrix()))
        {
            const std::size_t n = line.points.size();
            for (std::size_t i = 0; i + (line.closed ? 0 : 1) < n; ++i)
            {
                const Point2D a = line.points[i], d = line.points[(i + 1) % n] - a, v = p - a;
                const double length2 = d.getX() * d.getX() + d.getY() * d.getY();
                const double t = length2 > 0 ? std::clamp((v.getX() * d.getX() + v.getY() * d.getY()) / length2, 0.0, 1.0) : 0;
                if (p.distance(a + d * t) <= limit)
                    return true;
            }
        }
        return false;
    }

    void Shape::paint(detail::Painter& painter) const
    {
        const Bounds area = path().bounds();
        if (getFill().isVisible())
            painter.fill(path(), getFill(), fillRule(), &area);
        if (hasStroke())
            painter.stroke(path(), strokeStyle(), getStroke(), area);
    }

    // ---- Figures ------------------------------------------------------------------------------

    Path2D Rectangle::outline() const
    {
        Path2D p;
        const Bounds box(getX(), getY(), getWidth(), getHeight());
        if (getWidth() < 0 || getHeight() < 0)
            return p;
        const double rx = std::min(getArcWidth() / 2, getWidth() / 2), ry = std::min(getArcHeight() / 2, getHeight() / 2);
        if (rx > 0 && ry > 0)
            p.addRoundRect(box, rx, ry);
        else
            p.addRect(box);
        return p;
    }

    void Rectangle::paint(detail::Painter& painter) const
    {
        const auto style = strokeStyle();
        const double rx = getArcWidth() / 2, ry = getArcHeight() / 2;
        const bool round = rx > 0 && ry > 0;
        const Bounds box(getX(), getY(), getWidth(), getHeight());
        if (box.isEmpty() || !style.dashes.empty() || (!round && style.join != StrokeLineJoin::MITER))
        {
            Shape::paint(painter);
            return;
        }
        detail::Corners corners;
        if (round)
        {
            corners.rx.fill(rx);
            corners.ry.fill(ry);
            corners = corners.fitted(box.getWidth(), box.getHeight());
        }
        if (getFill().isVisible())
            painter.fillRoundRect(box, corners, getFill());
        if (hasStroke())
        {
            const double reach = strokeReach();
            painter.fillFrame(box.expanded(reach), round ? corners.grown(reach, reach, reach, reach) : corners, geometry::Insets(style.width), getStroke());
        }
    }

    Path2D Circle::outline() const
    {
        Path2D p;
        if (getRadius() >= 0)
            p.addEllipse(getCenterX(), getCenterY(), getRadius(), getRadius());
        return p;
    }
    Path2D Ellipse::outline() const
    {
        Path2D p;
        if (getRadiusX() >= 0 && getRadiusY() >= 0)
            p.addEllipse(getCenterX(), getCenterY(), getRadiusX(), getRadiusY());
        return p;
    }
    Path2D Line::outline() const
    {
        Path2D p;
        p.moveTo(getStartX(), getStartY());
        p.lineTo(getEndX(), getEndY());
        return p;
    }
    Path2D Arc::outline() const
    {
        Path2D p;
        p.addArc(getCenterX(), getCenterY(), getRadiusX(), getRadiusY(), getStartAngle(), getLength());
        if (getType() == ArcType::ROUND)
            p.lineTo(getCenterX(), getCenterY());
        if (getType() != ArcType::OPEN)
            p.close();
        return p;
    }
    Path2D QuadCurve::outline() const
    {
        Path2D p;
        p.moveTo(getStartX(), getStartY());
        p.quadTo(getControlX(), getControlY(), getEndX(), getEndY());
        return p;
    }
    Path2D CubicCurve::outline() const
    {
        Path2D p;
        p.moveTo(getStartX(), getStartY());
        p.cubicTo(getControlX1(), getControlY1(), getControlX2(), getControlY2(), getEndX(), getEndY());
        return p;
    }
    Path2D SVGPath::outline() const { return detail::parseSvgPath(getContent()); }

    namespace
    {
        Path2D connected(const collections::ObservableList<double>& points, bool closed)
        {
            Path2D p;
            for (int i = 0; i + 1 < points.size(); i += 2)
                i == 0 ? p.moveTo(points.get(0), points.get(1)) : p.lineTo(points.get(i), points.get(i + 1));
            if (closed && !p.empty())
                p.close();
            return p;
        }
    }
    Path2D Polygon::outline() const { return connected(points_, true); }
    Path2D Polyline::outline() const { return connected(points_, false); }

    // ---- Path ---------------------------------------------------------------------------------

    void MoveTo::addTo(Path2D& path) const
    {
        const auto p = point(path, getX(), getY());
        path.moveTo(p.getX(), p.getY());
    }
    void LineTo::addTo(Path2D& path) const
    {
        const auto p = point(path, getX(), getY());
        path.lineTo(p.getX(), p.getY());
    }
    void HLineTo::addTo(Path2D& path) const { path.lineTo(point(path, getX(), 0).getX(), path.currentPoint().getY()); }
    void VLineTo::addTo(Path2D& path) const { path.lineTo(path.currentPoint().getX(), point(path, 0, getY()).getY()); }
    void QuadCurveTo::addTo(Path2D& path) const
    {
        const auto c = point(path, getControlX(), getControlY()), p = point(path, getX(), getY());
        path.quadTo(c.getX(), c.getY(), p.getX(), p.getY());
    }
    void CubicCurveTo::addTo(Path2D& path) const
    {
        const auto c1 = point(path, getControlX1(), getControlY1()), c2 = point(path, getControlX2(), getControlY2()), p = point(path, getX(), getY());
        path.cubicTo(c1.getX(), c1.getY(), c2.getX(), c2.getY(), p.getX(), p.getY());
    }
    void ArcTo::addTo(Path2D& path) const
    {
        const auto p = point(path, getX(), getY());
        path.arcTo(getRadiusX(), getRadiusY(), getXAxisRotation(), isLargeArcFlag(), isSweepFlag(), p.getX(), p.getY());
    }

    Path::Path() : Shape({}, paint::Color::BLACK), fillRule_(this, this, "fillRule", "-fx-fill-rule", shape::FillRule::NON_ZERO, [this] { requestRepaint(); })
    {
        elements_.subscribe([this] {
            listeners_.clear();
            for (const auto& element : elements_)
                listeners_.emplace_back(element->subscribe([this] { shapeChanged(); }));
            shapeChanged();
        });
    }

    Path2D Path::outline() const
    {
        Path2D p;
        for (const auto& element : elements_)
            element->addTo(p);
        return p;
    }

    // ---- How JavaFX 21 writes shapes (tools/javafx-probes/ShapeToStringLab) --------------------------------------------

    namespace
    {
        std::string number(double value) { return cnaui::detail::javaText(value); }
        std::string pair(const char* x, double vx, const char* y, double vy) { return std::string(x) + "=" + number(vx) + ", " + y + "=" + number(vy); }
    }

    std::string MoveTo::toString() const { return "MoveTo[" + pair("x", getX(), "y", getY()) + "]"; }
    std::string LineTo::toString() const { return "LineTo[" + pair("x", getX(), "y", getY()) + "]"; }
    std::string HLineTo::toString() const { return "HLineTo[x=" + number(getX()) + "]"; }
    std::string VLineTo::toString() const { return "VLineTo[y=" + number(getY()) + "]"; }
    // JavaFX 21 names a QuadCurveTo CubicCurveTo here.
    std::string QuadCurveTo::toString() const { return "CubicCurveTo[" + pair("x", getX(), "y", getY()) + ", " + pair("controlX", getControlX(), "controlY", getControlY()) + "]"; }
    std::string CubicCurveTo::toString() const
    {
        return "CubicCurveTo[" + pair("x", getX(), "y", getY()) + ", " + pair("controlX1", getControlX1(), "controlY1", getControlY1()) + ", " +
               pair("controlX2", getControlX2(), "controlY2", getControlY2()) + "]";
    }
    // As written by JavaFX 21, which spells the first flag so.
    std::string ArcTo::toString() const
    {
        return "ArcTo[" + pair("x", getX(), "y", getY()) + ", " + pair("radiusX", getRadiusX(), "radiusY", getRadiusY()) + ", xAxisRotation=" + number(getXAxisRotation()) +
               (isLargeArcFlag() ? ", lartArcFlag" : "") + (isSweepFlag() ? ", sweepFlag" : "") + "]";
    }

    std::string Shape::toString() const
    {
        std::string text = std::string(getTypeSelector()) + "[";
        if (!getId().empty())
            text += "id=" + getId() + ", ";
        const auto points = [](const collections::ObservableList<double>& list) {
            std::string result = "points=[";
            for (int i = 0; i < list.size(); ++i)
                result += (i > 0 ? ", " : "") + number(list.get(i));
            return result + "], ";
        };
        if (const auto* r = dynamic_cast<const Rectangle*>(this))
            text += pair("x", r->getX(), "y", r->getY()) + ", " + pair("width", r->getWidth(), "height", r->getHeight()) + ", ";
        else if (const auto* c = dynamic_cast<const Circle*>(this))
            text += pair("centerX", c->getCenterX(), "centerY", c->getCenterY()) + ", radius=" + number(c->getRadius()) + ", ";
        else if (const auto* e = dynamic_cast<const Ellipse*>(this))
            text += pair("centerX", e->getCenterX(), "centerY", e->getCenterY()) + ", " + pair("radiusX", e->getRadiusX(), "radiusY", e->getRadiusY()) + ", ";
        else if (const auto* l = dynamic_cast<const Line*>(this))
            text += pair("startX", l->getStartX(), "startY", l->getStartY()) + ", " + pair("endX", l->getEndX(), "endY", l->getEndY()) + ", ";
        else if (const auto* a = dynamic_cast<const Arc*>(this))
            text += pair("centerX", a->getCenterX(), "centerY", a->getCenterY()) + ", " + pair("radiusX", a->getRadiusX(), "radiusY", a->getRadiusY()) + ", " +
                    pair("startAngle", a->getStartAngle(), "length", a->getLength()) + ", type=" + std::string(cnaui::detail::enumeratorNameOf(a->getType())) + ", ";
        else if (const auto* g = dynamic_cast<const Polygon*>(this))
            text += points(const_cast<Polygon*>(g)->getPoints());
        else if (const auto* pl = dynamic_cast<const Polyline*>(this))
            text += points(const_cast<Polyline*>(pl)->getPoints());
        else if (const auto* cc = dynamic_cast<const CubicCurve*>(this))
            text += pair("startX", cc->getStartX(), "startY", cc->getStartY()) + ", " + pair("controlX1", cc->getControlX1(), "controlY1", cc->getControlY1()) + ", " +
                    pair("controlX2", cc->getControlX2(), "controlY2", cc->getControlY2()) + ", " + pair("endX", cc->getEndX(), "endY", cc->getEndY()) + ", ";
        else if (const auto* q = dynamic_cast<const QuadCurve*>(this))
            text += pair("startX", q->getStartX(), "startY", q->getStartY()) + ", " + pair("controlX", q->getControlX(), "controlY", q->getControlY()) + ", " +
                    pair("endX", q->getEndX(), "endY", q->getEndY()) + ", ";
        else if (const auto* path = dynamic_cast<const Path*>(this))
        {
            text += "elements=[";
            auto& elements = const_cast<Path*>(path)->getElements();
            for (int i = 0; i < elements.size(); ++i)
                text += (i > 0 ? ", " : "") + (elements.get(i) ? elements.get(i)->toString() : std::string("null"));
            text += "], ";
        }
        else if (const auto* svg = dynamic_cast<const SVGPath*>(this))
            text += "content=\"" + svg->getContent() + "\", ";
        else if (const auto* t = dynamic_cast<const text::Text*>(this))
            text += "text=\"" + t->getText() + "\", " + pair("x", t->getX(), "y", t->getY()) + ", alignment=" + std::string(cnaui::detail::enumeratorNameOf(t->getTextAlignment())) +
                    ", origin=" + std::string(cnaui::detail::enumeratorNameOf(t->getTextOrigin())) + ", boundsType=" + std::string(cnaui::detail::enumeratorNameOf(t->getBoundsType())) +
                    ", font=" + t->getFont().toString() + ", fontSmoothingType=" + std::string(cnaui::detail::enumeratorNameOf(t->getFontSmoothingType())) + ", ";
        // A line, which is never filled, does not tell its fill.
        if (dynamic_cast<const Line*>(this) == nullptr)
            text += "fill=" + getFill().toString();
        else if (text.ends_with(", "))
            text.resize(text.size() - 2);
        if (dynamic_cast<const Path*>(this) != nullptr || dynamic_cast<const SVGPath*>(this) != nullptr)
            text += ", fillRule=" + std::string(cnaui::detail::enumeratorNameOf(fillRule()));
        if (!getStroke().isNull())
            text += ", stroke=" + getStroke().toString() + ", strokeWidth=" + number(getStrokeWidth());
        return text + "]";
    }
}
