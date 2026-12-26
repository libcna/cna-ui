// SPDX-License-Identifier: MIT
#include "CNAUI/scene/layout/GridPane.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>

#include "CNAUI/scene/Group.hpp"
#include "CNAUI/scene/shape/Line.hpp"
#include "Distribute.hpp"

namespace cnaui::scene::layout
{
    using geometry::HPos;
    using geometry::Insets;
    using geometry::Orientation;
    using geometry::Pos;
    using geometry::VPos;

    ColumnConstraints::ColumnConstraints(double minWidth, double prefWidth, double maxWidth, std::optional<Priority> hgrow, std::optional<HPos> halignment, bool fillWidth)
        : minWidth_(this, "minWidth", minWidth, [this] { changed(); }), prefWidth_(this, "prefWidth", prefWidth, [this] { changed(); }),
          maxWidth_(this, "maxWidth", maxWidth, [this] { changed(); }), percentWidth_(this, "percentWidth", -1.0, [this] { changed(); }), hgrow_(this, "hgrow", hgrow, [this] { changed(); }),
          halignment_(this, "halignment", halignment, [this] { changed(); }), fillWidth_(this, "fillWidth", fillWidth, [this] { changed(); })
    {
    }
    RowConstraints::RowConstraints(double minHeight, double prefHeight, double maxHeight, std::optional<Priority> vgrow, std::optional<VPos> valignment, bool fillHeight)
        : minHeight_(this, "minHeight", minHeight, [this] { changed(); }), prefHeight_(this, "prefHeight", prefHeight, [this] { changed(); }),
          maxHeight_(this, "maxHeight", maxHeight, [this] { changed(); }), percentHeight_(this, "percentHeight", -1.0, [this] { changed(); }), vgrow_(this, "vgrow", vgrow, [this] { changed(); }),
          valignment_(this, "valignment", valignment, [this] { changed(); }), fillHeight_(this, "fillHeight", fillHeight, [this] { changed(); })
    {
    }

    namespace
    {
        constexpr const char *columnKey = "gridpane-column", *rowKey = "gridpane-row", *columnSpanKey = "gridpane-column-span", *rowSpanKey = "gridpane-row-span", *hgrowKey = "gridpane-hgrow",
                             *vgrowKey = "gridpane-vgrow", *halignmentKey = "gridpane-halignment", *valignmentKey = "gridpane-valignment", *fillWidthKey = "gridpane-fill-width",
                             *fillHeightKey = "gridpane-fill-height", *marginKey = "gridpane-margin";
        template <typename T>
        void put(NodeRef child, const char* key, const std::optional<T>& value)
        {
            detail_layout::setConstraint(*child, key, value ? std::any(*value) : std::any());
        }
        void checkIndex(std::optional<int> value, int low, const char* what)
        {
            if (value && *value < low)
                throw std::invalid_argument(std::string(what) + " must be at least " + std::to_string(low));
        }
        double sumOf(const std::vector<double>& sizes, int from, int count, double gap)
        {
            double sum = gap * (count - 1);
            for (int i = 0; i < count; ++i)
                sum += sizes[static_cast<std::size_t>(from + i)];
            return sum;
        }
    }

    GridPane::GridPane(double hgap, double vgap) : GridPane()
    {
        css::setInitial(hgapProperty(), hgap);
        css::setInitial(vgapProperty(), vgap);
    }

    GridPane::GridPane()
        : hgap_(this, this, "hgap", "-fx-hgap", 0.0, [this] { requestLayout(); }), vgap_(this, this, "vgap", "-fx-vgap", 0.0, [this] { requestLayout(); }),
          alignment_(this, this, "alignment", "-fx-alignment", Pos::TOP_LEFT, [this] { requestLayout(); }),
          gridLinesVisible_(this, this, "gridLinesVisible", "-fx-grid-lines-visible", false, [this] { gridLinesChanged(); })
    {
        columns_.subscribe([this] {
            columnListeners_.clear();
            for (const auto& c : columns_)
                columnListeners_.emplace_back(c->subscribe([this] { requestLayout(); }));
            requestLayout();
        });
        rows_.subscribe([this] {
            rowListeners_.clear();
            for (const auto& r : rows_)
                rowListeners_.emplace_back(r->subscribe([this] { requestLayout(); }));
            requestLayout();
        });
    }

    void GridPane::setColumnIndex(NodeRef child, std::optional<int> value)
    {
        checkIndex(value, 0, "columnIndex");
        put(child, columnKey, value);
    }
    void GridPane::setRowIndex(NodeRef child, std::optional<int> value)
    {
        checkIndex(value, 0, "rowIndex");
        put(child, rowKey, value);
    }
    void GridPane::setColumnSpan(NodeRef child, std::optional<int> value)
    {
        checkIndex(value, 1, "columnSpan");
        put(child, columnSpanKey, value);
    }
    void GridPane::setRowSpan(NodeRef child, std::optional<int> value)
    {
        checkIndex(value, 1, "rowSpan");
        put(child, rowSpanKey, value);
    }
    void GridPane::setConstraints(NodeRef child, int columnIndex, int rowIndex, int columnSpan, int rowSpan)
    {
        setColumnIndex(child, columnIndex);
        setRowIndex(child, rowIndex);
        setColumnSpan(child, columnSpan);
        setRowSpan(child, rowSpan);
    }
    void GridPane::setHgrow(NodeRef child, std::optional<Priority> value) { put(child, hgrowKey, value); }
    void GridPane::setVgrow(NodeRef child, std::optional<Priority> value) { put(child, vgrowKey, value); }
    void GridPane::setHalignment(NodeRef child, std::optional<HPos> value) { put(child, halignmentKey, value); }
    void GridPane::setValignment(NodeRef child, std::optional<VPos> value) { put(child, valignmentKey, value); }
    void GridPane::setFillWidth(NodeRef child, std::optional<bool> value) { put(child, fillWidthKey, value); }
    void GridPane::setFillHeight(NodeRef child, std::optional<bool> value) { put(child, fillHeightKey, value); }
    void GridPane::setMargin(NodeRef child, std::optional<Insets> margin) { put(child, marginKey, margin); }
    std::optional<int> GridPane::getColumnIndex(NodeRef child) { return detail_layout::constraint<int>(*child, columnKey); }
    std::optional<int> GridPane::getRowIndex(NodeRef child) { return detail_layout::constraint<int>(*child, rowKey); }
    std::optional<int> GridPane::getColumnSpan(NodeRef child) { return detail_layout::constraint<int>(*child, columnSpanKey); }
    std::optional<int> GridPane::getRowSpan(NodeRef child) { return detail_layout::constraint<int>(*child, rowSpanKey); }
    std::optional<Priority> GridPane::getHgrow(NodeRef child) { return detail_layout::constraint<Priority>(*child, hgrowKey); }
    std::optional<Priority> GridPane::getVgrow(NodeRef child) { return detail_layout::constraint<Priority>(*child, vgrowKey); }
    std::optional<HPos> GridPane::getHalignment(NodeRef child) { return detail_layout::constraint<HPos>(*child, halignmentKey); }
    std::optional<VPos> GridPane::getValignment(NodeRef child) { return detail_layout::constraint<VPos>(*child, valignmentKey); }
    std::optional<bool> GridPane::isFillWidth(NodeRef child) { return detail_layout::constraint<bool>(*child, fillWidthKey); }
    std::optional<bool> GridPane::isFillHeight(NodeRef child) { return detail_layout::constraint<bool>(*child, fillHeightKey); }
    std::optional<Insets> GridPane::getMargin(NodeRef child) { return detail_layout::constraint<Insets>(*child, marginKey); }
    void GridPane::clearConstraints(NodeRef child)
    {
        for (const char* key : {columnKey, rowKey, columnSpanKey, rowSpanKey, hgrowKey, vgrowKey, halignmentKey, valignmentKey, fillWidthKey, fillHeightKey, marginKey})
            detail_layout::setConstraint(*child, key, {});
    }

    void GridPane::add(NodePtr child, int columnIndex, int rowIndex, int columnSpan, int rowSpan)
    {
        if (!child)
            throw std::invalid_argument("GridPane.add: child is null");
        setConstraints(*child, columnIndex, rowIndex, columnSpan, rowSpan);
        getChildren().add(std::move(child));
    }
    void GridPane::addRow(int rowIndex, const std::vector<NodePtr>& children)
    {
        int column = 0;
        for (const auto& c : cells())
            if (c.row <= rowIndex && rowIndex < c.row + c.rowSpan)
                column = std::max(column, c.column + c.columnSpan);
        for (const auto& child : children)
            add(child, column++, rowIndex);
    }
    void GridPane::addColumn(int columnIndex, const std::vector<NodePtr>& children)
    {
        int row = 0;
        for (const auto& c : cells())
            if (c.column <= columnIndex && columnIndex < c.column + c.columnSpan)
                row = std::max(row, c.row + c.rowSpan);
        for (const auto& child : children)
            add(child, columnIndex, row++);
    }

    std::vector<GridPane::Cell> GridPane::cells() const
    {
        std::vector<Cell> result;
        int columns = std::max(1, columns_.size()), rows = std::max(1, rows_.size());
        for (Node* child : getManagedChildren())
        {
            Cell c{child, getColumnIndex(*child).value_or(0), getRowIndex(*child).value_or(0), getColumnSpan(*child).value_or(1), getRowSpan(*child).value_or(1), getMargin(*child).value_or(Insets())};
            columns = std::max(columns, c.column + (c.columnSpan == REMAINING ? 1 : c.columnSpan));
            rows = std::max(rows, c.row + (c.rowSpan == REMAINING ? 1 : c.rowSpan));
            result.push_back(c);
        }
        for (Cell& c : result)
        {
            if (c.columnSpan == REMAINING)
                c.columnSpan = columns - c.column;
            if (c.rowSpan == REMAINING)
                c.rowSpan = rows - c.row;
        }
        return result;
    }

    int GridPane::getColumnCount() const
    {
        int count = columns_.size();
        for (const auto& c : cells())
            count = std::max(count, c.column + c.columnSpan);
        return count;
    }
    int GridPane::getRowCount() const
    {
        int count = rows_.size();
        for (const auto& c : cells())
            count = std::max(count, c.row + c.rowSpan);
        return count;
    }

    std::vector<GridPane::Track> GridPane::tracks(const std::vector<Cell>& cells, bool columns, const std::vector<double>& widths) const
    {
        std::vector<Track> result(static_cast<std::size_t>(columns ? getColumnCount() : getRowCount()));
        struct Given
        {
            double min = USE_COMPUTED_SIZE, pref = USE_COMPUTED_SIZE, max = USE_COMPUTED_SIZE;
            std::optional<Priority> grow;
        };
        std::vector<Given> given(result.size());
        for (std::size_t i = 0; i < result.size(); ++i)
        {
            const int index = static_cast<int>(i);
            if (columns && index < columns_.size())
            {
                const auto& c = *columns_.get(index);
                given[i] = {c.getMinWidth(), c.getPrefWidth(), c.getMaxWidth(), c.getHgrow()};
                result[i].percent = c.getPercentWidth();
            }
            else if (!columns && index < rows_.size())
            {
                const auto& r = *rows_.get(index);
                given[i] = {r.getMinHeight(), r.getPrefHeight(), r.getMaxHeight(), r.getVgrow()};
                result[i].percent = r.getPercentHeight();
            }
        }
        const double gap = snapSpace(columns ? getHgap() : getVgap());
        const double columnGap = snapSpace(getHgap());
        const auto wants = [&](const Cell& c, bool minimum) {
            if (columns)
                return minimum ? areaMinWidth(*c.node, c.margin) : areaPrefWidth(*c.node, c.margin);
            const double width = widths.empty() ? -1 : sumOf(widths, c.column, c.columnSpan, columnGap);
            return minimum ? areaMinHeight(*c.node, c.margin, width) : areaPrefHeight(*c.node, c.margin, width);
        };
        const auto growOf = [&](const Cell& c) { return (columns ? getHgrow(*c.node) : getVgrow(*c.node)).value_or(Priority::NEVER); };
        for (const Cell& c : cells)
        {
            if ((columns ? c.columnSpan : c.rowSpan) != 1)
                continue;
            Track& track = result[static_cast<std::size_t>(columns ? c.column : c.row)];
            track.min = std::max(track.min, wants(c, true));
            track.pref = std::max(track.pref, wants(c, false));
            track.grow = std::max(track.grow, growOf(c));
        }
        const auto applyGiven = [&] {
            for (std::size_t i = 0; i < result.size(); ++i)
            {
                Track& t = result[i];
                const Given& g = given[i];
                if (g.pref != USE_COMPUTED_SIZE)
                    t.pref = snapSize(g.pref);
                if (g.min != USE_COMPUTED_SIZE)
                    t.min = g.min == USE_PREF_SIZE ? t.pref : snapSize(g.min);
                else if (g.pref != USE_COMPUTED_SIZE)
                    t.min = std::min(t.min, t.pref);
                if (g.max != USE_COMPUTED_SIZE)
                    t.max = g.max == USE_PREF_SIZE ? t.pref : g.max >= MAX_VALUE ? MAX_VALUE : snapSize(g.max);
                if (g.grow)
                    t.grow = *g.grow;
                t.pref = std::max(t.min, std::min(t.pref, t.max));
            }
        };
        applyGiven();
        for (Track& t : result)
        {
            t.ownMin = t.min;
            t.ownPref = t.pref;
        }
        // Children over several tracks widen those that may grow, or else the last one.
        for (const Cell& c : cells)
        {
            const int span = columns ? c.columnSpan : c.rowSpan, first = columns ? c.column : c.row;
            if (span == 1)
                continue;
            std::vector<std::size_t> open;
            for (int i = first; i < first + span; ++i)
                if (given[static_cast<std::size_t>(i)].pref == USE_COMPUTED_SIZE)
                    open.push_back(static_cast<std::size_t>(i));
            if (open.empty())
                continue;
            std::vector<std::size_t> growing;
            std::ranges::copy_if(open, std::back_inserter(growing), [&](std::size_t i) { return result[i].grow != Priority::NEVER; });
            const std::vector<std::size_t> targets = growing.empty() ? std::vector<std::size_t>{open.back()} : growing;
            if (growOf(c) != Priority::NEVER && growing.empty() && !given[open.back()].grow)
                result[open.back()].grow = growOf(c);
            for (const bool minimum : {true, false})
            {
                double have = gap * (span - 1);
                for (int i = first; i < first + span; ++i)
                    have += minimum ? result[static_cast<std::size_t>(i)].min : result[static_cast<std::size_t>(i)].pref;
                const double missing = wants(c, minimum) - have;
                if (missing <= 0)
                    continue;
                const double each = std::ceil(missing / static_cast<double>(targets.size()));
                for (const std::size_t i : targets)
                    (minimum ? result[i].min : result[i].pref) += each;
            }
        }
        for (Track& t : result)
            t.pref = std::max(t.min, t.pref);
        return result;
    }

    double GridPane::total(const std::vector<Track>& tracks, double gap, bool minimum) const
    {
        // As measured in JavaFX, the largest of three: all tracks and the gaps; the tracks without a share, made so
        // large that the shares are left over; and a track with a share, made so large that its share is enough for
        // its own content. The gaps count only for the first.
        double all = 0, fixed = 0, percent = 0, wanted = 0;
        for (const Track& t : tracks)
        {
            all += minimum ? t.min : t.pref;
            if (t.percent >= 0)
            {
                percent += t.percent;
                if (t.percent > 0)
                    wanted = std::max(wanted, (minimum ? t.ownMin : t.ownPref) * 100 / t.percent);
            }
            else
                fixed += minimum ? t.min : t.pref;
        }
        all += tracks.empty() ? 0 : gap * static_cast<double>(tracks.size() - 1);
        return std::max({all, wanted, percent >= 100 ? 0.0 : fixed * 100 / (100 - percent)});
    }

    std::vector<double> GridPane::sizes(const std::vector<Track>& tracks, double available, double gap) const
    {
        std::vector<double> result;
        double used = 0, percent = 0;
        const double space = std::max(0.0, available - (tracks.empty() ? 0 : gap * static_cast<double>(tracks.size() - 1)));
        for (const Track& t : tracks)
            percent += std::max(0.0, t.percent);
        double exact = 0;
        for (const Track& t : tracks)
        {
            if (t.percent >= 0)
            {
                // Rounding the running sum keeps the total exact.
                const double before = std::round(exact);
                exact += space * t.percent / std::max(100.0, percent);
                result.push_back(std::round(exact) - before);
            }
            else
                result.push_back(t.pref);
            used += result.back();
        }
        double extra = space - used;
        const auto select = [&](auto accept) {
            std::vector<std::size_t> indices;
            for (std::size_t i = 0; i < tracks.size(); ++i)
                if (tracks[i].percent < 0 && accept(tracks[i]))
                    indices.push_back(i);
            return indices;
        };
        if (extra < 0)
            distribute(result, select([](const Track&) { return true; }), extra, [&](std::size_t i) { return tracks[i].min; });
        else
            for (const Priority priority : {Priority::ALWAYS, Priority::SOMETIMES})
                extra = distribute(result, select([&](const Track& t) { return t.grow == priority; }), extra, [&](std::size_t i) { return tracks[i].max; });
        return result;
    }

    std::vector<double> GridPane::columnWidths(const std::vector<Cell>& cells, double width) const
    {
        return sizes(tracks(cells, true, {}), width - snappedLeftInset() - snappedRightInset(), snapSpace(getHgap()));
    }

    std::optional<Orientation> GridPane::getContentBias() const
    {
        // Heights are computed from the widths; children the other way round get no given height.
        for (const Node* child : getManagedChildren())
            if (child->getContentBias() == Orientation::HORIZONTAL)
                return Orientation::HORIZONTAL;
        return std::nullopt;
    }

    double GridPane::computeMinWidth(double) const { return snappedLeftInset() + total(tracks(cells(), true, {}), snapSpace(getHgap()), true) + snappedRightInset(); }
    double GridPane::computePrefWidth(double) const { return snappedLeftInset() + total(tracks(cells(), true, {}), snapSpace(getHgap()), false) + snappedRightInset(); }
    double GridPane::computeMinHeight(double width) const
    {
        const auto all = cells();
        return snappedTopInset() + total(tracks(all, false, width < 0 ? std::vector<double>() : columnWidths(all, width)), snapSpace(getVgap()), true) + snappedBottomInset();
    }
    double GridPane::computePrefHeight(double width) const
    {
        const auto all = cells();
        return snappedTopInset() + total(tracks(all, false, width < 0 ? std::vector<double>() : columnWidths(all, width)), snapSpace(getVgap()), false) + snappedBottomInset();
    }

    void GridPane::layoutChildren()
    {
        const auto all = cells();
        const double hgap = snapSpace(getHgap()), vgap = snapSpace(getVgap());
        columnSize_ = columnWidths(all, getWidth());
        rowSize_ = sizes(tracks(all, false, columnSize_), innerHeight(), vgap);
        const double freeX = innerWidth() - (columnSize_.empty() ? 0 : sumOf(columnSize_, 0, static_cast<int>(columnSize_.size()), hgap));
        const double freeY = innerHeight() - (rowSize_.empty() ? 0 : sumOf(rowSize_, 0, static_cast<int>(rowSize_.size()), vgap));
        const HPos hpos = getAlignment().getHpos();
        const VPos vpos = getAlignment().getVpos();
        double x = snapPosition(snappedLeftInset() + (hpos == HPos::CENTER ? freeX / 2 : hpos == HPos::RIGHT ? freeX : 0));
        double y = snapPosition(snappedTopInset() + (vpos == VPos::CENTER ? freeY / 2 : vpos == VPos::BOTTOM ? freeY : 0));
        columnX_.clear();
        rowY_.clear();
        for (const double size : columnSize_)
        {
            columnX_.push_back(x);
            x += size + hgap;
        }
        for (const double size : rowSize_)
        {
            rowY_.push_back(y);
            y += size + vgap;
        }
        const auto rowAlignment = [&](const Cell& c) {
            if (const auto own = getValignment(*c.node))
                return *own;
            return c.row < rows_.size() ? rows_.get(c.row)->getValignment().value_or(VPos::CENTER) : VPos::CENTER;
        };
        std::vector<double> baselines(rowSize_.size(), 0.0);
        for (const Cell& c : all)
            if (rowAlignment(c) == VPos::BASELINE)
            {
                const double offset = c.node->getBaselineOffset();
                double& baseline = baselines[static_cast<std::size_t>(c.row)];
                baseline = std::max(baseline, c.margin.getTop() + (offset == BASELINE_OFFSET_SAME_AS_HEIGHT ? c.node->prefHeight(-1) : offset));
            }
        for (const Cell& c : all)
        {
            const auto* column = c.column < columns_.size() ? columns_.get(c.column).get() : nullptr;
            const auto* row = c.row < rows_.size() ? rows_.get(c.row).get() : nullptr;
            const HPos h = getHalignment(*c.node).value_or(column != nullptr ? column->getHalignment().value_or(HPos::LEFT) : HPos::LEFT);
            const VPos v = rowAlignment(c);
            const bool fillWidth = isFillWidth(*c.node).value_or(column == nullptr || column->isFillWidth());
            const bool fillHeight = isFillHeight(*c.node).value_or(row == nullptr || row->isFillHeight()) && v != VPos::BASELINE;
            layoutInArea(*c.node, columnX_[static_cast<std::size_t>(c.column)], rowY_[static_cast<std::size_t>(c.row)], sumOf(columnSize_, c.column, c.columnSpan, hgap),
                         sumOf(rowSize_, c.row, c.rowSpan, vgap), baselines[static_cast<std::size_t>(c.row)], c.margin, fillWidth, fillHeight, h, v, isSnapToPixel());
        }
        placeGridLines();
    }

    geometry::Bounds GridPane::getCellBounds(int columnIndex, int rowIndex) const
    {
        const auto column = static_cast<std::size_t>(columnIndex), row = static_cast<std::size_t>(rowIndex);
        if (columnIndex < 0 || rowIndex < 0 || column >= columnX_.size() || row >= rowY_.size())
            return {0, 0, 0, 0};
        return {columnX_[column], rowY_[row], columnSize_[column], rowSize_[row]};
    }

    // JavaFX 21 (tools/javafx-probes/GridLinesLab): the grid lines are lines of 0x1e1e1e, 1 wide, on the edges of the cells, in
    // a group that is not managed; the group is among the children while they are shown.
    void GridPane::gridLinesChanged()
    {
        if (isGridLinesVisible() && !gridLines_)
        {
            gridLines_ = std::make_shared<Group>();
            gridLines_->setManaged(false);
            gridLinesAt_.clear();
            getChildren().add(gridLines_);
        }
        else if (!isGridLinesVisible() && gridLines_)
        {
            getChildren().remove(gridLines_);
            gridLines_.reset();
        }
        requestLayout();
    }

    void GridPane::placeGridLines()
    {
        if (!gridLines_)
            return;
        std::vector<double> at;
        if (!columnX_.empty() && !rowY_.empty())
        {
            const double top = rowY_.front(), bottom = rowY_.back() + rowSize_.back(), left = columnX_.front(), right = columnX_.back() + columnSize_.back();
            for (std::size_t i = 0; i < columnX_.size(); ++i)
                for (const double x : {columnX_[i], columnX_[i] + columnSize_[i]})
                    at.insert(at.end(), {x, top, x, bottom});
            for (std::size_t i = 0; i < rowY_.size(); ++i)
                for (const double y : {rowY_[i], rowY_[i] + rowSize_[i]})
                    at.insert(at.end(), {left, y, right, y});
        }
        if (at == gridLinesAt_)
            return;
        gridLinesAt_ = at;
        std::vector<NodePtr> lines;
        for (std::size_t i = 0; i + 3 < at.size(); i += 4)
        {
            auto line = std::make_shared<shape::Line>(at[i], at[i + 1], at[i + 2], at[i + 3]);
            line->setStroke(paint::Color::rgb(30, 30, 30));
            line->setStrokeDashOffset(3); // as JavaFX 21 tells it
            lines.push_back(std::move(line));
        }
        gridLines_->getChildren().setAll(std::move(lines));
    }
}
