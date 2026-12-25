// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/geometry/Side.hpp"
#include "CNAUI/scene/control/Label.hpp"
#include "CNAUI/scene/layout/TilePane.hpp"

namespace cnaui::scene::chart
{
    /// Base class of charts: a title, a legend and a place for the chart itself.
    class Chart : public layout::Region
    {
    public:
        CNAUI_PROPERTY(std::string, Title, title)
        CNAUI_PROPERTY(geometry::Side, TitleSide, titleSide)
        CNAUI_PROPERTY(geometry::Side, LegendSide, legendSide)
        CNAUI_BOOL_PROPERTY(LegendVisible, legendVisible)
        /// Kept for compatibility; changes of the data are shown at once.
        CNAUI_PROPERTY(bool, Animated, animated)

    protected:
        /// Holds nodes at places decided by the chart.
        class Area : public Region
        {
        public:
            using Region::getChildren;

        protected:
            void layoutChildren() override {}
            void childLayoutBoundsChanged() override {}
            [[nodiscard]] double computePrefWidth(double) const override { return 0; }
            [[nodiscard]] double computePrefHeight(double) const override { return 0; }
        };
        struct LegendItem
        {
            std::string text;
            std::vector<std::string> symbolStyleClasses;
        };

        Chart();
        /// A node of your own instead of the legend.
        CNAUI_PROPERTY(NodePtr, Legend, legend)
        [[nodiscard]] collections::ObservableList<NodePtr>& getChartChildren() { return content_->getChildren(); }
        /// Places the chart children in an area.
        virtual void layoutChartChildren(double top, double left, double width, double height) = 0;
        void requestChartLayout() { requestLayout(); }
        /// Whether a change should be animated, as in JavaFX: when the chart is animated and shown, in a window that is
        /// showing, with all its parents visible. CNAUI's own charts do not animate; a chart of its own may.
        [[nodiscard]] bool shouldAnimate() const;
        void setLegendItems(std::vector<LegendItem> items);
        void layoutChildren() override;
        [[nodiscard]] double computeMinWidth(double) const override { return 200; }
        [[nodiscard]] double computeMinHeight(double) const override { return 150; }
        [[nodiscard]] double computePrefWidth(double) const override { return 500; }
        [[nodiscard]] double computePrefHeight(double) const override { return 400; }

    private:
        css::OwnedProperty<std::string> title_;
        css::StyleableProperty<geometry::Side> titleSide_, legendSide_;
        css::StyleableProperty<bool> legendVisible_;
        css::OwnedProperty<bool> animated_;
        css::OwnedProperty<NodePtr> legend_;
        std::shared_ptr<control::Label> titleLabel_;
        std::shared_ptr<layout::TilePane> items_;
        std::shared_ptr<Area> content_;
        NodePtr shownLegend_;
    };
}
