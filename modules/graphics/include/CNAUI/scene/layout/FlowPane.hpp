// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/scene/layout/Pane.hpp"

namespace cnaui::scene::layout
{
    /// Children in rows (or columns) that wrap at the edge of the pane.
    class FlowPane : public Pane
    {
    public:
        FlowPane() : FlowPane(geometry::Orientation::HORIZONTAL) {}
        explicit FlowPane(geometry::Orientation orientation, double hgap = 0, double vgap = 0);
        FlowPane(double hgap, double vgap) : FlowPane(geometry::Orientation::HORIZONTAL, hgap, vgap) {}
        CNAUI_PANE_CONSTRUCTORS(FlowPane)
        CNAUI_PROPERTY(geometry::Orientation, Orientation, orientation)
        CNAUI_PROPERTY(double, Hgap, hgap)
        CNAUI_PROPERTY(double, Vgap, vgap)
        /// Width (or height) that the preferred size wraps at.
        CNAUI_PROPERTY(double, PrefWrapLength, prefWrapLength)
        CNAUI_PROPERTY(geometry::Pos, Alignment, alignment)
        CNAUI_PROPERTY(geometry::HPos, ColumnHalignment, columnHalignment)
        CNAUI_PROPERTY(geometry::VPos, RowValignment, rowValignment)
        static void setMargin(NodeRef child, std::optional<geometry::Insets> margin);
        [[nodiscard]] static std::optional<geometry::Insets> getMargin(NodeRef child);
        static void clearConstraints(NodeRef child);
        [[nodiscard]] std::optional<geometry::Orientation> getContentBias() const override { return getOrientation(); }

    protected:
        [[nodiscard]] double computeMinWidth(double height) const override;
        [[nodiscard]] double computeMinHeight(double width) const override;
        [[nodiscard]] double computePrefWidth(double height) const override;
        [[nodiscard]] double computePrefHeight(double width) const override;
        void layoutChildren() override;

    private:
        struct Run
        {
            std::vector<Node*> children;
            std::vector<geometry::Bounds> areas; ///< offset in the run, width and height
            double length = 0, breadth = 0, baseline = 0;
        };
        [[nodiscard]] bool horizontal() const { return getOrientation() == geometry::Orientation::HORIZONTAL; }
        [[nodiscard]] std::vector<Run> runs(double wrapAt) const;
        [[nodiscard]] double breadthOf(const std::vector<Run>& runs) const;
        css::StyleableProperty<geometry::Orientation> orientation_;
        css::StyleableProperty<double> hgap_, vgap_;
        css::OwnedProperty<double> prefWrapLength_;
        css::StyleableProperty<geometry::Pos> alignment_;
        css::StyleableProperty<geometry::HPos> columnHalignment_;
        css::StyleableProperty<geometry::VPos> rowValignment_;
    };
}
