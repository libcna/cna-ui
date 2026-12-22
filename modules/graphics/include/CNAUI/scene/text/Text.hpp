// SPDX-License-Identifier: MIT
#pragma once

#include <memory>
#include <string>

#include "CNAUI/detail/text/TextLayout.hpp"
#include "CNAUI/scene/shape/Path.hpp"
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

    using PathElements = std::vector<std::shared_ptr<shape::PathElement>>;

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
        /// The selected part is painted with the selection fill; -1: nothing is selected. To show a
        /// background fill a Path of getSelectionShape() behind the text.
        CNAUI_PROPERTY(int, SelectionStart, selectionStart)
        CNAUI_PROPERTY(int, SelectionEnd, selectionEnd)
        CNAUI_PROPERTY(paint::Paint, SelectionFill, selectionFill)
        /// For getCaretShape(); -1: no caret.
        CNAUI_PROPERTY(int, CaretPosition, caretPosition)
        CNAUI_BOOL_PROPERTY(CaretBias, caretBias)
        /// Outlines in the coordinates of the text, for a Path.
        /// @{
        [[nodiscard]] PathElements getSelectionShape() const;
        [[nodiscard]] PathElements getCaretShape() const;
        /// @param leading whether the caret is before the character or after it.
        [[nodiscard]] PathElements caretShape(int charIndex, bool leading) const;
        [[nodiscard]] PathElements rangeShape(int start, int end) const;
        [[nodiscard]] PathElements underlineShape(int start, int end) const;
        /// @}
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
        /// The letters are the clip, not their outline.
        [[nodiscard]] bool clipsSimply() const override { return false; }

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
        css::OwnedProperty<int> selectionStart_{this, "selectionStart", -1, [this] { requestRepaint(); }}, selectionEnd_{this, "selectionEnd", -1, [this] { requestRepaint(); }},
            caretPosition_{this, "caretPosition", -1};
        css::OwnedProperty<paint::Paint> selectionFill_{this, "selectionFill", paint::Color::WHITE, [this] { requestRepaint(); }};
        css::OwnedProperty<bool> caretBias_{this, "caretBias", true};
        mutable std::optional<detail::TextLayout> layout_;
        std::optional<Part> part_;
    };
}
