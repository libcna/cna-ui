// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/scene/Node.hpp"
#include "CNAUI/scene/shape/ShapeEnums.hpp"

namespace cnaui::scene::shape
{
    /// Base class of geometric figures and text: something with a fill and an outline.
    class Shape : public Node
    {
    public:
        CNAUI_PROPERTY(paint::Paint, Fill, fill)
        CNAUI_PROPERTY(paint::Paint, Stroke, stroke)
        CNAUI_PROPERTY(double, StrokeWidth, strokeWidth)
        CNAUI_PROPERTY(shape::StrokeType, StrokeType, strokeType)
        CNAUI_PROPERTY(shape::StrokeLineCap, StrokeLineCap, strokeLineCap)
        CNAUI_PROPERTY(shape::StrokeLineJoin, StrokeLineJoin, strokeLineJoin)
        CNAUI_PROPERTY(double, StrokeMiterLimit, strokeMiterLimit)
        CNAUI_PROPERTY(double, StrokeDashOffset, strokeDashOffset)
        /// Lengths of dashes and gaps in turn; empty for a solid outline.
        [[nodiscard]] collections::ObservableList<double>& getStrokeDashArray() { return strokeDashArray_; }
        /// The area that both shapes, one of them, or only the first one covers, with their transforms and
        /// outlines. The result is black and consists of straight lines, also where the shapes have curves.
        /// @{
        [[nodiscard]] static std::shared_ptr<class Path> intersect(const Shape& shape1, const Shape& shape2);
        [[nodiscard]] static std::shared_ptr<class Path> union_(const Shape& shape1, const Shape& shape2);
        [[nodiscard]] static std::shared_ptr<class Path> subtract(const Shape& shape1, const Shape& shape2);
        /// The same for `std::shared_ptr`s.
        template <typename A, typename B>
        [[nodiscard]] static std::shared_ptr<class Path> intersect(const std::shared_ptr<A>& a, const std::shared_ptr<B>& b) { return intersect(*a, *b); }
        template <typename A, typename B>
        [[nodiscard]] static std::shared_ptr<class Path> union_(const std::shared_ptr<A>& a, const std::shared_ptr<B>& b) { return union_(*a, *b); }
        template <typename A, typename B>
        [[nodiscard]] static std::shared_ptr<class Path> subtract(const std::shared_ptr<A>& a, const std::shared_ptr<B>& b) { return subtract(*a, *b); }
        /// @}
        /// Kept for compatibility; edges are always antialiased.
        CNAUI_BOOL_PROPERTY(Smooth, smooth)

        using Node::contains;
        [[nodiscard]] bool contains(double x, double y) const override;
        [[nodiscard]] detail::Path2D clipOutline() const override { return path(); }
        [[nodiscard]] bool clipsSimply() const override;
        [[nodiscard]] std::string_view getTypeSelector() const override { return "Shape"; }
        /// The shape as JavaFX writes it: its kind, id, figure, fill and stroke, as Rectangle[x=1.0, y=2.0, width=30.0,
        /// height=40.0, fill=0x000000ff].
        [[nodiscard]] std::string toString() const override;

    protected:
        explicit Shape(paint::Paint fill = paint::Color::BLACK, paint::Paint stroke = {});
        /// The figure in local coordinates, computed again after shapeChanged().
        [[nodiscard]] virtual detail::Path2D outline() const = 0;
        [[nodiscard]] virtual shape::FillRule fillRule() const { return FillRule::NON_ZERO; }
        [[nodiscard]] const detail::Path2D& path() const;
        void shapeChanged();
        [[nodiscard]] detail::StrokeStyle strokeStyle() const;
        [[nodiscard]] bool hasStroke() const { return getStroke().isVisible() && getStrokeWidth() > 0; }
        /// How far the outline reaches beyond the figure.
        [[nodiscard]] double strokeReach() const;
        [[nodiscard]] Bounds computeLayoutBounds() const override;

    public:
        /// Turned or sheared, the outline is turned with its stroke, as in JavaFX; a text is its box turned.
        [[nodiscard]] Bounds transformedBounds(const transform::Matrix& matrix) const override;

    protected:
        void paint(detail::Painter& painter) const override;
        [[nodiscard]] bool paintsOverlapping() const override { return hasStroke() && getFill().isVisible(); }

    private:
        struct Combination;
        css::StyleableProperty<paint::Paint> fill_, stroke_;
        css::StyleableProperty<double> strokeWidth_;
        css::StyleableProperty<shape::StrokeType> strokeType_;
        css::StyleableProperty<shape::StrokeLineCap> strokeLineCap_;
        css::StyleableProperty<shape::StrokeLineJoin> strokeLineJoin_;
        css::StyleableProperty<double> strokeMiterLimit_, strokeDashOffset_;
        css::StyleableProperty<std::vector<double>> cssDashes_;
        collections::ObservableList<double> strokeDashArray_;
        css::StyleableProperty<bool> smooth_;
        mutable std::optional<detail::Path2D> path_;
    };
}
