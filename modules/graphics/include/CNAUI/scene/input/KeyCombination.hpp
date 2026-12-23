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
        /// @throws std::invalid_argument for a modifier that is given twice, and for a modifier key as the key.
        template <typename... Down>
        explicit KeyCombination(KeyCode code, Down... down) : code_(code)
        {
            checkKey();
            [[maybe_unused]] unsigned given = 0; // unused without modifiers
            (require(down, given), ...);
        }
        KeyCombination(KeyCode code, ModifierValue shift, ModifierValue control, ModifierValue alt, ModifierValue meta, ModifierValue shortcut)
            : code_(code), shift_(shift), control_(control), alt_(alt), meta_(meta), shortcut_(shortcut)
        {
            checkKey();
        }
        /// Parses a name as getName() gives it: modifiers and a key with + between them, such as "Ctrl+Shift+S",
        /// "Shortcut+Plus" or "Ignore Shift+Ctrl+'+'". The modifiers are Shift, Ctrl, Alt, Meta and Shortcut, in any
        /// order and case; "Ignore" before one means that it does not matter. The key is the name of a KeyCode
        /// ("Page Up", in any case) or a character in single quotes; any other text is taken as a character too, as
        /// in JavaFX. Other than there, the names of the enumerators (PAGE_UP) and "Escape" are keys as well.
        /// @throws std::invalid_argument
        [[nodiscard]] static KeyCombination valueOf(std::string_view text);
        [[nodiscard]] static KeyCombination keyCombination(std::string_view text) { return valueOf(text); }

        [[nodiscard]] bool match(const KeyEvent& event) const;
        [[nodiscard]] KeyCode getCode() const { return code_; }
        [[nodiscard]] ModifierValue getShift() const { return shift_; }
        [[nodiscard]] ModifierValue getControl() const { return control_; }
        [[nodiscard]] ModifierValue getAlt() const { return alt_; }
        [[nodiscard]] ModifierValue getMeta() const { return meta_; }
        /// The modifier of the platform for shortcuts, which is Control here: a combination with it matches when
        /// Control is held, whatever getControl() says.
        [[nodiscard]] ModifierValue getShortcut() const { return shortcut_; }
        /// A text for valueOf(), with the modifiers in the order of JavaFX: "Shift+Ctrl+Alt+Meta+Shortcut+S",
        /// "Ignore Shift+Ctrl+Page Up", "Ctrl+'+'".
        [[nodiscard]] std::string getName() const;
        [[nodiscard]] std::string toString() const { return getName(); }
        [[nodiscard]] bool isNull() const { return code_ == KeyCode::UNDEFINED && character_.empty(); }
        /// What menus show, as JavaFX writes it on Linux and Windows: "Ctrl+Alt+Shift+S", with a sign for the keys
        /// that have one ("Ctrl++", "Alt+←").
        [[nodiscard]] std::string getDisplayText() const;
        friend auto operator<=>(const KeyCombination&, const KeyCombination&) = default;

    protected:
        /// The key that types a character on an US keyboard. A character that no key types matches nothing.
        explicit KeyCombination(std::string_view character);
        void require(Modifier modifier, unsigned& given);
        [[nodiscard]] const std::string& character() const { return character_; }

    private:
        [[nodiscard]] static KeyCombination never()
        {
            KeyCombination result;
            result.shift_ = result.control_ = result.alt_ = result.meta_ = ModifierValue::DOWN;
            return result;
        }
        void checkKey() const;
        KeyCode code_ = KeyCode::UNDEFINED;
        ModifierValue shift_ = ModifierValue::UP, control_ = ModifierValue::UP, alt_ = ModifierValue::UP, meta_ = ModifierValue::UP, shortcut_ = ModifierValue::UP;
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
            [[maybe_unused]] unsigned given = 0; // unused without modifiers
            (require(down, given), ...);
        }
        [[nodiscard]] const std::string& getCharacter() const { return character(); }
    };
}
