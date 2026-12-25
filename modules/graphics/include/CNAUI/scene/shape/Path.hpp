// SPDX-License-Identifier: MIT
#pragma once

#include <string>

#include "CNAUI/scene/shape/Shape.hpp"

namespace cnaui::scene::shape
{
    /// One step of a Path. Coordinates are relative to the current point when `absolute` is false.
    class PathElement : public beans::Observable
    {
    public:
        CNAUI_BOOL_PROPERTY(Absolute, absolute)
        /// @internal
        virtual void addTo(detail::Path2D& path) const = 0;
        /// The element as JavaFX writes it, as MoveTo[x=1.0, y=2.0].
        [[nodiscard]] virtual std::string toString() const = 0;

    protected:
        PathElement() = default;
        void changed() { fireInvalidation(); }
        [[nodiscard]] detail::Point2D point(const detail::Path2D& path, double x, double y) const { return isAbsolute() ? detail::Point2D(x, y) : path.currentPoint().add(x, y); }

    private:
        css::OwnedProperty<bool> absolute_{this, "absolute", true, [this] { changed(); }};
    };

#define CNAUI_PATH_FIELD(Type, field, initial) css::OwnedProperty<Type> field##_{this, #field, initial, [this] { changed(); }};

    class MoveTo : public PathElement
    {
    public:
        MoveTo() = default;
        MoveTo(double x, double y) : MoveTo() { setX(x), setY(y); }
        CNAUI_PROPERTY(double, X, x)
        CNAUI_PROPERTY(double, Y, y)
        void addTo(detail::Path2D& path) const override;
        [[nodiscard]] std::string toString() const override;

    private:
        CNAUI_PATH_FIELD(double, x, 0.0)
        CNAUI_PATH_FIELD(double, y, 0.0)
    };
    class LineTo : public PathElement
    {
    public:
        LineTo() = default;
        LineTo(double x, double y) : LineTo() { setX(x), setY(y); }
        CNAUI_PROPERTY(double, X, x)
        CNAUI_PROPERTY(double, Y, y)
        void addTo(detail::Path2D& path) const override;
        [[nodiscard]] std::string toString() const override;

    private:
        CNAUI_PATH_FIELD(double, x, 0.0)
        CNAUI_PATH_FIELD(double, y, 0.0)
    };
    class HLineTo : public PathElement
    {
    public:
        HLineTo() = default;
        explicit HLineTo(double x) : HLineTo() { setX(x); }
        CNAUI_PROPERTY(double, X, x)
        void addTo(detail::Path2D& path) const override;
        [[nodiscard]] std::string toString() const override;

    private:
        CNAUI_PATH_FIELD(double, x, 0.0)
    };
    class VLineTo : public PathElement
    {
    public:
        VLineTo() = default;
        explicit VLineTo(double y) : VLineTo() { setY(y); }
        CNAUI_PROPERTY(double, Y, y)
        void addTo(detail::Path2D& path) const override;
        [[nodiscard]] std::string toString() const override;

    private:
        CNAUI_PATH_FIELD(double, y, 0.0)
    };
    class QuadCurveTo : public PathElement
    {
    public:
        QuadCurveTo() = default;
        QuadCurveTo(double controlX, double controlY, double x, double y) : QuadCurveTo() { setControlX(controlX), setControlY(controlY), setX(x), setY(y); }
        CNAUI_PROPERTY(double, ControlX, controlX)
        CNAUI_PROPERTY(double, ControlY, controlY)
        CNAUI_PROPERTY(double, X, x)
        CNAUI_PROPERTY(double, Y, y)
        void addTo(detail::Path2D& path) const override;
        [[nodiscard]] std::string toString() const override;

    private:
        CNAUI_PATH_FIELD(double, controlX, 0.0)
        CNAUI_PATH_FIELD(double, controlY, 0.0)
        CNAUI_PATH_FIELD(double, x, 0.0)
        CNAUI_PATH_FIELD(double, y, 0.0)
    };
    class CubicCurveTo : public PathElement
    {
    public:
        CubicCurveTo() = default;
        CubicCurveTo(double controlX1, double controlY1, double controlX2, double controlY2, double x, double y) : CubicCurveTo()
        {
            setControlX1(controlX1), setControlY1(controlY1), setControlX2(controlX2), setControlY2(controlY2), setX(x), setY(y);
        }
        CNAUI_PROPERTY(double, ControlX1, controlX1)
        CNAUI_PROPERTY(double, ControlY1, controlY1)
        CNAUI_PROPERTY(double, ControlX2, controlX2)
        CNAUI_PROPERTY(double, ControlY2, controlY2)
        CNAUI_PROPERTY(double, X, x)
        CNAUI_PROPERTY(double, Y, y)
        void addTo(detail::Path2D& path) const override;
        [[nodiscard]] std::string toString() const override;

    private:
        CNAUI_PATH_FIELD(double, controlX1, 0.0)
        CNAUI_PATH_FIELD(double, controlY1, 0.0)
        CNAUI_PATH_FIELD(double, controlX2, 0.0)
        CNAUI_PATH_FIELD(double, controlY2, 0.0)
        CNAUI_PATH_FIELD(double, x, 0.0)
        CNAUI_PATH_FIELD(double, y, 0.0)
    };
    class ArcTo : public PathElement
    {
    public:
        ArcTo() = default;
        ArcTo(double radiusX, double radiusY, double xAxisRotation, double x, double y, bool largeArcFlag, bool sweepFlag) : ArcTo()
        {
            setRadiusX(radiusX), setRadiusY(radiusY), setXAxisRotation(xAxisRotation), setX(x), setY(y), setLargeArcFlag(largeArcFlag), setSweepFlag(sweepFlag);
        }
        CNAUI_PROPERTY(double, RadiusX, radiusX)
        CNAUI_PROPERTY(double, RadiusY, radiusY)
        CNAUI_PROPERTY(double, XAxisRotation, xAxisRotation)
        /// The spelling of JavaFX.
        [[nodiscard]] beans::property::Property<double>& XAxisRotationProperty() { return xAxisRotation_; }
        CNAUI_PROPERTY(double, X, x)
        CNAUI_PROPERTY(double, Y, y)
        CNAUI_BOOL_PROPERTY(LargeArcFlag, largeArcFlag)
        CNAUI_BOOL_PROPERTY(SweepFlag, sweepFlag)
        void addTo(detail::Path2D& path) const override;
        [[nodiscard]] std::string toString() const override;

    private:
        CNAUI_PATH_FIELD(double, radiusX, 0.0)
        CNAUI_PATH_FIELD(double, radiusY, 0.0)
        CNAUI_PATH_FIELD(double, xAxisRotation, 0.0)
        CNAUI_PATH_FIELD(double, x, 0.0)
        CNAUI_PATH_FIELD(double, y, 0.0)
        CNAUI_PATH_FIELD(bool, largeArcFlag, false)
        CNAUI_PATH_FIELD(bool, sweepFlag, false)
    };
    class ClosePath : public PathElement
    {
    public:
        void addTo(detail::Path2D& path) const override { path.close(); }
        [[nodiscard]] std::string toString() const override { return "ClosePath"; }
    };
#undef CNAUI_PATH_FIELD

    using PathElementPtr = std::shared_ptr<PathElement>;

    /// A figure of lines and curves. It has a stroke but no fill by default.
    class Path : public Shape
    {
    public:
        Path();
        explicit Path(std::vector<PathElementPtr> elements) : Path() { elements_.addAll(std::move(elements)); }
        template <typename... Elements>
            requires(sizeof...(Elements) >= 1 && (std::convertible_to<Elements, PathElementPtr> && ...))
        explicit Path(Elements... elements) : Path(std::vector<PathElementPtr>{std::move(elements)...})
        {
        }
        [[nodiscard]] collections::ObservableList<PathElementPtr>& getElements() { return elements_; }
        CNAUI_PROPERTY(shape::FillRule, FillRule, fillRule)
        [[nodiscard]] std::string_view getTypeSelector() const override { return "Path"; }

    protected:
        [[nodiscard]] detail::Path2D outline() const override;
        [[nodiscard]] shape::FillRule fillRule() const override { return getFillRule(); }

    private:
        collections::ObservableList<PathElementPtr> elements_;
        std::vector<util::ScopedSubscription> listeners_;
        css::StyleableProperty<shape::FillRule> fillRule_;
    };
}
