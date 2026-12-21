// SPDX-License-Identifier: MIT
#pragma once

#include <string>
#include <string_view>

namespace cnaui::scene::input
{
    /// Keys by position-independent meaning, with JavaFX's names.
    enum class KeyCode
    {
#define CNAUI_KEY(key, name) key,
#include "CNAUI/scene/input/KeyCodes.inc"
#undef CNAUI_KEY
    };

    /// Name for people, such as "Page Up" (JavaFX: `code.getName()`).
    [[nodiscard]] std::string_view getName(KeyCode code);
    /// Enumerator name, such as "PAGE_UP".
    [[nodiscard]] std::string_view toString(KeyCode code);
    /// Inverse of getName(); UNDEFINED for unknown names.
    [[nodiscard]] KeyCode getKeyCode(std::string_view name);
    [[nodiscard]] constexpr bool isArrowKey(KeyCode code) { return code >= KeyCode::LEFT && code <= KeyCode::DOWN; }
    [[nodiscard]] constexpr bool isLetterKey(KeyCode code) { return code >= KeyCode::A && code <= KeyCode::Z; }
    [[nodiscard]] constexpr bool isDigitKey(KeyCode code)
    {
        return (code >= KeyCode::DIGIT0 && code <= KeyCode::DIGIT9) || (code >= KeyCode::NUMPAD0 && code <= KeyCode::NUMPAD9);
    }
    [[nodiscard]] constexpr bool isFunctionKey(KeyCode code) { return code >= KeyCode::F1 && code <= KeyCode::F24; }
    [[nodiscard]] constexpr bool isModifierKey(KeyCode code)
    {
        return code == KeyCode::SHIFT || code == KeyCode::CONTROL || code == KeyCode::ALT || code == KeyCode::META || code == KeyCode::WINDOWS || code == KeyCode::COMMAND;
    }
    [[nodiscard]] constexpr bool isNavigationKey(KeyCode code) { return code >= KeyCode::PAGE_UP && code <= KeyCode::DOWN; }
}
