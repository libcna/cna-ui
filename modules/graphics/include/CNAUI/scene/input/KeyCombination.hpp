// SPDX-License-Identifier: MIT
#pragma once

#include <compare>
#include <string>
#include <string_view>

#include "CNAUI/scene/input/InputEvents.hpp"

namespace cnaui::scene::input
{
    /// A key with modifiers, used for accelerators. Combines JavaFX's KeyCombination and
    /// KeyCodeCombination; an immutable value.
    class KeyCombination
    {
    public:
        enum class ModifierValue { UP, DOWN, ANY };
        /// `ANY`: it does not matter whether the key is held.
        enum class Modifier { SHORTCUT_DOWN, CONTROL_DOWN, SHIFT_DOWN, ALT_DOWN, META_DOWN, SHORTCUT_ANY, CONTROL_ANY, SHIFT_ANY, ALT_ANY, META_ANY };
        static constexpr Modifier SHORTCUT_DOWN = Modifier::SHORTCUT_DOWN;
        static constexpr Modifier CONTROL_DOWN = Modifier::CONTROL_DOWN;
        static constexpr Modifier SHIFT_DOWN = Modifier::SHIFT_DOWN;
        static constexpr Modifier ALT_DOWN = Modifier::ALT_DOWN;
        static constexpr Modifier META_DOWN = Modifier::META_DOWN;
        static constexpr Modifier SHORTCUT_ANY = Modifier::SHORTCUT_ANY;
        static constexpr Modifier CONTROL_ANY = Modifier::CONTROL_ANY;
        static constexpr Modifier SHIFT_ANY = Modifier::SHIFT_ANY;
        static constexpr Modifier ALT_ANY = Modifier::ALT_ANY;
        static constexpr Modifier META_ANY = Modifier::META_ANY;

        /// Matches no key. Unlike an empty combination it is never replaced by a default.
        static const KeyCombination NO_MATCH;
        /// No combination; matches nothing.
        KeyCombination() = default;
        template <typename... Down>
        explicit KeyCombination(KeyCode code, Down... down) : code_(code)
        {
            (require(down), ...);
        }
        /// Parses "Ctrl+Shift+S", "Shortcut+Plus" and the like. Throws std::invalid_argument.
        [[nodiscard]] static KeyCombination valueOf(std::string_view text);
        [[nodiscard]] static KeyCombination keyCombination(std::string_view text) { return valueOf(text); }

        [[nodiscard]] bool match(const KeyEvent& event) const;
        [[nodiscard]] KeyCode getCode() const { return code_; }
        [[nodiscard]] ModifierValue getShift() const { return shift_; }
        [[nodiscard]] ModifierValue getControl() const { return control_; }
        [[nodiscard]] ModifierValue getAlt() const { return alt_; }
        [[nodiscard]] ModifierValue getMeta() const { return meta_; }
        /// The shortcut key is Control.
        [[nodiscard]] ModifierValue getShortcut() const { return control_; }
        /// "Ctrl+S": a text for valueOf().
        [[nodiscard]] std::string getName() const { return getDisplayText(); }
        [[nodiscard]] bool isNull() const { return code_ == KeyCode::UNDEFINED; }
        /// "Ctrl+S": what menus show.
        [[nodiscard]] std::string getDisplayText() const;
        friend auto operator<=>(const KeyCombination&, const KeyCombination&) = default;

    private:
        [[nodiscard]] static KeyCombination never()
        {
            KeyCombination result;
            result.shift_ = result.control_ = result.alt_ = result.meta_ = ModifierValue::DOWN;
            return result;
        }
        void require(Modifier modifier);
        KeyCode code_ = KeyCode::UNDEFINED;
        ModifierValue shift_ = ModifierValue::UP, control_ = ModifierValue::UP, alt_ = ModifierValue::UP, meta_ = ModifierValue::UP;
    };
    inline const KeyCombination KeyCombination::NO_MATCH = KeyCombination::never();
    using KeyCodeCombination = KeyCombination;
}
