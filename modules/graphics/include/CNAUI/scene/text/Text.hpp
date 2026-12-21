// SPDX-License-Identifier: MIT
#pragma once

#include <memory>
#include <string>

#include "CNAUI/detail/text/TextLayout.hpp"
#include "CNAUI/scene/shape/Shape.hpp"
#include "CNAUI/scene/text/Font.hpp"

namespace cnaui::scene::text
{
    /// The character at a point; see Text::hitTest(). Indices are byte offsets into the UTF-8 text.
    class HitInfo
    {
    public:
        HitInfo(int charIndex, int insertionIndex) : charIndex_(charIndex), insertionIndex_(insertionIndex) {}
        [[nodiscard]] int getCharIndex() const { return charIndex_; }
        /// The caret position nearest to the point.
        [[nodiscard]] int getInsertionIndex() const { return insertionIndex_; }
        /// Whether the point was on the first half of the character.
        [[nodiscard]] bool isLeading() const { return insertionIndex_ <= charIndex_; }

    private:
        int charIndex_, insertionIndex_;
    };

    /// Text at a position, with line breaks at newlines and at the wrapping width.
    ///
    /// Only the fill is painted; outlined text is not supported.
    class Text : public shape::Shape
    {
    public:
        Text() : Text("") {}
        explicit Text(const std::string& text);
        Text(double x, double y, const std::string& text) : Text(text)
        {
            setX(x);
            setY(y);
        }
        CNAUI_PROPERTY(std::string, Text, text)
        CNAUI_PROPERTY(text::Font, Font, font)
        CNAUI_PROPERTY(double, X, x)
        /// Where textOrigin says: the baseline of the first line by default.
        CNAUI_PROPERTY(double, Y, y)
        CNAUI_PROPERTY(geometry::VPos, TextOrigin, textOrigin)
        /// 0: do not wrap.
        CNAUI_PROPERTY(double, WrappingWidth, wrappingWidth)
        CNAUI_PROPERTY(text::TextAlignment, TextAlignment, textAlignment)
        CNAUI_PROPERTY(double, LineSpacing, lineSpacing)
        CNAUI_PROPERTY(int, TabSize, tabSize)
        CNAUI_BOOL_PROPERTY(Underline, underline)
        CNAUI_BOOL_PROPERTY(Strikethrough, strikethrough)
        [[nodiscard]] HitInfo hitTest(const geometry::Point2D& point) const;
        [[nodiscard]] double getBaselineOffset() const override { return layout().baseline(); }
        using Shape::contains;
        [[nodiscard]] bool contains(double x, double y) const override { return getBoundsInLocal().contains(x, y); }
        [[nodiscard]] std::string_view getTypeSelector() const override { return "Text"; }

        /// @internal The arranged text and the place of its top left corner.
        [[nodiscard]] const detail::TextLayout& layout() const;
        [[nodiscard]] geometry::Point2D origin() const;

    protected:
        [[nodiscard]] detail::Path2D outline() const override;
        [[nodiscard]] Bounds computeLayoutBounds() const override;
        void paint(detail::Painter& painter) const override;

    private:
        friend class TextFlow;
        /// Part of a longer text that a TextFlow has arranged.
        struct Part
        {
            std::shared_ptr<const detail::TextLayout> layout;
            int span = 0, start = 0, end = 0;
        };
        void textChanged();
        css::OwnedProperty<std::string> text_;
        css::StyleableProperty<text::Font> font_;
        css::OwnedProperty<double> x_, y_;
        css::StyleableProperty<geometry::VPos> textOrigin_;
        css::OwnedProperty<double> wrappingWidth_;
        css::StyleableProperty<text::TextAlignment> textAlignment_;
        css::StyleableProperty<double> lineSpacing_;
        css::StyleableProperty<int> tabSize_;
        css::StyleableProperty<bool> underline_, strikethrough_;
        mutable std::optional<detail::TextLayout> layout_;
        std::optional<Part> part_;
    };
}
