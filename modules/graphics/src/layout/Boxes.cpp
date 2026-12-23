// SPDX-License-Identifier: MIT
#include <algorithm>

#include "CNAUI/scene/layout/BorderPane.hpp"
#include "CNAUI/scene/layout/HBox.hpp"
#include "CNAUI/scene/layout/StackPane.hpp"
#include "CNAUI/scene/layout/VBox.hpp"
#include "Distribute.hpp"

namespace cnaui::scene::layout
{
    using geometry::HPos;
    using geometry::Insets;
    using geometry::Orientation;
    using geometry::Pos;
    using geometry::VPos;

    namespace detail_layout
    {
        void setConstraint(Node& node, const char* key, std::any value)
        {
            if (value.has_value())
                node.getProperties()[key] = std::move(value);
            else
                node.getProperties().erase(key);
            if (auto* parent = node.getParent())
                parent->requestLayout();
        }

        LinePane::LinePane(bool horizontal, const char* fillName, const char* fillCss)
            : spacing_(this, this, "spacing", "-fx-spacing", 0.0, [this] { requestLayout(); }), alignment_(this, this, "alignment", "-fx-alignment", Pos::TOP_LEFT, [this] { requestLayout(); }),
              fill_(this, this, fillName, fillCss, true, [this] { requestLayout(); }), horizontal_(horizontal)
        {
        }
    }

    namespace
    {
        template <typename T>
        std::any toAny(const std::optional<T>& value)
        {
            return value ? std::any(*value) : std::any();
        }
        constexpr const char* hgrowKey[] = {"hbox-hgrow", "vbox-vgrow"};
        constexpr const char* marginKey[] = {"hbox-margin", "vbox-margin"};
        constexpr const char *stackAlignment = "stackpane-alignment", *stackMargin = "stackpane-margin";
        constexpr const char *borderAlignment = "borderpane-alignment", *borderMargin = "borderpane-margin";

        Insets marginOf(const Node& child, const char* key) { return detail_layout::constraint<Insets>(child, key).value_or(Insets()); }

        std::optional<Orientation> firstBias(const std::vector<Node*>& children)
        {
            std::optional<Orientation> result;
            for (const Node* child : children)
                if (const auto bias = child->getContentBias())
                {
                    if (*bias == Orientation::HORIZONTAL)
                        return bias;
                    result = bias;
                }
            return result;
        }

        double commonBaseline(const std::vector<Node*>& children, const char* key)
        {
            double result = 0;
            for (const Node* child : children)
            {
                const double offset = child->getBaselineOffset();
                result = std::max(result, marginOf(*child, key).getTop() + (offset == Node::BASELINE_OFFSET_SAME_AS_HEIGHT ? child->prefHeight(-1) : offset));
            }
            return result;
        }
    }

    // ---- HBox and VBox ------------------------------------------------------------------------

    namespace detail_layout
    {
        std::optional<Orientation> LinePane::getContentBias() const { return firstBias(getManagedChildren()); }

        double LinePane::getBaselineOffset() const
        {
            const auto children = getManagedChildren();
            if (children.empty())
                return BASELINE_OFFSET_SAME_AS_HEIGHT;
            if (horizontal_ && getAlignment().getVpos() == VPos::BASELINE)
                return snappedTopInset() + commonBaseline(children, marginKey[0]);
            return Pane::getBaselineOffset();
        }

        double LinePane::areaMain(const Node& child, double cross, bool minimum) const
        {
            const Insets m = marginOf(child, marginKey[horizontal_ ? 0 : 1]);
            if (horizontal_)
                return minimum ? areaMinWidth(child, m, cross, fill_.get()) : areaPrefWidth(child, m, cross, fill_.get());
            return minimum ? areaMinHeight(child, m, cross, fill_.get()) : areaPrefHeight(child, m, cross, fill_.get());
        }

        std::vector<double> LinePane::mainSizes(const std::vector<Node*>& children, double available, double cross) const
        {
            std::vector<double> sizes;
            double used = gaps(children.size());
            for (const Node* child : children)
            {
                sizes.push_back(areaMain(*child, cross, false));
                used += sizes.back();
            }
            double extra = available - used;
            if (extra < 0)
            {
                std::vector<std::size_t> all(children.size());
                for (std::size_t i = 0; i < all.size(); ++i)
                    all[i] = i;
                distribute(sizes, all, extra, [&](std::size_t i) { return areaMain(*children[i], cross, true); });
                return sizes;
            }
            for (const Priority priority : {Priority::ALWAYS, Priority::SOMETIMES})
            {
                std::vector<std::size_t> growing;
                for (std::size_t i = 0; i < children.size(); ++i)
                    if (constraint<Priority>(*children[i], hgrowKey[horizontal_ ? 0 : 1]) == priority)
                        growing.push_back(i);
                extra = distribute(sizes, growing, extra, [&](std::size_t i) {
                    const Insets m = marginOf(*children[i], marginKey[horizontal_ ? 0 : 1]);
                    return horizontal_ ? areaMaxWidth(*children[i], m, cross) : areaMaxHeight(*children[i], m, cross);
                });
            }
            return sizes;
        }

        double LinePane::size(bool ofWidth, double other, bool minimum) const
        {
            const auto children = getManagedChildren();
            const double insetsAcross = ofWidth ? snappedTopInset() + snappedBottomInset() : snappedLeftInset() + snappedRightInset();
            const double insets = ofWidth ? snappedLeftInset() + snappedRightInset() : snappedTopInset() + snappedBottomInset();
            const double inner = other < 0 ? -1 : std::max(0.0, other - insetsAcross);
            const char* key = marginKey[horizontal_ ? 0 : 1];
            double result = 0;
            if (ofWidth == horizontal_)
            {
                for (const Node* child : children)
                    result += areaMain(*child, inner, minimum);
                return insets + result + gaps(children.size());
            }
            // Across the line. When its length is given the children may need it to know their size.
            std::vector<double> lengths;
            if (inner >= 0 && getContentBias() == (horizontal_ ? Orientation::HORIZONTAL : Orientation::VERTICAL))
                lengths = mainSizes(children, inner, -1);
            for (std::size_t i = 0; i < children.size(); ++i)
            {
                const Insets m = marginOf(*children[i], key);
                const double length = lengths.empty() ? -1 : lengths[i];
                result = std::max(result, horizontal_ ? minimum ? areaMinHeight(*children[i], m, length) : areaPrefHeight(*children[i], m, length)
                                          : minimum   ? areaMinWidth(*children[i], m, length)
                                                      : areaPrefWidth(*children[i], m, length));
            }
            return insets + result;
        }

        void LinePane::layoutChildren()
        {
            const auto children = getManagedChildren();
            const double left = snappedLeftInset(), top = snappedTopInset(), w = std::max(0.0, innerWidth()), h = std::max(0.0, innerHeight());
            const HPos hpos = getAlignment().getHpos();
            const VPos vpos = getAlignment().getVpos();
            const double available = horizontal_ ? w : h, cross = horizontal_ ? h : w;
            const auto sizes = mainSizes(children, available, cross);
            double length = gaps(children.size());
            for (const double size : sizes)
                length += size;
            const double free = available - length;
            double at = horizontal_ ? left + (hpos == HPos::CENTER ? free / 2 : hpos == HPos::RIGHT ? free : 0)
                                    : top + (vpos == VPos::CENTER ? free / 2 : vpos == VPos::BOTTOM ? free : 0);
            at = snapPosition(at);
            const bool onBaseline = horizontal_ && vpos == VPos::BASELINE;
            const double baseline = onBaseline ? commonBaseline(children, marginKey[0]) : 0;
            for (std::size_t i = 0; i < children.size(); ++i)
            {
                const Insets m = marginOf(*children[i], marginKey[horizontal_ ? 0 : 1]);
                if (horizontal_)
                    layoutInArea(*children[i], at, top, sizes[i], h, baseline, m, true, fill_.get() && !onBaseline, hpos, vpos, isSnapToPixel());
                else
                    layoutInArea(*children[i], left, at, w, sizes[i], 0, m, fill_.get(), true, hpos, vpos, isSnapToPixel());
                at += sizes[i] + snapSpace(getSpacing());
            }
        }
    }

    void HBox::setHgrow(NodeRef child, std::optional<Priority> priority) { detail_layout::setConstraint(*child, hgrowKey[0], toAny(priority)); }
    std::optional<Priority> HBox::getHgrow(NodeRef child) { return detail_layout::constraint<Priority>(*child, hgrowKey[0]); }
    void HBox::setMargin(NodeRef child, std::optional<Insets> margin) { detail_layout::setConstraint(*child, marginKey[0], toAny(margin)); }
    std::optional<Insets> HBox::getMargin(NodeRef child) { return detail_layout::constraint<Insets>(*child, marginKey[0]); }
    void HBox::clearConstraints(NodeRef child)
    {
        setHgrow(child, {});
        setMargin(child, {});
    }
    void VBox::setVgrow(NodeRef child, std::optional<Priority> priority) { detail_layout::setConstraint(*child, hgrowKey[1], toAny(priority)); }
    std::optional<Priority> VBox::getVgrow(NodeRef child) { return detail_layout::constraint<Priority>(*child, hgrowKey[1]); }
    void VBox::setMargin(NodeRef child, std::optional<Insets> margin) { detail_layout::setConstraint(*child, marginKey[1], toAny(margin)); }
    std::optional<Insets> VBox::getMargin(NodeRef child) { return detail_layout::constraint<Insets>(*child, marginKey[1]); }
    void VBox::clearConstraints(NodeRef child)
    {
        setVgrow(child, {});
        setMargin(child, {});
    }

    // ---- StackPane ----------------------------------------------------------------------------

    StackPane::StackPane() : alignment_(this, this, "alignment", "-fx-alignment", Pos::CENTER, [this] { requestLayout(); }) {}
    void StackPane::setAlignment(NodeRef child, std::optional<Pos> alignment) { detail_layout::setConstraint(*child, stackAlignment, toAny(alignment)); }
    std::optional<Pos> StackPane::getAlignment(NodeRef child) { return detail_layout::constraint<Pos>(*child, stackAlignment); }
    void StackPane::setMargin(NodeRef child, std::optional<Insets> margin) { detail_layout::setConstraint(*child, stackMargin, toAny(margin)); }
    std::optional<Insets> StackPane::getMargin(NodeRef child) { return detail_layout::constraint<Insets>(*child, stackMargin); }
    void StackPane::clearConstraints(NodeRef child)
    {
        setAlignment(child, {});
        setMargin(child, {});
    }
    std::optional<Orientation> StackPane::getContentBias() const { return firstBias(getManagedChildren()); }

    // As measured in JavaFX 21 (SnapLab.java among the probes) a StackPane and a BorderPane count their insets as they are
    // when they tell their sizes; the boxes, the grid and the anchor pane round them to whole pixels.
    double StackPane::computeMinWidth(double height) const
    {
        double result = 0;
        const double inner = height < 0 ? -1 : height - getInsets().getTop() - getInsets().getBottom();
        for (const Node* child : getManagedChildren())
            result = std::max(result, areaMinWidth(*child, marginOf(*child, stackMargin), inner));
        return getInsets().getLeft() + result + getInsets().getRight();
    }
    double StackPane::computePrefWidth(double height) const
    {
        double result = 0;
        const double inner = height < 0 ? -1 : height - getInsets().getTop() - getInsets().getBottom();
        for (const Node* child : getManagedChildren())
            result = std::max(result, areaPrefWidth(*child, marginOf(*child, stackMargin), inner));
        return getInsets().getLeft() + result + getInsets().getRight();
    }
    double StackPane::computeMinHeight(double width) const
    {
        double result = 0;
        const double inner = width < 0 ? -1 : width - getInsets().getLeft() - getInsets().getRight();
        for (const Node* child : getManagedChildren())
            result = std::max(result, areaMinHeight(*child, marginOf(*child, stackMargin), inner));
        return getInsets().getTop() + result + getInsets().getBottom();
    }
    double StackPane::computePrefHeight(double width) const
    {
        double result = 0;
        const double inner = width < 0 ? -1 : width - getInsets().getLeft() - getInsets().getRight();
        for (const Node* child : getManagedChildren())
            result = std::max(result, areaPrefHeight(*child, marginOf(*child, stackMargin), inner));
        return getInsets().getTop() + result + getInsets().getBottom();
    }

    void StackPane::layoutChildren()
    {
        const auto children = getManagedChildren();
        const double baseline = commonBaseline(children, stackMargin);
        for (Node* child : children)
        {
            const Pos pos = getAlignment(*child).value_or(getAlignment());
            // As measured in JavaFX: the room is what the insets leave as they are, the place is the rounded inset.
            const auto& insets = getInsets();
            layoutInArea(*child, snappedLeftInset(), snappedTopInset(), getWidth() - insets.getLeft() - insets.getRight(), getHeight() - insets.getTop() - insets.getBottom(), baseline, marginOf(*child, stackMargin), true, true, pos.getHpos(), pos.getVpos(), isSnapToPixel());
        }
    }

    // ---- BorderPane ---------------------------------------------------------------------------

    BorderPane::BorderPane() : center_(*this, "center"), top_(*this, "top"), right_(*this, "right"), bottom_(*this, "bottom"), left_(*this, "left") {}
    BorderPane::BorderPane(NodePtr center, NodePtr top, NodePtr right, NodePtr bottom, NodePtr left) : BorderPane()
    {
        setCenter(std::move(center));
        setTop(std::move(top));
        setRight(std::move(right));
        setBottom(std::move(bottom));
        setLeft(std::move(left));
    }
    BorderPane::~BorderPane() { replacing_ = true; }

    void BorderPane::Place::invalidated()
    {
        const NodePtr next = getValue();
        if (next == current_)
            return;
        const NodePtr old = std::exchange(current_, next);
        const bool outer = std::exchange(pane_.replacing_, true);
        try
        {
            if (old)
                pane_.getChildren().remove(old);
            if (next)
                pane_.getChildren().add(next);
        }
        catch (...)
        {
            pane_.replacing_ = outer;
            throw;
        }
        pane_.replacing_ = outer;
        pane_.childrenChanged();
    }

    void BorderPane::childrenChanged()
    {
        if (replacing_)
            return;
        // A child that was moved elsewhere leaves its place empty.
        for (Place* place : {&center_, &top_, &right_, &bottom_, &left_})
            if (place->get() && !getChildren().contains(place->get()) && !place->isBound())
                place->set(nullptr);
    }

    void BorderPane::setAlignment(NodeRef child, std::optional<Pos> alignment) { detail_layout::setConstraint(*child, borderAlignment, toAny(alignment)); }
    std::optional<Pos> BorderPane::getAlignment(NodeRef child) { return detail_layout::constraint<Pos>(*child, borderAlignment); }
    void BorderPane::setMargin(NodeRef child, std::optional<Insets> margin) { detail_layout::setConstraint(*child, borderMargin, toAny(margin)); }
    std::optional<Insets> BorderPane::getMargin(NodeRef child) { return detail_layout::constraint<Insets>(*child, borderMargin); }
    void BorderPane::clearConstraints(NodeRef child)
    {
        setAlignment(child, {});
        setMargin(child, {});
    }
    std::optional<Orientation> BorderPane::getContentBias() const { return firstBias(getManagedChildren()); }

    double BorderPane::widthOf(double, bool minimum) const
    {
        const auto width = [&](const Place& place, bool useMinimum) {
            const Node* node = place.node();
            const Insets m = node != nullptr ? marginOf(*node, borderMargin) : Insets();
            return node == nullptr ? 0.0 : useMinimum ? areaMinWidth(*node, m) : areaPrefWidth(*node, m);
        };
        // The sides keep their preferred width even in a small pane.
        const double middle = width(left_, false) + width(center_, minimum) + width(right_, false);
        return getInsets().getLeft() + std::max({middle, width(top_, minimum), width(bottom_, minimum)}) + getInsets().getRight();
    }

    double BorderPane::heightOf(double width, bool minimum) const
    {
        const double inner = width < 0 ? -1 : std::max(0.0, width - getInsets().getLeft() - getInsets().getRight());
        const auto height = [&](const Place& place, double given, bool useMinimum) {
            const Node* node = place.node();
            const Insets m = node != nullptr ? marginOf(*node, borderMargin) : Insets();
            return node == nullptr ? 0.0 : useMinimum ? areaMinHeight(*node, m, given) : areaPrefHeight(*node, m, given);
        };
        const auto sideWidth = [&](const Place& place) { return place.node() != nullptr ? areaPrefWidth(*place.node(), marginOf(*place.node(), borderMargin)) : 0.0; };
        const double leftWidth = sideWidth(left_), rightWidth = sideWidth(right_);
        const double centerWidth = inner < 0 ? -1 : std::max(0.0, inner - leftWidth - rightWidth);
        const double middle = std::max({height(left_, inner < 0 ? -1 : leftWidth, minimum), height(center_, centerWidth, minimum), height(right_, inner < 0 ? -1 : rightWidth, minimum)});
        return getInsets().getTop() + height(top_, inner, false) + middle + height(bottom_, inner, false) + getInsets().getBottom();
    }

    void BorderPane::layoutChildren()
    {
        // As measured in JavaFX: the room is what the insets leave as they are, the place is the rounded inset.
        const auto& insets = getInsets();
        double x = snappedLeftInset(), y = snappedTopInset(), w = std::max(0.0, getWidth() - insets.getLeft() - insets.getRight()), h = std::max(0.0, getHeight() - insets.getTop() - insets.getBottom());
        const auto place = [&](Node& child, double ax, double ay, double aw, double ah, Pos fallback) {
            const Pos pos = getAlignment(child).value_or(fallback);
            layoutInArea(child, ax, ay, aw, ah, 0, marginOf(child, borderMargin), true, true, pos.getHpos(), pos.getVpos() == VPos::BASELINE ? VPos::TOP : pos.getVpos(), isSnapToPixel());
        };
        // The middle row gets at least the least size of the center, and what follows it moves out (JavaFX 21,
        // BorderOverflowLab: a center that does not fit reaches out past the right and the bottom edge).
        const auto prefHeightOf = [&](const Place& part, double room) { return part.node() ? std::min(room, areaPrefHeight(*part.node(), marginOf(*part.node(), borderMargin), w)) : 0.0; };
        const double topHeight = prefHeightOf(top_, h), bottomHeight = prefHeightOf(bottom_, h - topHeight);
        Node* center = center_.node();
        const double middleHeight = std::max(h - topHeight - bottomHeight, center ? areaMinHeight(*center, marginOf(*center, borderMargin)) : 0.0);
        const auto prefWidthOf = [&](const Place& part, double room) {
            return part.node() ? std::min(room, areaPrefWidth(*part.node(), marginOf(*part.node(), borderMargin), middleHeight)) : 0.0;
        };
        const double leftWidth = prefWidthOf(left_, w), rightWidth = prefWidthOf(right_, w - leftWidth);
        const double middleWidth = std::max(w - leftWidth - rightWidth, center ? areaMinWidth(*center, marginOf(*center, borderMargin), middleHeight) : 0.0);
        if (Node* node = top_.node())
            place(*node, x, y, w, topHeight, Pos::TOP_LEFT);
        if (Node* node = bottom_.node())
            place(*node, x, y + topHeight + middleHeight, w, bottomHeight, Pos::BOTTOM_LEFT);
        if (Node* node = left_.node())
            place(*node, x, y + topHeight, leftWidth, middleHeight, Pos::TOP_LEFT);
        if (Node* node = right_.node())
            place(*node, x + leftWidth + middleWidth, y + topHeight, rightWidth, middleHeight, Pos::TOP_RIGHT);
        if (center)
            place(*center, x + leftWidth, y + topHeight, middleWidth, middleHeight, Pos::CENTER);
    }
}
