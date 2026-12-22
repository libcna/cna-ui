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
        /// A key and whether it has to be held. `ANY`: it does not matter.
        class Modifier
        {
        public:
            constexpr Modifier(KeyCode key, ModifierValue value) : key_(key), value_(value) {}
            [[nodiscard]] constexpr KeyCode getKey() const { return key_; }
            [[nodiscard]] constexpr ModifierValue getValue() const { return value_; }
            friend constexpr bool operator==(const Modifier&, const Modifier&) = default;

        private:
            KeyCode key_;
            ModifierValue value_;
        };
        static const Modifier SHORTCUT_DOWN, CONTROL_DOWN, SHIFT_DOWN, ALT_DOWN, META_DOWN, SHORTCUT_ANY, CONTROL_ANY, SHIFT_ANY, ALT_ANY, META_ANY;

        /// Matches no key. Unlike an empty combination it is never replaced by a default.
        static const KeyCombination NO_MATCH;
        /// No combination; matches nothing.
        KeyCombination() = default;
        template <typename... Down>
        explicit KeyCombination(KeyCode code, Down... down) : code_(code)
        {
            (require(down), ...);
        }
        /// Parses "Ctrl+Shift+S", "Shortcut+Plus", "Ctrl+'+'" and the like. Throws std::invalid_argument.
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
        [[nodiscard]] std::string getName() const;
        [[nodiscard]] bool isNull() const { return code_ == KeyCode::UNDEFINED; }
        /// "Ctrl+S": what menus show.
        [[nodiscard]] std::string getDisplayText() const;
        friend auto operator<=>(const KeyCombination&, const KeyCombination&) = default;

    protected:
        /// The key that types a character. Throws std::invalid_argument if there is none.
        explicit KeyCombination(std::string_view character);
        void require(Modifier modifier);
        [[nodiscard]] const std::string& character() const { return character_; }

    private:
        [[nodiscard]] static KeyCombination never()
        {
            KeyCombination result;
            result.shift_ = result.control_ = result.alt_ = result.meta_ = ModifierValue::DOWN;
            return result;
        }
        KeyCode code_ = KeyCode::UNDEFINED;
        ModifierValue shift_ = ModifierValue::UP, control_ = ModifierValue::UP, alt_ = ModifierValue::UP, meta_ = ModifierValue::UP;
        std::string character_; ///< if the key was given by what it types
    };
    inline constexpr KeyCombination::Modifier KeyCombination::SHORTCUT_DOWN{KeyCode::SHORTCUT, ModifierValue::DOWN};
    inline constexpr KeyCombination::Modifier KeyCombination::CONTROL_DOWN{KeyCode::CONTROL, ModifierValue::DOWN};
    inline constexpr KeyCombination::Modifier KeyCombination::SHIFT_DOWN{KeyCode::SHIFT, ModifierValue::DOWN};
    inline constexpr KeyCombination::Modifier KeyCombination::ALT_DOWN{KeyCode::ALT, ModifierValue::DOWN};
    inline constexpr KeyCombination::Modifier KeyCombination::META_DOWN{KeyCode::META, ModifierValue::DOWN};
    inline constexpr KeyCombination::Modifier KeyCombination::SHORTCUT_ANY{KeyCode::SHORTCUT, ModifierValue::ANY};
    inline constexpr KeyCombination::Modifier KeyCombination::CONTROL_ANY{KeyCode::CONTROL, ModifierValue::ANY};
    inline constexpr KeyCombination::Modifier KeyCombination::SHIFT_ANY{KeyCode::SHIFT, ModifierValue::ANY};
    inline constexpr KeyCombination::Modifier KeyCombination::ALT_ANY{KeyCode::ALT, ModifierValue::ANY};
    inline constexpr KeyCombination::Modifier KeyCombination::META_ANY{KeyCode::META, ModifierValue::ANY};
    inline const KeyCombination KeyCombination::NO_MATCH = KeyCombination::never();
    using KeyCodeCombination = KeyCombination;

    /// Names the key by the character it types without modifiers, as "Ctrl+'+'" does. The keys are
    /// those of an US keyboard. Can be stored as KeyCombination.
    class KeyCharacterCombination : public KeyCombination
    {
    public:
        template <typename... Down>
        explicit KeyCharacterCombination(std::string_view character, Down... down) : KeyCombination(character)
        {
            (require(down), ...);
        }
        [[nodiscard]] const std::string& getCharacter() const { return character(); }
    };
}
