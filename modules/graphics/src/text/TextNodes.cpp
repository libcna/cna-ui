// SPDX-License-Identifier: MIT
#include <cmath>

#include "CNAUI/scene/text/TextFlow.hpp"

namespace cnaui::scene::text
{
    using geometry::VPos;

    Text::Text(const std::string& text)
        : text_(this, "text", text, [this] { textChanged(); }),
          font_(this, this, "font", "-fx-font", text::Font(), css::StyleableProperty<text::Font>::Reader(css::readFont), [this] { textChanged(); }),
          x_(this, "x", 0.0, [this] { shapeChanged(); }), y_(this, "y", 0.0, [this] { shapeChanged(); }),
          textOrigin_(this, this, "textOrigin", "-fx-text-origin", VPos::BASELINE, [this] { shapeChanged(); }), wrappingWidth_(this, "wrappingWidth", 0.0, [this] { textChanged(); }),
          textAlignment_(this, this, "textAlignment", "-fx-text-alignment", text::TextAlignment::LEFT, [this] { textChanged(); }),
          lineSpacing_(this, this, "lineSpacing", "-fx-line-spacing", 0.0, [this] { textChanged(); }), tabSize_(this, this, "tabSize", "-fx-tab-size", 8, [this] { textChanged(); }),
          underline_(this, this, "underline", "-fx-underline", false, [this] { requestRepaint(); }), strikethrough_(this, this, "strikethrough", "-fx-strikethrough", false, [this] { requestRepaint(); })
    {
    }

    void Text::textChanged()
    {
        layout_.reset();
        part_.reset(); // the flow lays out again, because the bounds have changed
        shapeChanged();
    }

    const detail::TextLayout& Text::layout() const
    {
        if (!layout_)
        {
            detail::TextLayout::Options options;
            options.wrappingWidth = getWrappingWidth();
            options.alignment = getTextAlignment();
            options.lineSpacing = getLineSpacing();
            options.tabSize = getTabSize();
            layout_.emplace(getText(), getFont(), options);
        }
        return *layout_;
    }

    geometry::Point2D Text::origin() const
    {
        const auto& l = layout();
        switch (getTextOrigin())
        {
        case VPos::TOP: return {getX(), getY()};
        case VPos::CENTER: return {getX(), getY() - l.height() / 2};
        case VPos::BOTTOM: return {getX(), getY() - l.height()};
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
        return {o.getX(), o.getY(), getWrappingWidth() > 0 ? std::max(getWrappingWidth(), layout().width()) : layout().width(), layout().height()};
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
        if (!getFill().isVisible())
            return;
        if (part_)
        {
            part_->layout->paintSpan(painter, part_->span, 0, 0, getFill(), isUnderline(), isStrikethrough());
            return;
        }
        const auto o = origin();
        layout().paint(painter, o.getX(), o.getY(), getFill(), isUnderline(), isStrikethrough());
    }

    // ---- TextFlow -----------------------------------------------------------------------------

    TextFlow::TextFlow()
        : textAlignment_(this, this, "textAlignment", "-fx-text-alignment", text::TextAlignment::LEFT, [this] { requestLayout(); }),
          lineSpacing_(this, this, "lineSpacing", "-fx-line-spacing", 0.0, [this] { requestLayout(); })
    {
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

    std::shared_ptr<detail::TextLayout> TextFlow::arrange(double wrappingWidth) const
    {
        std::vector<detail::TextLayout::Span> spans;
        for (const Node* child : getManagedChildren())
            if (const auto* text = dynamic_cast<const Text*>(child))
                spans.push_back({text->getText(), text->getFont()});
        detail::TextLayout::Options options;
        options.wrappingWidth = std::max(0.0, wrappingWidth);
        options.alignment = getTextAlignment();
        options.lineSpacing = getLineSpacing();
        return std::make_shared<detail::TextLayout>(spans, options);
    }

    double TextFlow::computePrefWidth(double) const { return snappedLeftInset() + snapSize(arrange(0)->width()) + snappedRightInset(); }
    double TextFlow::computePrefHeight(double width) const
    {
        const double inner = width < 0 ? 0 : std::max(1.0, width - snappedLeftInset() - snappedRightInset());
        return snappedTopInset() + snapSize(arrange(inner)->height()) + snappedBottomInset();
    }
    double TextFlow::getBaselineOffset() const { return snappedTopInset() + arrange(0)->baseline(); }

    void TextFlow::layoutChildren()
    {
        const std::shared_ptr<const detail::TextLayout> layout = arrange(std::max(1.0, innerWidth()));
        parts_.clear();
        int span = 0, at = 0;
        for (Node* child : getManagedChildren())
        {
            auto* text = dynamic_cast<Text*>(child);
            if (text == nullptr)
                continue;
            const int length = static_cast<int>(text->getText().size());
            text->part_ = Text::Part{layout, span++, at, at + length};
            at += length;
            parts_.push_back(text->weak_from_this());
            text->geometryChanged();
            text->setLayoutX(snappedLeftInset());
            text->setLayoutY(snappedTopInset());
        }
    }
}
