// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/scene/layout/Pane.hpp"

namespace cnaui::scene::layout
{
    namespace detail_layout
    {
        /// Children in one line; the common part of HBox and VBox. "Main" is the direction of the
        /// line, "cross" the other one.
        class LinePane : public Pane
        {
        public:
            /// Space between the children.
            CNAUI_PROPERTY(double, Spacing, spacing)
            /// Position of the line inside the pane.
            CNAUI_PROPERTY(geometry::Pos, Alignment, alignment)
            [[nodiscard]] std::optional<geometry::Orientation> getContentBias() const override;
            [[nodiscard]] double getBaselineOffset() const override;

        protected:
            LinePane(bool horizontal, const char* fillName, const char* fillCss);
            [[nodiscard]] double computeMinWidth(double height) const override { return size(true, height, true); }
            [[nodiscard]] double computeMinHeight(double width) const override { return size(false, width, true); }
            [[nodiscard]] double computePrefWidth(double height) const override { return size(true, height, false); }
            [[nodiscard]] double computePrefHeight(double width) const override { return size(false, width, false); }
            void layoutChildren() override;

            css::StyleableProperty<double> spacing_;
            css::StyleableProperty<geometry::Pos> alignment_;
            css::StyleableProperty<bool> fill_;

        private:
            [[nodiscard]] double size(bool ofWidth, double other, bool minimum) const;
            [[nodiscard]] std::vector<double> mainSizes(const std::vector<Node*>& children, double available, double cross) const;
            [[nodiscard]] double areaMain(const Node& child, double cross, bool minimum) const;
            [[nodiscard]] double gaps(std::size_t count) const { return count < 2 ? 0 : static_cast<double>(count - 1) * snapSpace(getSpacing()); }
            bool horizontal_;
        };
    }

    /// Children in a row.
    class HBox : public detail_layout::LinePane
    {
    public:
        HBox() : LinePane(true, "fillHeight", "-fx-fill-height") {} // leaves the spacing to style sheets
        explicit HBox(double spacing) : LinePane(true, "fillHeight", "-fx-fill-height") { setSpacing(spacing); }
        template <typename... Children>
            requires(sizeof...(Children) >= 1 && (std::convertible_to<Children, NodePtr> && ...))
        explicit HBox(double spacing, Children... children) : HBox(spacing)
        {
            getChildren().addAll(std::vector<NodePtr>{std::move(children)...});
        }
        CNAUI_PANE_CONSTRUCTORS(HBox)
        /// Whether resizable children become as high as the row.
        CNAUI_BOOL_PROPERTY(FillHeight, fill)
        [[nodiscard]] beans::property::Property<bool>& fillHeightProperty() { return fill_; }

        /// Whether @p child takes part of the free width.
        static void setHgrow(NodeRef child, std::optional<Priority> priority);
        [[nodiscard]] static std::optional<Priority> getHgrow(NodeRef child);
        static void setMargin(NodeRef child, std::optional<geometry::Insets> margin);
        [[nodiscard]] static std::optional<geometry::Insets> getMargin(NodeRef child);
        static void clearConstraints(NodeRef child);
    };
}
