// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/scene/layout/Pane.hpp"
#include "CNAUI/scene/text/Text.hpp"

namespace cnaui::scene::text
{
    /// Rich text: its Text children follow each other as one paragraph and wrap together.
    ///
    /// Children of other kinds are not part of the flow; they keep the place they are given.
    class TextFlow : public layout::Pane
    {
    public:
        TextFlow();
        ~TextFlow() override;
        CNAUI_PANE_CONSTRUCTORS(TextFlow)
        [[nodiscard]] bool usesMirroring() const override { return false; }
        CNAUI_PROPERTY(text::TextAlignment, TextAlignment, textAlignment)
        CNAUI_PROPERTY(double, LineSpacing, lineSpacing)
        CNAUI_PROPERTY(int, TabSize, tabSize)
        /// @name As in Text; the indices refer to the texts of all children in a row
        /// @{
        [[nodiscard]] HitInfo hitTest(const geometry::Point2D& point) const;
        [[nodiscard]] PathElements caretShape(int charIndex, bool leading) const;
        [[nodiscard]] PathElements rangeShape(int start, int end) const;
        [[nodiscard]] PathElements underlineShape(int start, int end) const;
        /// @}
        [[nodiscard]] std::optional<geometry::Orientation> getContentBias() const override { return geometry::Orientation::HORIZONTAL; }
        [[nodiscard]] double getBaselineOffset() const override;

    protected:
        [[nodiscard]] double computeMinWidth(double) const override { return snappedLeftInset() + snappedRightInset(); }
        [[nodiscard]] double computeMinHeight(double width) const override { return prefHeight(width); }
        [[nodiscard]] double computePrefWidth(double height) const override;
        [[nodiscard]] double computePrefHeight(double width) const override;
        [[nodiscard]] double computeMaxHeight(double) const override { return MAX_VALUE; }
        void layoutChildren() override;
        void childrenChanged() override;

    private:
        [[nodiscard]] std::shared_ptr<detail::TextLayout> arrange(double wrappingWidth) const;
        void nodeOrientationChanged() override { requestLayout(); }
        css::StyleableProperty<text::TextAlignment> textAlignment_;
        css::StyleableProperty<double> lineSpacing_;
        css::StyleableProperty<int> tabSize_;
        std::vector<std::weak_ptr<Node>> parts_;
    };
}
