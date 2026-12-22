// SPDX-License-Identifier: MIT
#pragma once

#include <string>
#include <utility>

namespace cnaui::scene::input
{
    /// How a part of composed text is to be shown. CNA does not tell whether text is converted already.
    enum class InputMethodHighlight { UNSELECTED_RAW, SELECTED_RAW, UNSELECTED_CONVERTED, SELECTED_CONVERTED };

    /// A part of the text that an input method is composing.
    class InputMethodTextRun
    {
    public:
        InputMethodTextRun(std::string text, InputMethodHighlight highlight) : text_(std::move(text)), highlight_(highlight) {}
        [[nodiscard]] const std::string& getText() const { return text_; }
        [[nodiscard]] InputMethodHighlight getHighlight() const { return highlight_; }

    private:
        std::string text_;
        InputMethodHighlight highlight_;
    };
}
