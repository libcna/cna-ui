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
        /// Kept for compatibility; edges are always antialiased.
        CNAUI_BOOL_PROPERTY(Smooth, smooth)

        using Node::contains;
        [[nodiscard]] bool contains(double x, double y) const override;
        [[nodiscard]] detail::Path2D clipOutline() const override { return path(); }
        [[nodiscard]] bool clipsSimply() const override;
        [[nodiscard]] std::string_view getTypeSelector() const override { return "Shape"; }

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
        void paint(detail::Painter& painter) const override;
        [[nodiscard]] bool paintsOverlapping() const override { return hasStroke() && getFill().isVisible(); }

    private:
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
