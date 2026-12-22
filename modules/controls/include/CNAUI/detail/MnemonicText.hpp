// SPDX-License-Identifier: MIT
#pragma once

#include <string>

#include "CNAUI/scene/input/KeyCombination.hpp"

namespace cnaui::detail
{
    /// A text such as "Save _as" taken apart. The first underscore marks the next character, and two
    /// underscores stand for one. Only the letters A to Z and digits can be mnemonics.
    struct MnemonicText
    {
        std::string text; ///< without the markers
        int index = -1;   ///< the marked character, or -1
        scene::input::KeyCombination key;

        explicit MnemonicText(const std::string& marked, bool parse = true)
        {
            for (std::size_t i = 0; i < marked.size(); ++i)
            {
                if (parse && marked[i] == '_' && i + 1 < marked.size() && (marked[i + 1] == '_' || index < 0))
                {
                    ++i;
                    if (marked[i] != '_')
                        mark(marked[i]);
                }
                text += marked[i];
            }
        }

    private:
        void mark(char c)
        {
            using scene::input::KeyCode;
            index = static_cast<int>(text.size());
            const char upper = c >= 'a' && c <= 'z' ? static_cast<char>(c - 'a' + 'A') : c;
            const bool letter = upper >= 'A' && upper <= 'Z';
            if (letter || (upper >= '0' && upper <= '9'))
                key = scene::input::KeyCombination(static_cast<KeyCode::Value>((letter ? KeyCode::A : KeyCode::DIGIT0).ordinal() + upper - (letter ? 'A' : '0')), scene::input::KeyCombination::ALT_DOWN);
        }
    };
}
