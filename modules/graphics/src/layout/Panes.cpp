// SPDX-License-Identifier: MIT
#include <algorithm>
#include <cmath>

#include "CNAUI/scene/layout/AnchorPane.hpp"
#include "CNAUI/scene/layout/FlowPane.hpp"
#include "CNAUI/scene/layout/TilePane.hpp"

namespace cnaui::scene::layout
{
    using geometry::HPos;
    using geometry::Insets;
    using geometry::Orientation;
    using geometry::Pos;
    using geometry::VPos;

    namespace
    {
        template <typename T>
        std::any toAny(const std::optional<T>& value)
        {
            return value ? std::any(*value) : std::any();
        }
        constexpr const char *anchorTop = "pane-top-anchor", *anchorRight = "pane-right-anchor", *anchorBottom = "pane-bottom-anchor", *anchorLeft = "pane-left-anchor";
        constexpr const char *flowMargin = "flowpane-margin", *tileMargin = "tilepane-margin", *tileAlignmentKey = "tilepane-alignment";
        Insets marginOf(const Node& child, const char* key) { return detail_layout::constraint<Insets>(child, key).value_or(Insets()); }
        std::optional<double> anchor(const Node& child, const char* key) { return detail_layout::constraint<double>(child, key); }
        double hoffset(double free, HPos pos) { return pos == HPos::CENTER ? free / 2 : pos == HPos::RIGHT ? free : 0; }
        double voffset(double free, VPos pos) { return pos == VPos::CENTER ? free / 2 : pos == VPos::BOTTOM ? free : 0; }
    }

    // ---- AnchorPane ---------------------------------------------------------------------------

    void AnchorPane::setTopAnchor(NodeRef child, std::optional<double> distance) { detail_layout::setConstraint(*child, anchorTop, toAny(distance)); }
    void AnchorPane::setRightAnchor(NodeRef child, std::optional<double> distance) { detail_layout::setConstraint(*child, anchorRight, toAny(distance)); }
    void AnchorPane::setBottomAnchor(NodeRef child, std::optional<double> distance) { detail_layout::setConstraint(*child, anchorBottom, toAny(distance)); }
    void AnchorPane::setLeftAnchor(NodeRef child, std::optional<double> distance) { detail_layout::setConstraint(*child, anchorLeft, toAny(distance)); }
    std::optional<double> AnchorPane::getTopAnchor(NodeRef child) { return anchor(*child, anchorTop); }
    std::optional<double> AnchorPane::getRightAnchor(NodeRef child) { return anchor(*child, anchorRight); }
    std::optional<double> AnchorPane::getBottomAnchor(NodeRef child) { return anchor(*child, anchorBottom); }
    std::optional<double> AnchorPane::getLeftAnchor(NodeRef child) { return anchor(*child, anchorLeft); }
    void AnchorPane::clearConstraints(NodeRef child)
    {
        for (const char* key : {anchorTop, anchorRight, anchorBottom, anchorLeft})
            detail_layout::setConstraint(*child, key, {});
    }

    double AnchorPane::widthOf(bool minimum) const
    {
        double result = 0;
        for (const Node* child : getManagedChildren())
        {
            const auto left = anchor(*child, anchorLeft), right = anchor(*child, anchorRight);
            const double offset = left ? snapSpace(*left) : right ? 0 : child->getLayoutX() + child->getLayoutBounds().getMinX(); // anchors are rounded, as in JavaFX
            // A child stretched between two anchors can shrink, any other keeps its size.
            const double width = minimum && left && right ? child->minWidth(-1) : bounded(child->prefWidth(-1), child->minWidth(-1), child->maxWidth(-1));
            result = std::max(result, offset + std::ceil(width - 1e-6) + snapSpace(right.value_or(0)));
        }
        return snappedLeftInset() + result + snappedRightInset();
    }

    double AnchorPane::heightOf(bool minimum) const
    {
        double result = 0;
        for (const Node* child : getManagedChildren())
        {
            const auto top = anchor(*child, anchorTop), bottom = anchor(*child, anchorBottom);
            const double offset = top ? snapSpace(*top) : bottom ? 0 : child->getLayoutY() + child->getLayoutBounds().getMinY();
            const double height = minimum && top && bottom ? child->minHeight(-1) : bounded(child->prefHeight(-1), child->minHeight(-1), child->maxHeight(-1));
            result = std::max(result, offset + std::ceil(height - 1e-6) + snapSpace(bottom.value_or(0)));
        }
        return snappedTopInset() + result + snappedBottomInset();
    }

    void AnchorPane::layoutChildren()
    {
        const double x0 = snappedLeftInset(), y0 = snappedTopInset(), w = getWidth(), h = getHeight();
        for (Node* child : getManagedChildren())
        {
            auto left = anchor(*child, anchorLeft), right = anchor(*child, anchorRight), top = anchor(*child, anchorTop), bottom = anchor(*child, anchorBottom);
            for (auto* distance : {&left, &right, &top, &bottom}) // to whole pixels, as in JavaFX
                if (*distance)
                    *distance = snapSpace(**distance);
            if (child->isResizable())
            {
                double cw = -1, ch = -1;
                if (left && right)
                    cw = w - x0 - snappedRightInset() - *left - *right;
                if (top && bottom)
                    ch = h - y0 - snappedBottomInset() - *top - *bottom;
                const bool vertical = child->getContentBias() == Orientation::VERTICAL;
                if (vertical && ch < 0)
                    ch = child->prefHeight(-1);
                if (cw < 0)
                    cw = child->prefWidth(vertical ? ch : -1);
                cw = bounded(cw, child->minWidth(-1), child->maxWidth(-1));
                const double given = child->getContentBias() == Orientation::HORIZONTAL ? cw : -1;
                if (ch < 0)
                    ch = child->prefHeight(given);
                child->resize(snapSize(cw), snapSize(bounded(ch, child->minHeight(given), child->maxHeight(given))));
            }
            const Bounds& b = child->getLayoutBounds();
            const double x = left ? x0 + *left : right ? w - snappedRightInset() - *right - b.getWidth() : child->getLayoutX() + b.getMinX();
            const double y = top ? y0 + *top : bottom ? h - snappedBottomInset() - *bottom - b.getHeight() : child->getLayoutY() + b.getMinY();
            child->relocate(x, y);
        }
    }

    // ---- FlowPane -----------------------------------------------------------------------------

    FlowPane::FlowPane(Orientation orientation, double hgap, double vgap)
        : orientation_(this, this, "orientation", "-fx-orientation", Orientation::HORIZONTAL, [this] { requestLayout(); }),
          hgap_(this, this, "hgap", "-fx-hgap", 0.0, [this] { requestLayout(); }), vgap_(this, this, "vgap", "-fx-vgap", 0.0, [this] { requestLayout(); }),
          prefWrapLength_(this, "prefWrapLength", 400.0, [this] { requestLayout(); }), alignment_(this, this, "alignment", "-fx-alignment", Pos::TOP_LEFT, [this] { requestLayout(); }),
          columnHalignment_(this, this, "columnHalignment", "-fx-column-halignment", HPos::LEFT, [this] { requestLayout(); }),
          rowValignment_(this, this, "rowValignment", "-fx-row-valignment", VPos::CENTER, [this] { requestLayout(); })
    {
        css::setInitial(orientationProperty(), orientation);
        css::setInitial(hgapProperty(), hgap);
        css::setInitial(vgapProperty(), vgap);
    }
    void FlowPane::setMargin(NodeRef child, std::optional<Insets> margin) { detail_layout::setConstraint(*child, flowMargin, toAny(margin)); }
    std::optional<Insets> FlowPane::getMargin(NodeRef child) { return detail_layout::constraint<Insets>(*child, flowMargin); }
    void FlowPane::clearConstraints(NodeRef child) { setMargin(child, {}); }

    std::vector<FlowPane::Run> FlowPane::runs(double wrapAt) const
    {
        std::vector<Run> result;
        const bool h = horizontal();
        const double gap = snapSpace(h ? getHgap() : getVgap());
        const bool baseline = h && getRowValignment() == VPos::BASELINE;
        double below = 0;
        for (Node* child : getManagedChildren())
        {
            const Insets m = marginOf(*child, flowMargin);
            const double w = areaPrefWidth(*child, m), height = areaPrefHeight(*child, m);
            const double length = h ? w : height, breadth = h ? height : w;
            if (result.empty() || (!result.back().children.empty() && result.back().length + gap + length > wrapAt))
            {
                result.emplace_back();
                below = 0;
            }
            Run& run = result.back();
            const double at = run.children.empty() ? 0 : run.length + gap;
            run.children.push_back(child);
            run.areas.emplace_back(h ? at : 0, h ? 0 : at, w, height);
            run.length = at + length;
            if (baseline)
            {
                const double offset = child->getBaselineOffset();
                const double above = offset == BASELINE_OFFSET_SAME_AS_HEIGHT ? height - m.getBottom() : m.getTop() + offset;
                run.baseline = std::max(run.baseline, above);
                below = std::max(below, height - above);
                run.breadth = run.baseline + below;
            }
            else
                run.breadth = std::max(run.breadth, breadth);
        }
        return result;
    }

    double FlowPane::breadthOf(const std::vector<Run>& runs) const
    {
        double result = 0;
        for (const auto& run : runs)
            result += run.breadth;
        const double gap = snapSpace(horizontal() ? getVgap() : getHgap());
        return result + (runs.empty() ? 0 : gap * static_cast<double>(runs.size() - 1));
    }

    double FlowPane::computeMinWidth(double height) const
    {
        if (!horizontal())
            return computePrefWidth(height);
        double result = 0;
        for (const Node* child : getManagedChildren())
            result = std::max(result, areaPrefWidth(*child, marginOf(*child, flowMargin)));
        return getInsets().getLeft() + result + getInsets().getRight();
    }
    double FlowPane::computeMinHeight(double width) const
    {
        if (horizontal())
            return computePrefHeight(width);
        double result = 0;
        for (const Node* child : getManagedChildren())
            result = std::max(result, areaPrefHeight(*child, marginOf(*child, flowMargin)));
        return getInsets().getTop() + result + getInsets().getBottom();
    }
    double FlowPane::computePrefWidth(double height) const
    {
        double result = 0;
        if (horizontal())
            result = getPrefWrapLength(); // as in JavaFX, however little there is to show
        else
            result = breadthOf(runs(height < 0 ? getPrefWrapLength() : height - getInsets().getTop() - getInsets().getBottom()));
        return getInsets().getLeft() + result + getInsets().getRight();
    }
    double FlowPane::computePrefHeight(double width) const
    {
        double result = 0;
        if (horizontal())
            result = breadthOf(runs(width < 0 ? getPrefWrapLength() : width - getInsets().getLeft() - getInsets().getRight()));
        else
            result = getPrefWrapLength();
        return getInsets().getTop() + result + getInsets().getBottom();
    }

    void FlowPane::layoutChildren()
    {
        const bool h = horizontal();
        const double w = innerWidth(), height = innerHeight();
        const auto lines = runs(h ? w : height);
        const HPos hpos = getAlignment().getHpos();
        const VPos vpos = getAlignment().getVpos();
        const double breadth = breadthOf(lines);
        double at = h ? snappedTopInset() + voffset(height - breadth, vpos) : snappedLeftInset() + hoffset(w - breadth, hpos);
        for (const auto& run : lines)
        {
            const double start = h ? snappedLeftInset() + hoffset(w - run.length, hpos) : snappedTopInset() + voffset(height - run.length, vpos);
            for (std::size_t i = 0; i < run.children.size(); ++i)
            {
                const Bounds& area = run.areas[i];
                Node& child = *run.children[i];
                if (h)
                    layoutInArea(child, start + area.getMinX(), at, area.getWidth(), run.breadth, run.baseline, marginOf(child, flowMargin), true, true, HPos::LEFT, getRowValignment(), isSnapToPixel()); // as high as its row, if it may
                else
                    layoutInArea(child, at, start + area.getMinY(), run.breadth, area.getHeight(), 0, marginOf(child, flowMargin), true, true, getColumnHalignment(), VPos::TOP, isSnapToPixel());
            }
            at += run.breadth + snapSpace(h ? getVgap() : getHgap());
        }
    }

    // ---- TilePane -----------------------------------------------------------------------------

    TilePane::TilePane(Orientation orientation, double hgap, double vgap)
        : orientation_(this, this, "orientation", "-fx-orientation", Orientation::HORIZONTAL, [this] { requestLayout(); }),
          prefColumns_(this, this, "prefColumns", "-fx-pref-columns", 5, [this] { requestLayout(); }), prefRows_(this, this, "prefRows", "-fx-pref-rows", 5, [this] { requestLayout(); }),
          prefTileWidth_(this, this, "prefTileWidth", "-fx-pref-tile-width", USE_COMPUTED_SIZE, [this] { requestLayout(); }),
          prefTileHeight_(this, this, "prefTileHeight", "-fx-pref-tile-height", USE_COMPUTED_SIZE, [this] { requestLayout(); }),
          hgap_(this, this, "hgap", "-fx-hgap", 0.0, [this] { requestLayout(); }), vgap_(this, this, "vgap", "-fx-vgap", 0.0, [this] { requestLayout(); }),
          alignment_(this, this, "alignment", "-fx-alignment", Pos::TOP_LEFT, [this] { requestLayout(); }),
          tileAlignment_(this, this, "tileAlignment", "-fx-tile-alignment", Pos::CENTER, [this] { requestLayout(); })
    {
        css::setInitial(orientationProperty(), orientation);
        css::setInitial(hgapProperty(), hgap);
        css::setInitial(vgapProperty(), vgap);
    }
    void TilePane::setAlignment(NodeRef child, std::optional<Pos> alignment) { detail_layout::setConstraint(*child, tileAlignmentKey, toAny(alignment)); }
    std::optional<Pos> TilePane::getAlignment(NodeRef child) { return detail_layout::constraint<Pos>(*child, tileAlignmentKey); }
    void TilePane::setMargin(NodeRef child, std::optional<Insets> margin) { detail_layout::setConstraint(*child, tileMargin, toAny(margin)); }
    std::optional<Insets> TilePane::getMargin(NodeRef child) { return detail_layout::constraint<Insets>(*child, tileMargin); }
    void TilePane::clearConstraints(NodeRef child)
    {
        setAlignment(child, {});
        setMargin(child, {});
    }

    double TilePane::getTileWidth() const
    {
        if (getPrefTileWidth() != USE_COMPUTED_SIZE)
            return snapSize(getPrefTileWidth());
        double result = 0;
        for (const Node* child : getManagedChildren())
            result = std::max(result, areaPrefWidth(*child, marginOf(*child, tileMargin)));
        return result;
    }
    double TilePane::getTileHeight() const
    {
        if (getPrefTileHeight() != USE_COMPUTED_SIZE)
            return snapSize(getPrefTileHeight());
        double result = 0;
        const double width = getTileWidth();
        for (const Node* child : getManagedChildren())
            result = std::max(result, areaPrefHeight(*child, marginOf(*child, tileMargin), width));
        return result;
    }

    namespace
    {
        int fitting(double space, double tile, double gap) { return tile + gap <= 0 ? 1 : std::max(1, static_cast<int>(std::floor((space + gap + 1e-6) / (tile + gap)))); }
        int needed(int count, int perLine) { return (count + perLine - 1) / perLine; }
        double extent(int count, double tile, double gap) { return count <= 0 ? 0 : count * tile + (count - 1) * gap; }
    }

    double TilePane::computeMinWidth(double height) const { return horizontal() ? getInsets().getLeft() + getTileWidth() + getInsets().getRight() : computePrefWidth(height); } // the insets as they are, as in JavaFX
    double TilePane::computeMinHeight(double width) const { return horizontal() ? computePrefHeight(width) : snappedTopInset() + getTileHeight() + snappedBottomInset(); }
    double TilePane::computePrefWidth(double height) const
    {
        const int count = static_cast<int>(getManagedChildren().size());
        int columns = getPrefColumns();
        if (!horizontal())
            columns = needed(count, height < 0 ? std::max(1, getPrefRows()) : fitting(height - snappedTopInset() - snappedBottomInset(), getTileHeight(), snapSpace(getVgap())));
        return snappedLeftInset() + extent(columns, getTileWidth(), snapSpace(getHgap())) + snappedRightInset();
    }
    double TilePane::computePrefHeight(double width) const
    {
        const int count = static_cast<int>(getManagedChildren().size());
        int rows = getPrefRows();
        if (horizontal())
            rows = needed(count, width < 0 ? std::max(1, getPrefColumns()) : fitting(width - snappedLeftInset() - snappedRightInset(), getTileWidth(), snapSpace(getHgap())));
        return snappedTopInset() + extent(rows, getTileHeight(), snapSpace(getVgap())) + snappedBottomInset();
    }

    void TilePane::layoutChildren()
    {
        const auto children = getManagedChildren();
        const int count = static_cast<int>(children.size());
        if (count == 0)
            return;
        const double tileW = getTileWidth(), tileH = getTileHeight(), hgap = snapSpace(getHgap()), vgap = snapSpace(getVgap());
        tileWidth_.store(tileW);
        tileHeight_.store(tileH);
        const bool h = horizontal();
        const int perLine = std::min(count, h ? fitting(innerWidth(), tileW, hgap) : fitting(innerHeight(), tileH, vgap));
        const int lines = needed(count, perLine);
        const int columns = h ? perLine : lines, rows = h ? lines : perLine;
        const double x0 = snappedLeftInset() + hoffset(innerWidth() - extent(columns, tileW, hgap), getAlignment().getHpos());
        const double y0 = snappedTopInset() + voffset(innerHeight() - extent(rows, tileH, vgap), getAlignment().getVpos());
        for (int i = 0; i < count; ++i)
        {
            Node& child = *children[static_cast<std::size_t>(i)];
            const int column = h ? i % perLine : i / perLine, row = h ? i / perLine : i % perLine;
            const Pos pos = getAlignment(child).value_or(getTileAlignment());
            layoutInArea(child, x0 + column * (tileW + hgap), y0 + row * (tileH + vgap), tileW, tileH, tileH, marginOf(child, tileMargin), true, true, pos.getHpos(), pos.getVpos(), isSnapToPixel());
        }
    }
}
