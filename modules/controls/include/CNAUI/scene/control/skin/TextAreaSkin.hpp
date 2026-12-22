// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/detail/SkinWithParts.hpp"
#include "CNAUI/geometry/Rectangle2D.hpp"
#include "CNAUI/scene/control/TextArea.hpp"
#include "CNAUI/scene/text/Text.hpp"

namespace cnaui::scene::control::skin
{
    /// The skin of a TextArea. Derive from it to change the layout or to add nodes.
    class TextAreaSkin : public cnaui::detail::PublicSkin<TextArea>
    {
    public:
        explicit TextAreaSkin(TextArea& control);
        /// The character at a point of the control.
        [[nodiscard]] text::HitInfo getIndex(double x, double y) const;
        /// Moves the caret to a character that was hit, and keeps the anchor if @p select.
        void positionCaret(const text::HitInfo& hit, bool select);
        /// Where a character is, in coordinates of the control.
        [[nodiscard]] geometry::Rectangle2D getCharacterBounds(int index) const;
        /// Where a menu for the caret belongs, in coordinates of the control.
        [[nodiscard]] geometry::Point2D getMenuPosition() const;
        /// The caret, in coordinates of the control.
        [[nodiscard]] geometry::Bounds getCaretBounds() const;
    };
}
