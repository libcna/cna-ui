// SPDX-License-Identifier: MIT
#pragma once

#include <string>
#include <string_view>

#include "CNAUI/detail/EnumClass.hpp"

namespace cnaui::scene::input
{
    /// Keys by position-independent meaning, with JavaFX's names.
    class KeyCode
    {
    public:
        enum class Value
        {
#define CNAUI_KEY(key, name, code) key,
#include "CNAUI/scene/input/KeyCodes.inc"
#undef CNAUI_KEY
        };
        CNAUI_ENUM_CLASS(KeyCode)
#define CNAUI_KEY(key, name, code) static const KeyCode key;
#include "CNAUI/scene/input/KeyCodes.inc"
#undef CNAUI_KEY

        /// Name for people, such as "Page Up".
        [[nodiscard]] std::string_view getName() const;
        /// Enumerator name, such as "PAGE_UP".
        [[nodiscard]] std::string_view toString() const;
        /// The number of the key in Java, and the character with that number.
        /// @{
        [[nodiscard]] int getCode() const;
        [[nodiscard]] std::string getChar() const;
        /// @}
        /// Inverse of getName(), with the same capitals; UNDEFINED for unknown names, where JavaFX returns null.
        [[nodiscard]] static KeyCode getKeyCode(std::string_view name);
        [[nodiscard]] constexpr bool isArrowKey() const
        {
            return (value_ >= Value::LEFT && value_ <= Value::DOWN) || value_ == Value::KP_UP || value_ == Value::KP_DOWN || value_ == Value::KP_LEFT || value_ == Value::KP_RIGHT;
        }
        [[nodiscard]] constexpr bool isLetterKey() const { return value_ >= Value::A && value_ <= Value::Z; }
        [[nodiscard]] constexpr bool isDigitKey() const
        {
            return (value_ >= Value::DIGIT0 && value_ <= Value::DIGIT9) || (value_ >= Value::NUMPAD0 && value_ <= Value::NUMPAD9);
        }
        [[nodiscard]] constexpr bool isFunctionKey() const { return value_ >= Value::F1 && value_ <= Value::F24; }
        [[nodiscard]] constexpr bool isModifierKey() const
        {
            return value_ == Value::SHIFT || value_ == Value::CONTROL || value_ == Value::ALT || value_ == Value::META || value_ == Value::WINDOWS || value_ == Value::COMMAND || value_ == Value::ALT_GRAPH;
        }
        [[nodiscard]] constexpr bool isNavigationKey() const { return (value_ >= Value::PAGE_UP && value_ <= Value::DOWN) || isArrowKey(); }
        [[nodiscard]] constexpr bool isKeypadKey() const
        {
            return (value_ >= Value::NUMPAD0 && value_ <= Value::NUMPAD9) || (isArrowKey() && !(value_ >= Value::LEFT && value_ <= Value::DOWN));
        }
        [[nodiscard]] constexpr bool isWhitespaceKey() const { return value_ == Value::ENTER || value_ == Value::TAB || value_ == Value::SPACE; }
        [[nodiscard]] constexpr bool isMediaKey() const
        {
            switch (value_)
            {
            case Value::EJECT_TOGGLE:
            case Value::PLAY:
            case Value::RECORD:
            case Value::FAST_FWD:
            case Value::REWIND:
            case Value::TRACK_PREV:
            case Value::TRACK_NEXT:
            case Value::CHANNEL_UP:
            case Value::CHANNEL_DOWN:
            case Value::VOLUME_UP:
            case Value::VOLUME_DOWN:
            case Value::MUTE: return true;
            default: return false;
            }
        }
    };

#define CNAUI_KEY(key, name, code) inline constexpr KeyCode KeyCode::key{KeyCode::Value::key};
#include "CNAUI/scene/input/KeyCodes.inc"
#undef CNAUI_KEY
}
