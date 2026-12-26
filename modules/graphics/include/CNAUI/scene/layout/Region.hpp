// SPDX-License-Identifier: MIT
#pragma once

#include <limits>

#include "CNAUI/scene/Parent.hpp"
#include "CNAUI/scene/layout/Background.hpp"

namespace cnaui::scene::shape
{
    class Shape;
}

namespace cnaui::scene::layout
{
    class Priority
    {
    public:
        enum class Value { NEVER, SOMETIMES, ALWAYS };
        CNAUI_ENUM_CLASS(Priority)
        static const Priority NEVER, SOMETIMES, ALWAYS;
        [[nodiscard]] static constexpr Priority max(Priority a, Priority b) { return a.ordinal() > b.ordinal() ? a : b; }
        [[nodiscard]] static constexpr Priority min(Priority a, Priority b) { return a.ordinal() < b.ordinal() ? a : b; }
    };
    inline constexpr Priority Priority::NEVER{Value::NEVER}, Priority::SOMETIMES{Value::SOMETIMES}, Priority::ALWAYS{Value::ALWAYS};

    /// A rectangular area with a size, padding, background and border. Base of all layout panes
    /// and controls.
    class Region : public Parent
    {
    public:
        /// Default of the size properties: compute the size from the content.
        static constexpr double USE_COMPUTED_SIZE = -1;
        /// For the minimum or maximum: the same as the preferred size.
        static constexpr double USE_PREF_SIZE = -std::numeric_limits<double>::infinity();
        static constexpr double MAX_VALUE = std::numeric_limits<double>::max();

        Region();

        CNAUI_READ_ONLY_PROPERTY(double, Width, width)
        CNAUI_READ_ONLY_PROPERTY(double, Height, height)
        CNAUI_PROPERTY(geometry::Insets, Padding, padding)
        CNAUI_PROPERTY(Background, Background, background)
        CNAUI_PROPERTY(Border, Border, border)
        CNAUI_PROPERTY(double, MinWidth, minWidth)
        CNAUI_PROPERTY(double, MinHeight, minHeight)
        CNAUI_PROPERTY(double, PrefWidth, prefWidth)
        CNAUI_PROPERTY(double, PrefHeight, prefHeight)
        CNAUI_PROPERTY(double, MaxWidth, maxWidth)
        CNAUI_PROPERTY(double, MaxHeight, maxHeight)
        /// Whether sizes and positions are rounded to whole pixels.
        CNAUI_BOOL_PROPERTY(SnapToPixel, snapToPixel)
        /// Gives the background and the border this form instead of a rectangle; `-fx-shape` with an SVG
        /// path in a style sheet. The shape must not be part of a scene.
        CNAUI_PROPERTY(std::shared_ptr<shape::Shape>, Shape, shape)
        /// Whether the shape is stretched to the size of the region, and whether it is centered in it.
        CNAUI_BOOL_PROPERTY(ScaleShape, scaleShape)
        CNAUI_BOOL_PROPERTY(CenterShape, centerShape)
        void setMinSize(double width, double height);
        void setPrefSize(double width, double height);
        void setMaxSize(double width, double height);
        /// Padding plus the space taken by the border.
        [[nodiscard]] geometry::Insets getInsets() const { return getPadding() + getBorder().getInsets(); }
        [[nodiscard]] beans::property::ReadOnlyProperty<geometry::Insets>& insetsProperty();
        /// Hints without an effect, kept for compatibility.
        /// @{
        CNAUI_PROPERTY(std::optional<geometry::Insets>, OpaqueInsets, opaqueInsets)
        CNAUI_BOOL_PROPERTY(CacheShape, cacheShape)
        /// @}

        [[nodiscard]] bool isResizable() const override { return true; }
        void resize(double width, double height) override;
        [[nodiscard]] double minWidth(double height) const override;
        [[nodiscard]] double minHeight(double width) const override;
        [[nodiscard]] double prefWidth(double height) const override;
        [[nodiscard]] double prefHeight(double width) const override;
        [[nodiscard]] double maxWidth(double height) const override;
        [[nodiscard]] double maxHeight(double width) const override;
        using Parent::contains;
        [[nodiscard]] bool contains(double x, double y) const override;
        [[nodiscard]] std::string_view getTypeSelector() const override { return "Region"; }
        [[nodiscard]] detail::Path2D clipOutline() const override;
        [[nodiscard]] bool clipsSimply() const override { return !getShape(); }
        [[nodiscard]] bool blocksMouse() const override { return Parent::blocksMouse() || !getBackground().isEmpty() || !getBorder().isEmpty(); }

        [[nodiscard]] double snapSize(double value) const;
        [[nodiscard]] double snapSpace(double value) const;
        [[nodiscard]] double snapPosition(double value) const { return snapSpace(value); }
        [[nodiscard]] double snapSizeX(double value) const { return snapSize(value); }
        [[nodiscard]] double snapSizeY(double value) const { return snapSize(value); }
        [[nodiscard]] double snapSpaceX(double value) const { return snapSpace(value); }
        [[nodiscard]] double snapSpaceY(double value) const { return snapSpace(value); }
        [[nodiscard]] double snapPositionX(double value) const { return snapPosition(value); }
        [[nodiscard]] double snapPositionY(double value) const { return snapPosition(value); }
        [[nodiscard]] double snappedTopInset() const { return snapSpace(getInsets().getTop()); }
        [[nodiscard]] double snappedRightInset() const { return snapSpace(getInsets().getRight()); }
        [[nodiscard]] double snappedBottomInset() const { return snapSpace(getInsets().getBottom()); }
        [[nodiscard]] double snappedLeftInset() const { return snapSpace(getInsets().getLeft()); }

        /// Resizes @p child within its limits to an area less @p margin and aligns it there.
        /// @param baseline distance of the common baseline from the top, for VPos::BASELINE.
        static void layoutInArea(Node& child, double x, double y, double width, double height, double baseline, const geometry::Insets& margin, bool fillWidth, bool fillHeight,
                                 geometry::HPos hpos, geometry::VPos vpos, bool snap = true);
        static void layoutInArea(Node& child, double x, double y, double width, double height, double baseline, geometry::HPos hpos, geometry::VPos vpos)
        {
            layoutInArea(child, x, y, width, height, baseline, {}, true, true, hpos, vpos);
        }
        static void layoutInArea(Node& child, double x, double y, double width, double height, double baseline, const geometry::Insets& margin, geometry::HPos hpos, geometry::VPos vpos)
        {
            layoutInArea(child, x, y, width, height, baseline, margin, true, true, hpos, vpos);
        }
        static void positionInArea(Node& child, double x, double y, double width, double height, double baseline, geometry::HPos hpos, geometry::VPos vpos)
        {
            positionInArea(child, x, y, width, height, baseline, {}, hpos, vpos);
        }
        /// Aligns @p child in an area without changing its size.
        static void positionInArea(Node& child, double x, double y, double width, double height, double baseline, const geometry::Insets& margin, geometry::HPos hpos,
                                   geometry::VPos vpos, bool snap = true);

    protected:
        [[nodiscard]] double computeMinWidth(double height) const override;
        [[nodiscard]] double computeMinHeight(double width) const override;
        [[nodiscard]] double computePrefWidth(double height) const override;
        [[nodiscard]] double computePrefHeight(double width) const override;
        [[nodiscard]] virtual double computeMaxWidth(double) const { return MAX_VALUE; }
        [[nodiscard]] virtual double computeMaxHeight(double) const { return MAX_VALUE; }
        [[nodiscard]] Bounds computeLayoutBounds() const override { return {0, 0, getWidth(), getHeight()}; }
        [[nodiscard]] Bounds computeContentBounds() const override;

    public:
        /// A region is a box of its own, whatever is in it.
        [[nodiscard]] Bounds transformedBounds(const transform::Matrix& matrix) const override { return Node::transformedBounds(matrix); }
        /// @internal Its background and border.
        void paintUnder(detail::Painter& painter) const override { paintBackground(painter); }
        /// @internal Whether it has a background or a border.
        [[nodiscard]] bool paintsItself() const override;

    protected:
        void childLayoutBoundsChanged() override { requestLayout(); }
        [[nodiscard]] std::optional<double> shadowCorner() const override;
        [[nodiscard]] bool paintsOverlapping() const override;
        void paintBackground(detail::Painter& painter) const;

        /// @name Sizes of children including their margin; -1 as other dimension means "any".
        /// @{
        [[nodiscard]] static double areaMinWidth(const Node& child, const geometry::Insets& margin, double height = -1, bool fillHeight = true);
        [[nodiscard]] static double areaMinHeight(const Node& child, const geometry::Insets& margin, double width = -1, bool fillWidth = true);
        [[nodiscard]] static double areaPrefWidth(const Node& child, const geometry::Insets& margin, double height = -1, bool fillHeight = true);
        [[nodiscard]] static double areaPrefHeight(const Node& child, const geometry::Insets& margin, double width = -1, bool fillWidth = true);
        [[nodiscard]] static double areaMaxWidth(const Node& child, const geometry::Insets& margin, double height = -1);
        [[nodiscard]] static double areaMaxHeight(const Node& child, const geometry::Insets& margin, double width = -1);
        /// @}
        [[nodiscard]] static double bounded(double value, double low, double high) { return std::max(low, std::min(value, high)); }
        [[nodiscard]] double innerWidth() const { return getWidth() - snappedLeftInset() - snappedRightInset(); }
        [[nodiscard]] double innerHeight() const { return getHeight() - snappedTopInset() - snappedBottomInset(); }

        void sizeChanged();
        void setWidth(double width) { resize(width, getHeight()); }
        void setHeight(double height) { resize(getWidth(), height); }

    private:
        class SizeProperty final : public css::OwnedProperty<double>
        {
        public:
            using OwnedProperty::OwnedProperty;
            void store(double value) { storeValue(value); }
        };
        void shapeSet();
        [[nodiscard]] detail::Path2D placedOutline(const Bounds& area) const;
        SizeProperty width_, height_;
        css::StyleableProperty<geometry::Insets> padding_;
        css::StyleableProperty<Background> background_;
        css::StyleableProperty<Border> border_;
        css::StyleableProperty<double> minWidth_, minHeight_, prefWidth_, prefHeight_, maxWidth_, maxHeight_;
        css::StyleableProperty<bool> snapToPixel_;
        css::StyleableProperty<std::shared_ptr<shape::Shape>> shape_;
        css::StyleableProperty<bool> scaleShape_, centerShape_, cacheShape_;
        css::StyleableProperty<std::optional<geometry::Insets>> opaqueInsets_{this, this, "opaqueInsets", "-fx-opaque-insets", std::nullopt}; ///< as in JavaFX 21 (OpaqueInsetsLab)
        std::unique_ptr<css::StoredProperty<geometry::Insets>> insets_; ///< made when asked for
        util::ScopedSubscription shapeWatch_;
        detail::Path2D outline_;
    };
}
