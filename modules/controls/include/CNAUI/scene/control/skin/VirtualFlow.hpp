// SPDX-License-Identifier: MIT
#pragma once

#include <algorithm>
#include <functional>
#include <map>

#include "CNAUI/scene/control/Cell.hpp"
#include "CNAUI/scene/control/ScrollBar.hpp"

namespace cnaui::scene::control::skin
{
    /// Shows any number of cells in a row, of which only the visible ones exist. Cells may have
    /// different sizes; they are measured when they come into view.
    class VirtualFlow : public layout::Region
    {
    public:
        using CellPtr = std::shared_ptr<CellBase>;
        VirtualFlow();
        CNAUI_PROPERTY(int, CellCount, cellCount)
        CNAUI_BOOL_PROPERTY(Vertical, vertical)
        /// The same size for all cells, which saves measuring them; 0 for the size they want.
        CNAUI_PROPERTY(double, FixedCellSize, fixedCellSize)
        /// Makes a cell; the flow gives it an index later.
        CNAUI_PROPERTY(std::function<CellPtr()>, CellFactory, cellFactory)
        /// Fills free space with empty cells; true by default.
        CNAUI_BOOL_PROPERTY(FillWithEmptyCells, fillWithEmptyCells)

        /// The visible cell with this index, or nothing.
        [[nodiscard]] CellPtr getVisibleCell(int index) const;
        [[nodiscard]] CellPtr getFirstVisibleCell() const { return visible_.empty() ? nullptr : visible_.front(); }
        /// The last one that shows an item.
        [[nodiscard]] CellPtr getLastVisibleCell() const;
        /// The same, only for cells that can be seen completely.
        [[nodiscard]] int getFirstFullyVisibleIndex() const;
        [[nodiscard]] int getLastFullyVisibleIndex() const;
        /// The cell with this index; if it cannot be seen, one that is only good for measuring until the next call.
        [[nodiscard]] CellPtr getCell(int index) const { return probe(index); }
        [[nodiscard]] CellPtr getFirstVisibleCellWithinViewport() const { return getVisibleCell(getFirstFullyVisibleIndex()); }
        [[nodiscard]] CellPtr getLastVisibleCellWithinViewport() const { return getVisibleCell(getLastFullyVisibleIndex()); }
        [[nodiscard]] ScrollBar& getHbar() const { return isVertical() ? *breadthBar_ : *lengthBar_; }
        [[nodiscard]] ScrollBar& getVbar() const { return isVertical() ? *lengthBar_ : *breadthBar_; }
        /// Scrolls as little as possible until the cell can be seen.
        void scrollTo(int index);
        /// Scrolls until the cell is the first one.
        void scrollToTop(int index);
        /// Scrolls until the cell is the last one.
        void scrollToBottom(int index);
        /// How far the cells are scrolled, from 0 to 1. @{
        [[nodiscard]] beans::property::Property<double>& positionProperty() { return lengthBar_->valueProperty(); }
        [[nodiscard]] double getPosition() const { return lengthBar_->getValue(); }
        void setPosition(double value) { lengthBar_->setValue(std::clamp(value, 0.0, 1.0)); }
        /// @}
        /// Whether the cells can be moved by dragging them with the mouse; false by default.
        CNAUI_BOOL_PROPERTY(Pannable, pannable)
        /// Scrolls by a distance and returns whether there was anything to scroll.
        bool scrollPixels(double delta);
        [[nodiscard]] const std::vector<CellPtr>& cells() const { return visible_; }
        /// Shows the items again after they have changed.
        void reconfigureCells();
        /// Throws the cells away and makes new ones.
        void recreateCells();
        /// The scroll bar along the breadth of the cells.
        [[nodiscard]] ScrollBar& breadthBar() const { return *breadthBar_; }
        [[nodiscard]] ScrollBar& lengthBar() const { return *lengthBar_; }
        /// How much of the cells is hidden at the left (or at the top in a horizontal flow).
        [[nodiscard]] double breadthOffset() const;
        /// The breadth the cells have, at least that of the visible area.
        [[nodiscard]] double breadth() const { return breadth_; }
        /// Cells that are wider than the area are cut off or wrapped instead of scrolled.
        void setFitBreadth(bool fit) { fitBreadth_ = fit; requestLayout(); }
        /// Largest breadth that one of the first cells wants.
        [[nodiscard]] double getMaxCellBreadth(int count) const;
        /// Length of the first cells.
        [[nodiscard]] double getCellsLength(int count) const;

    protected:
        [[nodiscard]] double computePrefWidth(double height) const override;
        [[nodiscard]] double computePrefHeight(double width) const override;
        [[nodiscard]] double computeMinWidth(double) const override { return 0; }
        [[nodiscard]] double computeMinHeight(double) const override { return 0; }
        void layoutChildren() override;

    private:
        [[nodiscard]] CellPtr cell(int index);
        [[nodiscard]] double sizeOf(int index);
        [[nodiscard]] double sizeOf(const CellBase& cell, double breadth) const;
        [[nodiscard]] double breadthOf(const CellBase& cell) const;
        [[nodiscard]] CellPtr probe(int index) const;
        bool arrange(double length, double breadth);
        void place(double length, double breadth);
        void updateLengthBar(double length);
        void barMoved();

        css::OwnedProperty<int> cellCount_;
        css::OwnedProperty<bool> vertical_;
        css::OwnedProperty<double> fixedCellSize_;
        css::OwnedProperty<std::function<CellPtr()>> cellFactory_;
        css::OwnedProperty<bool> fillWithEmptyCells_, pannable_{this, "pannable", false};
        geometry::Point2D dragged_;
        std::shared_ptr<layout::Region> clip_;
        /// Leaves the places of its children to the flow.
        class Sheet final : public layout::Region
        {
        public:
            using Region::getChildren;

        protected:
            void layoutChildren() override {}
        };
        std::shared_ptr<Sheet> sheet_, view_;
        std::shared_ptr<ScrollBar> lengthBar_, breadthBar_;
        NodePtr corner_; ///< fills the place between the two bars
        std::map<int, CellPtr> active_; ///< measured or shown in this layout
        std::vector<CellPtr> spare_, visible_;
        mutable CellPtr probe_;
        int first_ = 0;        ///< first visible cell
        double offset_ = 0;    ///< how much of it is hidden; negative if space is left before it
        int wanted_ = -1;      ///< cell to scroll to in the next layout
        bool wantedAtTop_ = false, moving_ = false, fitBreadth_ = false;
        double length_ = 0, measure_ = -1, breadth_ = 0;
    };
}
