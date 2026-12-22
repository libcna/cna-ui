// SPDX-License-Identifier: MIT
#pragma once

#include <string>

#include "CNAUI/geometry/Point2D.hpp"

namespace cnaui::scene::input
{
    /// What an input method asks a node that takes text; see Node::setInputMethodRequests(). Only
    /// getTextLocation() is used: CNA places the window of the input method and asks nothing else.
    class InputMethodRequests
    {
    public:
        virtual ~InputMethodRequests() = default;
        /// Where the character at @p offset of the composed text is on the screen, its lower left corner.
        [[nodiscard]] virtual geometry::Point2D getTextLocation(int offset) = 0;
        /// The offset in the composed text at a place on the screen.
        [[nodiscard]] virtual int getLocationOffset(int x, int y) = 0;
        virtual void cancelLatestCommittedText() = 0;
        [[nodiscard]] virtual std::string getSelectedText() = 0;
    };
}
