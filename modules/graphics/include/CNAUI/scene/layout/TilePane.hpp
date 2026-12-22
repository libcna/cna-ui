// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/scene/layout/Pane.hpp"

namespace cnaui::scene::layout
{
    /// Children in a grid of equal tiles that wraps at the edge of the pane.
    class TilePane : public Pane
    {
    public:
        TilePane() : TilePane(geometry::Orientation::HORIZONTAL) {}
        explicit TilePane(geometry::Orientation orientation, double hgap = 0, double vgap = 0);
        TilePane(double hgap, double vgap) : TilePane(geometry::Orientation::HORIZONTAL, hgap, vgap) {}
        CNAUI_PANE_CONSTRUCTORS(TilePane)
        CNAUI_PROPERTY(geometry::Orientation, Orientation, orientation)
        /// Columns (rows) that the preferred size has room for.
        CNAUI_PROPERTY(int, PrefColumns, prefColumns)
        CNAUI_PROPERTY(int, PrefRows, prefRows)
        /// USE_COMPUTED_SIZE: as large as the largest child wants to be.
        CNAUI_PROPERTY(double, PrefTileWidth, prefTileWidth)
        CNAUI_PROPERTY(double, PrefTileHeight, prefTileHeight)
        CNAUI_PROPERTY(double, Hgap, hgap)
        CNAUI_PROPERTY(double, Vgap, vgap)
        /// Position of the tiles in the pane.
        CNAUI_PROPERTY(geometry::Pos, Alignment, alignment)
        /// Position of each child in its tile.
        CNAUI_PROPERTY(geometry::Pos, TileAlignment, tileAlignment)
        [[nodiscard]] double getTileWidth() const;
        /// The size that the last layout has used.
        /// @{
        [[nodiscard]] beans::property::ReadOnlyProperty<double>& tileWidthProperty() { return tileWidth_; }
        [[nodiscard]] beans::property::ReadOnlyProperty<double>& tileHeightProperty() { return tileHeight_; }
        /// @}
        [[nodiscard]] double getTileHeight() const;
        static void setAlignment(NodeRef child, std::optional<geometry::Pos> alignment);
        [[nodiscard]] static std::optional<geometry::Pos> getAlignment(NodeRef child);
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
        [[nodiscard]] bool horizontal() const { return getOrientation() == geometry::Orientation::HORIZONTAL; }
        css::StyleableProperty<geometry::Orientation> orientation_;
        css::StyleableProperty<int> prefColumns_, prefRows_;
        css::StoredProperty<double> tileWidth_{this, "tileWidth", 0.0}, tileHeight_{this, "tileHeight", 0.0};
        css::StyleableProperty<double> prefTileWidth_, prefTileHeight_, hgap_, vgap_;
        css::StyleableProperty<geometry::Pos> alignment_, tileAlignment_;
    };
}
