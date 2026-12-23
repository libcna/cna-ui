// SPDX-License-Identifier: MIT
#include "CNAUI/detail/Orientation.hpp"
#include "CNAUI/scene/control/skin/CellSkinBase.hpp"
#include "CNAUI/scene/control/skin/VirtualFlow.hpp"

#include <algorithm>
#include <cmath>

#include "CNAUI/scene/Scene.hpp"
#include "CNAUI/scene/control/skin/LabeledSkin.hpp"
#include "CNAUI/scene/layout/StackPane.hpp"

namespace cnaui::scene::control
{
    namespace
    {
        css::PseudoClass pseudo(const char* name) { return css::PseudoClass::getPseudoClass(name); }
    }

    CellBase::CellBase()
        : empty_(this, "empty", true,
                 [this] {
                     pseudoClassStateChanged(pseudo("empty"), isEmpty());
                     pseudoClassStateChanged(pseudo("filled"), !isEmpty());
                 }),
          selected_(this, "selected", false, [this] { pseudoClassStateChanged(pseudo("selected"), isSelected()); }),
          editing_(this, "editing", false, [this] { pseudoClassStateChanged(pseudo("editing"), isEditing()); }), editable_(this, "editable", true),
          index_(this, "index", -1, [this] {
              pseudoClassStateChanged(pseudo("even"), getIndex() >= 0 && getIndex() % 2 == 0);
              pseudoClassStateChanged(pseudo("odd"), getIndex() % 2 == 1);
          }),
          cellSize_(this, this, "cellSize", "-fx-cell-size", 24.0,
                    [this] {
                        requestLayout();
                        if (auto* parent = getParent())
                            parent->requestLayout();
                    })
    {
        getStyleClass().setAll("cell");
        pseudoClassStateChanged(pseudo("empty"), true);
    }
    void CellBase::updateSelected(bool selected) { selected_.store(selected && !isEmpty()); }
    void CellBase::updateIndex(int index) { index_.store(index); }
    void CellBase::startEdit()
    {
        if (isEditable() && !isEditing() && !isEmpty())
            editing_.store(true);
    }
    void CellBase::cancelEdit() { editing_.store(false); }
    void CellBase::showFocused(bool focused) { pseudoClassStateChanged(pseudo("focused"), focused); }
    void CellBase::setEmpty(bool empty)
    {
        empty_.store(empty);
        if (empty)
            selected_.store(false);
    }
    void CellBase::setEditing(bool editing) { editing_.store(editing); }
    SkinPtr CellBase::createDefaultSkin()
    {
        return std::make_shared<skin::CellSkinBase<CellBase>>(*this);
    }
}

namespace cnaui::scene::control::skin
{
    VirtualFlow::VirtualFlow()
        : cellCount_(this, "cellCount", 0, [this] { requestLayout(); }), vertical_(this, "vertical", true, [this] { recreateCells(); }), fixedCellSize_(this, "fixedCellSize", 0.0, [this] { requestLayout(); }),
          cellFactory_(this, "cellFactory", nullptr, [this] { recreateCells(); }), fillWithEmptyCells_(this, "fillWithEmptyCells", true, [this] { requestLayout(); }),
          clip_(std::make_shared<layout::Region>()), sheet_(std::make_shared<Sheet>()), view_(std::make_shared<Sheet>()), lengthBar_(std::make_shared<ScrollBar>()),
          breadthBar_(std::make_shared<ScrollBar>())
    {
        getStyleClass().setAll("virtual-flow");
        view_->getStyleClass().setAll("clipped-container");
        sheet_->getStyleClass().setAll("sheet");
        view_->setClip(clip_);
        view_->getChildren().add(sheet_);
        lengthBar_->setOrientation(geometry::Orientation::VERTICAL);
        lengthBar_->setMin(0);
        lengthBar_->setMax(1);
        for (const auto& bar : {lengthBar_, breadthBar_})
        {
            bar->setFocusTraversable(false);
            bar->setVisible(false);
        }
        // As in JavaFX: .virtual-flow > .corner
        corner_ = std::make_shared<layout::StackPane>();
        corner_->getStyleClass().setAll("corner");
        corner_->setVisible(false);
        getChildren().setAll(view_, lengthBar_, breadthBar_, corner_);
        lengthBar_->valueProperty().subscribe([this] { barMoved(); });
        breadthBar_->valueProperty().subscribe([this] {
            const double offset = breadthOffset();
            isVertical() ? sheet_->setLayoutX(-offset) : sheet_->setLayoutY(-offset);
        });
        addEventFilter(input::MouseEvent::MOUSE_PRESSED, [this](input::MouseEvent& event) { dragged_ = {event.getSceneX(), event.getSceneY()}; });
        addEventFilter(input::MouseEvent::MOUSE_DRAGGED, [this](input::MouseEvent& event) {
            if (!isPannable() || !event.isPrimaryButtonDown())
                return;
            const geometry::Point2D now(event.getSceneX(), event.getSceneY());
            const auto by = now.subtract(dragged_);
            dragged_ = now;
            scrollPixels(-(isVertical() ? by.getY() : by.getX() * detail::directionOf(*this)));
        });
        addEventHandler(input::ScrollEvent::SCROLL, [this](input::ScrollEvent& event) {
            double along = event.getDeltaY();
            const double across = event.getDeltaX() * detail::directionOf(*this); // the scene has seen to Shift
            if (!isVertical() && across != 0 && along == 0)
                along = across;
            const bool moved = along != 0 && scrollPixels(-along);
            const double before = breadthBar_->getValue();
            if (isVertical() && across != 0 && breadthBar_->isVisible())
                breadthBar_->setValue(std::clamp(before - across, breadthBar_->getMin(), breadthBar_->getMax()));
            if (moved || breadthBar_->getValue() != before)
                event.consume();
        });
    }

    void VirtualFlow::scrollToBottom(int index)
    {
        if (index < 0 || index >= getCellCount())
            return;
        // The space before it is filled by the layout.
        first_ = index;
        offset_ = sizeOf(*probe(index), measure_) - length_;
        requestLayout();
    }
    double VirtualFlow::breadthOffset() const { return breadthBar_->isVisible() ? std::round(breadthBar_->getValue()) : 0; }

    VirtualFlow::CellPtr VirtualFlow::getVisibleCell(int index) const
    {
        for (const auto& cell : visible_)
            if (cell->getIndex() == index)
                return cell;
        return nullptr;
    }
    VirtualFlow::CellPtr VirtualFlow::getLastVisibleCell() const
    {
        for (auto it = visible_.rbegin(); it != visible_.rend(); ++it)
            if ((*it)->getIndex() < getCellCount())
                return *it;
        return nullptr;
    }
    int VirtualFlow::getFirstFullyVisibleIndex() const
    {
        for (const auto& cell : visible_)
            if ((isVertical() ? cell->getLayoutY() : cell->getLayoutX()) >= -0.5)
                return std::min(cell->getIndex(), getCellCount() - 1);
        return -1;
    }
    int VirtualFlow::getLastFullyVisibleIndex() const
    {
        int result = -1;
        for (const auto& cell : visible_)
            if (cell->getIndex() < getCellCount() && (result < 0 || (isVertical() ? cell->getLayoutY() + cell->getHeight() : cell->getLayoutX() + cell->getWidth()) <= length_ + 0.5))
                result = cell->getIndex();
        return result;
    }
    void VirtualFlow::scrollTo(int index)
    {
        wanted_ = index;
        wantedAtTop_ = false;
        requestLayout();
    }
    void VirtualFlow::scrollToTop(int index)
    {
        wanted_ = index;
        wantedAtTop_ = true;
        requestLayout();
    }
    bool VirtualFlow::scrollPixels(double delta)
    {
        const auto last = getLastVisibleCell();
        if (!last)
            return false;
        const double end = isVertical() ? last->getLayoutY() + last->getHeight() : last->getLayoutX() + last->getWidth();
        const bool atEnd = last->getIndex() == getCellCount() - 1 && end <= length_ + 0.01, atStart = first_ == 0 && offset_ <= 0;
        if (delta > 0 ? atEnd : atStart)
            return false;
        offset_ += delta;
        requestLayout();
        return true;
    }
    void VirtualFlow::reconfigureCells()
    {
        for (const auto& cell : std::vector<CellPtr>(visible_))
            cell->updateIndex(cell->getIndex());
        requestLayout();
    }
    void VirtualFlow::recreateCells()
    {
        for (const auto& cell : visible_)
            if (cell->isEditing())
                cell->cancelEdit();
        active_.clear();
        spare_.clear();
        visible_.clear();
        probe_.reset();
        sheet_->getChildren().clear();
        requestLayout();
    }

    // ---- Measuring ----------------------------------------------------------------------------

    VirtualFlow::CellPtr VirtualFlow::cell(int index)
    {
        if (const auto it = active_.find(index); it != active_.end())
            return it->second;
        CellPtr result;
        // The cell that showed this item before keeps its state, for example an editor.
        if (const auto same = std::ranges::find_if(spare_, [index](const auto& each) { return each->getIndex() == index; }); same != spare_.end())
        {
            result = *same;
            spare_.erase(same);
        }
        else if (const auto free = std::ranges::find_if(spare_, [](const auto& each) { return !each->isEditing(); }); free != spare_.end())
        {
            result = *free;
            spare_.erase(free);
            result->updateIndex(index);
        }
        else
        {
            result = getCellFactory()();
            sheet_->getChildren().add(result);
            result->updateIndex(index);
            result->applyCss();
        }
        result->setVisible(true);
        active_[index] = result;
        return result;
    }
    double VirtualFlow::sizeOf(const CellBase& cell, double breadth) const
    {
        if (getFixedCellSize() > 0)
            return getFixedCellSize();
        const bool biased = cell.getContentBias().has_value();
        double size = isVertical() ? cell.prefHeight(biased ? breadth : -1) : cell.prefWidth(biased ? breadth : -1);
        // As in JavaFX the cell of a list is at least as large as -fx-cell-size says, unless that is the 24 that stands
        // for "as large as what it shows"; the cells of trees and tables do not look at it, the rows of tables do so
        // themselves.
        if (const double asked = cell.cellSizeOfSkin(); asked != 24.0 && cell.getStyleClass().contains("list-cell"))
            size = std::max(size, asked);
        // As measured in JavaFX 21 (ListCellLengthLab): a cell is as long as it wants, in parts of a pixel; where it lies
        // is rounded (place()).
        return std::max(1.0, size);
    }
    double VirtualFlow::sizeOf(int index) { return getFixedCellSize() > 0 ? getFixedCellSize() : sizeOf(*cell(index), measure_); }
    double VirtualFlow::breadthOf(const CellBase& cell) const { return snapSize(isVertical() ? cell.prefWidth(-1) : cell.prefHeight(-1)); }

    /// A cell only for measuring, outside of a layout.
    VirtualFlow::CellPtr VirtualFlow::probe(int index) const
    {
        if (const auto shown = getVisibleCell(index))
            return shown;
        if (!probe_)
        {
            probe_ = getCellFactory()();
            probe_->setVisible(false);
            probe_->setManaged(false);
            sheet_->getChildren().add(probe_);
        }
        probe_->updateIndex(index);
        probe_->applyCss();
        return probe_;
    }
    double VirtualFlow::getMaxCellBreadth(int count) const
    {
        double result = 0;
        if (getCellFactory())
            for (int i = 0; i < std::min(count, getCellCount()); ++i)
                result = std::max(result, breadthOf(*probe(i)));
        if (probe_)
            probe_->updateIndex(-1);
        return result;
    }
    double VirtualFlow::getCellsLength(int count) const
    {
        if (getFixedCellSize() > 0)
            return getFixedCellSize() * count;
        double result = 0;
        if (getCellFactory())
            for (int i = 0; i < count; ++i)
                result += sizeOf(*probe(i < getCellCount() ? i : -1), -1);
        if (probe_)
            probe_->updateIndex(-1);
        return result;
    }
    double VirtualFlow::computePrefWidth(double) const { return isVertical() ? getMaxCellBreadth(10) + lengthBar_->prefWidth(-1) : getCellsLength(std::min(10, getCellCount())); }
    double VirtualFlow::computePrefHeight(double) const { return isVertical() ? getCellsLength(std::min(10, getCellCount())) : getMaxCellBreadth(10) + lengthBar_->prefHeight(-1); }

    // ---- Layout -------------------------------------------------------------------------------

    void VirtualFlow::layoutChildren()
    {
        const double w = getWidth(), h = getHeight();
        if (w <= 0 || h <= 0 || !getCellFactory())
            return;
        const bool vertical = isVertical();
        const double length = vertical ? h : w, breadth = vertical ? w : h;
        const auto thickness = [vertical](const ScrollBar& bar, bool lengthwise) { return lengthwise == vertical ? bar.prefWidth(-1) : bar.prefHeight(-1); };
        lengthBar_->setOrientation(vertical ? geometry::Orientation::VERTICAL : geometry::Orientation::HORIZONTAL);
        breadthBar_->setOrientation(vertical ? geometry::Orientation::HORIZONTAL : geometry::Orientation::VERTICAL);
        const double lengthBarSize = thickness(*lengthBar_, true), breadthBarSize = thickness(*breadthBar_, false);

        bool along = lengthBar_->isVisible(), across = false; // bars that are necessary
        double innerLength = length, innerBreadth = breadth, widest = 0;
        for (int pass = 0; pass < 4; ++pass)
        {
            innerLength = std::max(1.0, length - (across ? breadthBarSize : 0));
            innerBreadth = std::max(1.0, breadth - (along ? lengthBarSize : 0));
            const bool overflow = arrange(innerLength, innerBreadth);
            widest = 0;
            for (const auto& cell : visible_)
                widest = std::max(widest, fitBreadth_ ? 0 : breadthOf(*cell));
            const bool wide = widest > innerBreadth + 0.5;
            const bool settled = overflow == along && (across || !wide);
            along = overflow;
            across = across || wide;
            if (settled)
                break;
        }
        length_ = innerLength;
        breadth_ = std::max(widest, innerBreadth);
        place(innerLength, breadth_);

        const double vw = vertical ? innerBreadth : innerLength, vh = vertical ? innerLength : innerBreadth;
        view_->resizeRelocate(0, 0, vw, vh);
        clip_->resize(vw, vh);
        lengthBar_->setVisible(along);
        breadthBar_->setVisible(across);
        vertical ? lengthBar_->resizeRelocate(vw, 0, lengthBarSize, vh) : lengthBar_->resizeRelocate(0, vh, vw, lengthBarSize);
        vertical ? breadthBar_->resizeRelocate(0, vh, vw, breadthBarSize) : breadthBar_->resizeRelocate(vw, 0, breadthBarSize, vh);
        corner_->setVisible(along && across);
        corner_->resizeRelocate(vw, vh, vertical ? lengthBarSize : breadthBarSize, vertical ? breadthBarSize : lengthBarSize);
        const double hidden = std::max(0.0, widest - innerBreadth);
        breadthBar_->setMin(0);
        breadthBar_->setMax(hidden);
        breadthBar_->setVisibleAmount(widest > 0 ? hidden * innerBreadth / widest : 0);
        breadthBar_->setUnitIncrement(20);
        breadthBar_->setBlockIncrement(innerBreadth * 0.9);
        if (breadthBar_->getValue() > hidden)
            breadthBar_->setValue(hidden);
        const double offset = breadthOffset();
        vertical ? sheet_->relocate(-offset, 0) : sheet_->relocate(0, -offset);
        updateLengthBar(innerLength);
    }

    /// Finds out which cells are visible. Returns whether there are more.
    bool VirtualFlow::arrange(double length, double breadth)
    {
        measure_ = std::max(breadth, 1.0);
        // Everything may be used again.
        for (const auto& [index, cell] : active_)
            spare_.push_back(cell);
        active_.clear();
        visible_.clear();
        const int count = getCellCount();
        if (count <= 0)
        {
            first_ = 0;
            offset_ = 0;
            return false;
        }
        if (first_ >= count)
        {
            first_ = count - 1;
            offset_ = 0;
        }
        if (wanted_ >= 0)
        {
            const int index = std::min(wanted_, count - 1);
            if (wantedAtTop_ || index < first_ || (index == first_ && offset_ > 0))
            {
                first_ = index;
                offset_ = 0;
            }
            else
            {
                double start = -offset_;
                for (int i = first_; i < index && start < length; ++i)
                    start += sizeOf(i);
                if (const double size = sizeOf(index); start + size > length)
                {
                    first_ = index;
                    offset_ = std::min(0.0, size - length);
                }
            }
        }
        double y = -offset_;
        int first = first_;
        while (y > 0 && first > 0)
            y -= sizeOf(--first);
        y = std::min(y, 0.0);
        while (first + 1 < count && y + sizeOf(first) <= 0)
            y += sizeOf(first++);
        double end = y;
        int last = first;
        for (; last < count && end < length; ++last)
            end += sizeOf(last);
        if (end < length) // nothing may be free at the end while cells are hidden at the start
        {
            y += length - end;
            while (y > 0 && first > 0)
                y -= sizeOf(--first);
            y = std::min(y, 0.0);
        }
        first_ = first;
        offset_ = -y;
        double at = y;
        for (int i = first; i < count && at < length; ++i)
        {
            visible_.push_back(cell(i));
            at += sizeOf(i);
        }
        return first > 0 || y < 0 || at > length + 0.01;
    }

    void VirtualFlow::place(double length, double breadth)
    {
        wanted_ = -1;
        const auto put = [&](CellBase& cell, double at, double size) {
            isVertical() ? cell.resizeRelocate(0, std::round(at), breadth, size) : cell.resizeRelocate(std::round(at), 0, size, breadth);
        };
        double at = -offset_, size = 0;
        for (const auto& cell : visible_)
        {
            size = sizeOf(*cell, measure_);
            put(*cell, at, size);
            at += size;
        }
        if (isFillWithEmptyCells())
            for (int index = std::max(0, getCellCount()); at < length && index < getCellCount() + 1000; ++index)
            {
                const auto empty = cell(index);
                size = std::max(4.0, sizeOf(*empty, measure_));
                put(*empty, at, size);
                visible_.push_back(empty);
                at += size;
            }
        for (auto it = active_.begin(); it != active_.end();)
        {
            if (std::ranges::find(visible_, it->second) != visible_.end())
            {
                ++it;
                continue;
            }
            spare_.push_back(it->second);
            it = active_.erase(it);
        }
        for (const auto& cell : spare_)
        {
            cell->setVisible(false);
            if (!cell->isEditing())
                cell->updateIndex(-1);
        }
    }

    // ---- The bar along the cells --------------------------------------------------------------
    //
    // A value p between 0 and 1 stands for the item at p * count, counted with fractions, being at
    // the part p of the visible length. So both ends are exact, whatever sizes the cells have.

    void VirtualFlow::updateLengthBar(double length)
    {
        const int count = getCellCount();
        if (count <= 0)
            return;
        double total = 0, value = 1;
        int shown = 0;
        bool found = false;
        double at = -offset_;
        for (const auto& cell : visible_)
        {
            if (cell->getIndex() >= count)
                break;
            const double size = isVertical() ? cell->getHeight() : cell->getWidth();
            // y / length * count = index + (y - at) / size
            const double slope = count / length - 1 / size;
            const double y = std::abs(slope) < 1e-12 ? at : (cell->getIndex() - at / size) / slope;
            if (!found && y >= at - 0.01 && y <= at + size + 0.01)
            {
                value = std::clamp(y / length, 0.0, 1.0);
                found = true;
            }
            total += size;
            at += size;
            ++shown;
        }
        const double average = shown > 0 ? total / shown : 1, all = average * count;
        moving_ = true;
        lengthBar_->setVisibleAmount(std::min(1.0, length / all));
        lengthBar_->setUnitIncrement(std::min(1.0, average / std::max(1.0, all - length)));
        lengthBar_->setBlockIncrement(std::min(1.0, 0.9 * length / std::max(1.0, all - length)));
        lengthBar_->setValue(value);
        moving_ = false;
    }
    void VirtualFlow::barMoved()
    {
        const double p = std::clamp(lengthBar_->getValue(), 0.0, 1.0);
        const int count = getCellCount();
        if (moving_ || count <= 0)
            return;
        const double item = p * count;
        first_ = std::min(static_cast<int>(item), count - 1);
        // Cells out of view cannot be measured now; the average is good enough for the part of one cell.
        double size = getFixedCellSize();
        if (const auto cell = getVisibleCell(first_); size <= 0)
            size = cell ? (isVertical() ? cell->getHeight() : cell->getWidth()) : visible_.empty() ? 0 : isVertical() ? visible_.front()->getHeight() : visible_.front()->getWidth();
        offset_ = (item - first_) * size - p * length_;
        requestLayout();
    }
}
