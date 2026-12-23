// SPDX-License-Identifier: MIT
#include <algorithm>
#include <cmath>

#include "CNAUI/detail/AccessibleValues.hpp"
#include "CNAUI/detail/Orientation.hpp"
#include "CNAUI/scene/text/TextFlow.hpp"
#include "CNAUI/detail/text/Unicode.hpp"

namespace cnaui::scene::text
{
    using geometry::VPos;

    Text::Text(const std::string& text)
        : text_(this, "text", text, [this] { textChanged(); }),
          font_(this, this, "font", "-fx-font", text::Font(), css::StyleableProperty<text::Font>::Reader(css::readFont), [this] { textChanged(); }),
          x_(this, "x", 0.0, [this] { placeChanged(); }), y_(this, "y", 0.0, [this] { placeChanged(); }),
          textOrigin_(this, this, "textOrigin", "-fx-text-origin", VPos::BASELINE, [this] { placeChanged(); }), wrappingWidth_(this, "wrappingWidth", 0.0, [this] { textChanged(); }),
          textAlignment_(this, this, "textAlignment", "-fx-text-alignment", text::TextAlignment::LEFT, [this] { textChanged(); }),
          lineSpacing_(this, this, "lineSpacing", "-fx-line-spacing", 0.0, [this] { textChanged(); }), tabSize_(this, this, "tabSize", "-fx-tab-size", 8, [this] { textChanged(); }),
          underline_(this, this, "underline", "-fx-underline", false, [this] { placeChanged(); }), strikethrough_(this, this, "strikethrough", "-fx-strikethrough", false, [this] { placeChanged(); })
    {
        setPickOnBounds(true); // as in JavaFX: the whole box of a text takes the mouse, not only its glyphs
        setAccessibleRole(AccessibleRole::TEXT);
    }
    std::any Text::queryAccessibleAttribute(AccessibleAttribute attribute, const std::vector<std::any>& parameters)
    {
        if (attribute == AccessibleAttribute::TEXT)
            return detail::accessibleText(getAccessibleText().empty() ? getText() : getAccessibleText());
        return Shape::queryAccessibleAttribute(attribute, parameters);
    }

    namespace
    {
        PathElements rectangles(const std::vector<geometry::Bounds>& boxes, double x, double y)
        {
            PathElements result;
            for (const auto& b : boxes)
            {
                const double x0 = x + b.getMinX(), y0 = y + b.getMinY(), x1 = x + b.getMaxX(), y1 = y + b.getMaxY();
                result.push_back(std::make_shared<shape::MoveTo>(x0, y0));
                for (const auto& [px, py] : {std::pair(x1, y0), std::pair(x1, y1), std::pair(x0, y1), std::pair(x0, y0)})
                    result.push_back(std::make_shared<shape::LineTo>(px, py));
            }
            return result;
        }
        PathElements caretLine(const detail::TextLayout& layout, int charIndex, bool leading, double x, double y)
        {
            const int size = static_cast<int>(layout.text().size());
            const int index = std::clamp(charIndex, 0, size);
            const auto b = layout.caret(leading || index == size ? index : detail::nextGrapheme(layout.text(), index));
            return {std::make_shared<shape::MoveTo>(x + b.getMinX(), y + b.getMinY()), std::make_shared<shape::LineTo>(x + b.getMinX(), y + b.getMaxY())};
        }
    }

    PathElements Text::caretShape(int charIndex, bool leading) const
    {
        if (part_)
            return caretLine(*part_->layout, part_->start + std::clamp(charIndex, 0, part_->end - part_->start), leading, 0, 0);
        const auto o = origin();
        return caretLine(layout(), charIndex, leading, o.getX(), o.getY());
    }
    PathElements Text::rangeShape(int start, int end) const
    {
        if (part_)
            return rectangles(part_->layout->range(part_->start + std::max(0, start), std::min(part_->end, part_->start + end)), 0, 0);
        const auto o = origin();
        return rectangles(layout().range(start, end), o.getX(), o.getY());
    }
    PathElements Text::underlineShape(int start, int end) const
    {
        if (part_)
            return rectangles(part_->layout->underline(part_->start + std::max(0, start), std::min(part_->end, part_->start + end)), 0, 0);
        const auto o = origin();
        return rectangles(layout().underline(start, end), o.getX(), o.getY());
    }
    PathElements Text::getSelectionShape() const { return getSelectionStart() >= 0 && getSelectionEnd() > getSelectionStart() ? rangeShape(getSelectionStart(), getSelectionEnd()) : PathElements(); }
    PathElements Text::getCaretShape() const { return getCaretPosition() >= 0 ? caretShape(getCaretPosition(), isCaretBias()) : PathElements(); }

    void Text::textChanged()
    {
        layout_.reset();
        part_.reset(); // the flow lays out again, because the bounds have changed
        placeChanged();
    }
    void Text::placeChanged()
    {
        visual_.reset();
        shapeChanged();
        valuesChanged();
    }
    void Text::valuesChanged()
    {
        if (derived_.selection)
            derived_.selection->set(getSelectionShape());
        if (derived_.caret)
            derived_.caret->set(getCaretShape());
        if (derived_.baseline)
            derived_.baseline->set(getBaselineOffset());
    }
    beans::property::ReadOnlyProperty<PathElements>& Text::selectionShapeProperty()
    {
        if (!derived_.selection)
            derived_.selection = std::make_unique<beans::property::ReadOnlyWrapper<PathElements>>(this, "selectionShape", getSelectionShape());
        return *derived_.selection;
    }
    beans::property::ReadOnlyProperty<PathElements>& Text::caretShapeProperty()
    {
        if (!derived_.caret)
            derived_.caret = std::make_unique<beans::property::ReadOnlyWrapper<PathElements>>(this, "caretShape", getCaretShape());
        return *derived_.caret;
    }
    beans::property::ReadOnlyProperty<double>& Text::baselineOffsetProperty()
    {
        if (!derived_.baseline)
            derived_.baseline = std::make_unique<beans::property::ReadOnlyWrapper<double>>(this, "baselineOffset", getBaselineOffset());
        return *derived_.baseline;
    }

    const detail::TextLayout& Text::layout() const
    {
        if (!layout_)
        {
            detail::TextLayout::Options options;
            options.wrappingWidth = getWrappingWidth();
            options.alignment = detail::visualAlignment(*this, getTextAlignment());
            options.lineSpacing = getLineSpacing();
            options.tabSize = getTabSize();
            layout_.emplace(getText(), getFont(), options);
        }
        return *layout_;
    }

    geometry::Point2D Text::origin() const
    {
        const auto& l = layout();
        double top = 0, height = l.height();
        if (getBoundsType() == TextBoundsType::VISUAL)
        {
            if (!visual_)
                visual_ = l.outline(-1, 0, 0, isUnderline(), isStrikethrough()).bounds();
            if (!visual_->isEmpty())
            {
                top = visual_->getMinY();
                height = visual_->getHeight();
            }
        }
        switch (getTextOrigin())
        {
        case VPos::TOP: return {getX(), getY() - top};
        case VPos::CENTER: return {getX(), getY() - top - height / 2};
        case VPos::BOTTOM: return {getX(), getY() - top - height};
        case VPos::BASELINE: break;
        }
        return {getX(), getY() - l.baseline()};
    }

    Node::Bounds Text::computeLayoutBounds() const
    {
        if (part_)
        {
            Bounds all;
            for (const auto& box : part_->layout->range(part_->start, part_->end))
                all = all.united(box);
            return all.isEmpty() ? Bounds(0, 0, 0, 0) : all;
        }
        const auto o = origin();
        if (getBoundsType() == TextBoundsType::VISUAL)
        {
            const Bounds visible = letters().bounds();
            return visible.isEmpty() ? Bounds(o.getX(), o.getY(), 0, 0) : visible;
        }
        return {o.getX(), o.getY(), getWrappingWidth() > 0 ? std::max(getWrappingWidth(), layout().width()) : layout().width(), layout().height()};
    }

    detail::Path2D Text::letters() const
    {
        const auto o = part_ ? geometry::Point2D() : origin();
        return (part_ ? *part_->layout : layout()).outline(part_ ? part_->span : -1, o.getX(), o.getY(), isUnderline(), isStrikethrough());
    }
    Node::Bounds Text::computeContentBounds() const
    {
        const Bounds box = getLayoutBounds();
        if (!hasStroke())
            return box;
        const Bounds visible = letters().bounds();
        return visible.isEmpty() ? box : box.united(visible.expanded(strokeReach()));
    }

    detail::Path2D Text::outline() const
    {
        detail::Path2D p;
        p.addRect(computeLayoutBounds());
        return p;
    }

    HitInfo Text::hitTest(const geometry::Point2D& point) const
    {
        if (part_)
        {
            const auto hit = part_->layout->hitTest(point.getX(), point.getY());
            const auto local = [&](int index) { return std::clamp(index, part_->start, part_->end) - part_->start; };
            return {local(hit.index), local(hit.insertion)};
        }
        const auto o = origin();
        const auto hit = layout().hitTest(point.getX() - o.getX(), point.getY() - o.getY());
        return {hit.index, hit.insertion};
    }

    void Text::paint(detail::Painter& painter) const
    {
        const auto& all = part_ ? *part_->layout : layout();
        const auto o = part_ ? geometry::Point2D() : origin();
        const auto draw = [&](const paint::Paint& fill) {
            if (fill.isVisible())
                all.paintSpan(painter, part_ ? part_->span : -1, o.getX(), o.getY(), fill, isUnderline(), isStrikethrough());
        };
        const auto drawStroke = [&] {
            if (hasStroke())
                painter.stroke(letters(), strokeStyle(), getStroke(), getLayoutBounds());
        };
        if (getSelectionStart() < 0 || getSelectionEnd() <= getSelectionStart())
        {
            draw(getFill());
            return drawStroke();
        }
        const int first = part_ ? part_->start : 0, last = part_ ? part_->end : static_cast<int>(all.text().size());
        const int start = std::min(last, first + getSelectionStart()), end = std::min(last, first + getSelectionEnd());
        const auto drawRange = [&](int from, int to, const paint::Paint& fill) {
            for (const auto& box : all.range(from, to))
            {
                const detail::Painter::Scope scope(painter);
                painter.clip(Bounds(o.getX() + box.getMinX(), o.getY() + box.getMinY(), box.getWidth(), box.getHeight()));
                draw(fill);
            }
        };
        drawRange(first, start, getFill());
        drawRange(start, end, getSelectionFill());
        drawRange(end, last, getFill());
        drawStroke();
    }

    // ---- TextFlow -----------------------------------------------------------------------------

    TextFlow::TextFlow()
        : textAlignment_(this, this, "textAlignment", "-fx-text-alignment", text::TextAlignment::LEFT, [this] { requestLayout(); }),
          lineSpacing_(this, this, "lineSpacing", "-fx-line-spacing", 0.0, [this] { requestLayout(); }), tabSize_(this, this, "tabSize", "-fx-tab-size", 8, [this] { requestLayout(); })
    {
        setAccessibleRole(AccessibleRole::TEXT);
    }

    TextFlow::~TextFlow()
    {
        for (const auto& weak : parts_)
            if (const auto node = std::static_pointer_cast<Text>(weak.lock()))
                node->part_.reset();
    }

    void TextFlow::childrenChanged()
    {
        for (const auto& weak : parts_)
            if (const auto node = std::static_pointer_cast<Text>(weak.lock()); node && node->getParent() != this)
                node->textChanged();
    }

    namespace
    {
        double clamp(double value, double low, double high) { return std::max(low, std::min(value, high)); }
        double up(double value) { return std::ceil(value - 1e-6); }

        /// The room of a node that is not a Text in a TextFlow, as measured in JavaFX 21 (TextFlowSizeLab,
        /// TextFlowRegionLab): a resizable node as large as it wants in whole pixels, any other its layout bounds. A node
        /// whose baseline is its height counts as lying wholly below the baseline.
        detail::TextLayout::Span::Box boxOf(const Node& node)
        {
            double width = node.getLayoutBounds().getWidth(), height = node.getLayoutBounds().getHeight();
            if (node.isResizable())
            {
                if (node.getContentBias() == geometry::Orientation::VERTICAL)
                {
                    height = clamp(node.prefHeight(-1), node.minHeight(-1), node.maxHeight(-1));
                    width = clamp(node.prefWidth(height), node.minWidth(height), node.maxWidth(height));
                }
                else
                {
                    width = clamp(node.prefWidth(-1), node.minWidth(-1), node.maxWidth(-1));
                    const double given = node.getContentBias() == geometry::Orientation::HORIZONTAL ? width : -1;
                    height = clamp(node.prefHeight(given), node.minHeight(given), node.maxHeight(given));
                }
                width = up(width);
                height = up(height);
            }
            const double offset = node.getBaselineOffset();
            const double ascent = offset == Node::BASELINE_OFFSET_SAME_AS_HEIGHT ? 0 : offset;
            return {width, ascent, height - ascent};
        }
    }

    std::shared_ptr<detail::TextLayout> TextFlow::arrange(double wrappingWidth) const
    {
        std::vector<detail::TextLayout::Span> spans;
        for (const Node* child : getManagedChildren())
            if (const auto* text = dynamic_cast<const Text*>(child))
                spans.push_back({text->getText(), text->getFont()});
            else
                spans.push_back({{}, Font(), boxOf(*child)});
        detail::TextLayout::Options options;
        options.wrappingWidth = std::max(0.0, wrappingWidth);
        options.alignment = detail::visualAlignment(*this, getTextAlignment());
        options.lineSpacing = getLineSpacing();
        options.tabSize = getTabSize();
        return std::make_shared<detail::TextLayout>(spans, options);
    }

    HitInfo TextFlow::hitTest(const geometry::Point2D& point) const
    {
        const auto hit = arrange(std::max(1.0, innerWidth()))->hitTest(point.getX() - snappedLeftInset(), point.getY() - snappedTopInset());
        return {hit.index, hit.insertion};
    }
    PathElements TextFlow::caretShape(int charIndex, bool leading) const { return caretLine(*arrange(std::max(1.0, innerWidth())), charIndex, leading, snappedLeftInset(), snappedTopInset()); }
    PathElements TextFlow::rangeShape(int start, int end) const { return rectangles(arrange(std::max(1.0, innerWidth()))->range(start, end), snappedLeftInset(), snappedTopInset()); }
    PathElements TextFlow::underlineShape(int start, int end) const { return rectangles(arrange(std::max(1.0, innerWidth()))->underline(start, end), snappedLeftInset(), snappedTopInset()); }

    // Not in whole pixels, as measured in JavaFX 21 (TextFlowSizeLab): the parent rounds.
    double TextFlow::computePrefWidth(double) const { return snappedLeftInset() + arrange(0)->width() + snappedRightInset(); }
    double TextFlow::computePrefHeight(double width) const
    {
        const double inner = width < 0 ? 0 : std::max(1.0, width - snappedLeftInset() - snappedRightInset());
        return snappedTopInset() + arrange(inner)->height() + snappedBottomInset();
    }
    // The first line as the flow is now broken into lines (TextFlowNodesLab).
    double TextFlow::getBaselineOffset() const { return snappedTopInset() + arrange(getWidth() > 0 ? std::max(1.0, innerWidth()) : 0)->baseline(); }

    void TextFlow::layoutChildren()
    {
        const std::shared_ptr<const detail::TextLayout> layout = arrange(std::max(1.0, innerWidth()));
        parts_.clear();
        int span = 0, at = 0;
        for (Node* child : getManagedChildren())
        {
            auto* text = dynamic_cast<Text*>(child);
            if (text == nullptr)
            {
                // As measured in JavaFX 21 (TextFlowNodesLab, TextFlowRegionLab): the node stands on the baseline of its
                // line, at a whole pixel; the text after it goes on from where the node would begin unrounded. A node whose
                // baseline is its height reaches up from the baseline as far as the line does, in whole pixels, and its
                // maximum lets it.
                const auto box = boxOf(*child);
                for (const auto& line : layout->lines())
                    for (const auto& run : line.runs)
                        if (run.span == span)
                        {
                            const bool hangs = child->getBaselineOffset() == BASELINE_OFFSET_SAME_AS_HEIGHT;
                            if (child->isResizable())
                                child->resize(box.width, hangs ? up(clamp(snapPositionY(line.ascent), child->minHeight(box.width), child->maxHeight(box.width))) : box.ascent + box.descent);
                            const double above = hangs ? child->getLayoutBounds().getHeight() : child->getBaselineOffset();
                            child->relocate(snapPositionX(snappedLeftInset() + line.x + run.x), snapPositionY(snappedTopInset() + line.y + line.ascent - above));
                        }
                ++span;
                ++at;
                continue;
            }
            const int length = static_cast<int>(text->getText().size());
            text->part_ = Text::Part{layout, span++, at, at + length};
            at += length;
            parts_.push_back(text->weak_from_this());
            text->geometryChanged();
            text->valuesChanged();
            text->setLayoutX(snappedLeftInset());
            text->setLayoutY(snappedTopInset());
        }
    }
}
