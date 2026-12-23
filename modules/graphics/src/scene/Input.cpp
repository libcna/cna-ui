// SPDX-License-Identifier: MIT
#include <algorithm>
#include <cctype>
#include <functional>
#include <map>
#include <mutex>
#include <stdexcept>

#include "CNAUI/scene/Node.hpp"
#include "CNAUI/scene/Scene.hpp"
#include "CNAUI/scene/input/Clipboard.hpp"
#include "CNAUI/scene/input/KeyCombination.hpp"

namespace cnaui::scene::input
{
    namespace
    {
        struct KeyNames
        {
            std::string_view enumerator, name;
            int code;
        };
        constexpr KeyNames keyNames[] = {
#define CNAUI_KEY(key, name, code) {#key, name, code},
#include "CNAUI/scene/input/KeyCodes.inc"
#undef CNAUI_KEY
        };

        bool same(std::string_view a, std::string_view b)
        {
            return std::ranges::equal(a, b, [](unsigned char x, unsigned char y) { return std::tolower(x) == std::tolower(y); });
        }
    }

    namespace
    {
        constexpr std::pair<std::string_view, KeyCode> symbols[] = {
            {"+", KeyCode::PLUS}, {"-", KeyCode::MINUS}, {",", KeyCode::COMMA}, {".", KeyCode::PERIOD}, {"/", KeyCode::SLASH}, {";", KeyCode::SEMICOLON}, {"=", KeyCode::EQUALS},
            {"[", KeyCode::OPEN_BRACKET}, {"]", KeyCode::CLOSE_BRACKET}, {"\\", KeyCode::BACK_SLASH}, {"`", KeyCode::BACK_QUOTE}, {"'", KeyCode::QUOTE}, {" ", KeyCode::SPACE}};

        /// The key that types a character.
        KeyCode keyOf(std::string_view character)
        {
            for (const auto& [symbol, code] : symbols)
                if (symbol == character)
                    return code;
            if (character.size() != 1)
                return KeyCode::UNDEFINED;
            const char upper = static_cast<char>(std::toupper(static_cast<unsigned char>(character.front())));
            const auto code = KeyCode::getKeyCode(std::string_view(&upper, 1));
            return code.isLetterKey() || code.isDigitKey() ? code : KeyCode::UNDEFINED;
        }
    }

    std::string_view KeyCode::getName() const { return keyNames[static_cast<std::size_t>(value_)].name; }
    std::string_view KeyCode::toString() const { return keyNames[static_cast<std::size_t>(value_)].enumerator; }
    int KeyCode::getCode() const { return keyNames[static_cast<std::size_t>(value_)].code; }
    std::string KeyCode::getChar() const
    {
        const int c = getCode() & 0xFFFF; // a UTF-16 unit
        std::string result;
        if (c < 0x80)
            result += static_cast<char>(c);
        else if (c < 0x800)
            (result += static_cast<char>(0xC0 | (c >> 6))) += static_cast<char>(0x80 | (c & 0x3F));
        else
            ((result += static_cast<char>(0xE0 | (c >> 12))) += static_cast<char>(0x80 | ((c >> 6) & 0x3F))) += static_cast<char>(0x80 | (c & 0x3F));
        return result;
    }
    KeyCode KeyCode::getKeyCode(std::string_view name)
    {
        for (std::size_t i = 0; i < std::size(keyNames); ++i)
            if (keyNames[i].name == name) // exactly, as in JavaFX
                return static_cast<Value>(i);
        return KeyCode::UNDEFINED;
    }

    geometry::Point2D PointerEvent::local() const
    {
        const auto* node = dynamic_cast<const Node*>(getSource());
        return node != nullptr ? node->sceneToLocal(scene_) : scene_;
    }

    namespace
    {
        using Value = KeyCombination::ModifierValue;

        /// The key with a name, in any case; UNDEFINED if there is none.
        KeyCode keyNamed(std::string_view name)
        {
            for (std::size_t i = 0; i < std::size(keyNames); ++i)
                if (same(keyNames[i].name, name))
                    return static_cast<KeyCode::Value>(i);
            return KeyCode::UNDEFINED;
        }
        /// What JavaFX shows for a key in a menu, where that is not its name.
        constexpr std::pair<KeyCode::Value, std::string_view> shown[] = {
            {KeyCode::ENTER, "\u21B5"}, {KeyCode::LEFT, "\u2190"}, {KeyCode::UP, "\u2191"}, {KeyCode::RIGHT, "\u2192"}, {KeyCode::DOWN, "\u2193"}, {KeyCode::COMMA, ","},
            {KeyCode::MINUS, "-"}, {KeyCode::PERIOD, "."}, {KeyCode::SLASH, "/"}, {KeyCode::SEMICOLON, ";"}, {KeyCode::EQUALS, "="}, {KeyCode::OPEN_BRACKET, "["},
            {KeyCode::BACK_SLASH, "\\"}, {KeyCode::CLOSE_BRACKET, "]"}, {KeyCode::MULTIPLY, "*"}, {KeyCode::ADD, "+"}, {KeyCode::SUBTRACT, "-"}, {KeyCode::DECIMAL, "."},
            {KeyCode::DIVIDE, "/"}, {KeyCode::BACK_QUOTE, "`"}, {KeyCode::QUOTE, "\""}, {KeyCode::AMPERSAND, "&"}, {KeyCode::ASTERISK, "*"}, {KeyCode::LESS, "<"},
            {KeyCode::GREATER, ">"}, {KeyCode::BRACELEFT, "{"}, {KeyCode::BRACERIGHT, "}"}, {KeyCode::AT, "@"}, {KeyCode::COLON, ":"}, {KeyCode::CIRCUMFLEX, "^"},
            {KeyCode::DOLLAR, "$"}, {KeyCode::EURO_SIGN, "\u20AC"}, {KeyCode::EXCLAMATION_MARK, "!"}, {KeyCode::LEFT_PARENTHESIS, "("}, {KeyCode::NUMBER_SIGN, "#"},
            {KeyCode::PLUS, "+"}, {KeyCode::RIGHT_PARENTHESIS, ")"}, {KeyCode::UNDERSCORE, "_"}};
        /// The text of a key in a menu: its sign, its digit, or its enumerator with capitals ("Back Space").
        std::string shownKey(KeyCode code)
        {
            for (const auto& [key, text] : shown)
                if (key == code)
                    return std::string(text);
            if (code.isDigitKey() && !code.isKeypadKey())
                return std::string(code.getName());
            std::string text(code.toString());
            bool first = true;
            for (char& c : text)
            {
                if (c == '_')
                    c = ' ';
                else if (!first)
                    c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
                first = c == ' ';
            }
            return text;
        }
    }

    void KeyCombination::checkKey() const
    {
        if (code_ == KeyCode::SHIFT || code_ == KeyCode::CONTROL || code_ == KeyCode::ALT || code_ == KeyCode::META || code_ == KeyCode::SHORTCUT)
            throw std::invalid_argument("The key of a combination cannot be the modifier " + std::string(code_.getName()));
    }

    void KeyCombination::require(Modifier modifier, unsigned& given)
    {
        const auto take = [&](unsigned bit, ModifierValue& value) {
            if ((given & bit) != 0)
                throw std::invalid_argument("The modifier " + std::string(modifier.getKey().getName()) + " is given twice");
            given |= bit;
            value = modifier.getValue();
        };
        switch (modifier.getKey())
        {
        case KeyCode::SHIFT: take(1, shift_); break;
        case KeyCode::CONTROL: take(2, control_); break;
        case KeyCode::ALT: take(4, alt_); break;
        case KeyCode::META: take(8, meta_); break;
        case KeyCode::SHORTCUT: take(16, shortcut_); break;
        default: throw std::invalid_argument(std::string(modifier.getKey().getName()) + " is no modifier");
        }
    }

    KeyCombination::KeyCombination(std::string_view character) : code_(keyOf(character)), character_(character) {}

    KeyCombination KeyCombination::valueOf(std::string_view text)
    {
        const auto trimmed = [](std::string_view token) {
            while (!token.empty() && token.front() == ' ')
                token.remove_prefix(1);
            while (!token.empty() && token.back() == ' ')
                token.remove_suffix(1);
            return token;
        };
        const auto fail = [&](const char* what) -> KeyCombination { throw std::invalid_argument(std::string(what) + " in the key combination '" + std::string(text) + "'"); };
        KeyCombination result;
        unsigned given = 0;
        std::string_view rest = text;
        for (;;)
        {
            // A quoted key is the last part, whatever stands in it; otherwise the next + ends a part, but not one that
            // is itself the key, as in "Ctrl++".
            const auto start = rest.find_first_not_of(' ');
            const bool quoted = start != std::string_view::npos && rest[start] == '\'';
            const auto plus = quoted ? std::string_view::npos : rest.find('+', start == std::string_view::npos ? 0 : start + 1);
            const std::string_view token = trimmed(rest.substr(0, plus));
            if (plus == std::string_view::npos)
            {
                if (token.empty())
                    return fail("No key");
                if (token.front() == '\'' && (token.size() < 3 || token.back() != '\''))
                    if (token != "''")
                        return fail("An open quote");
                KeyCombination key;
                if (token.size() > 2 && token.front() == '\'' && token.back() == '\'')
                    key = KeyCombination(token.substr(1, token.size() - 2));
                else
                {
                    KeyCode code = same(token, "Escape") ? KeyCode(KeyCode::ESCAPE) : keyNamed(token);
                    for (std::size_t i = 0; i < std::size(keyNames) && code == KeyCode::UNDEFINED && !same(token, "Undefined"); ++i)
                        if (same(keyNames[i].enumerator, token))
                            code = static_cast<KeyCode::Value>(i);
                    if (code == KeyCode::UNDEFINED && same(token, "Undefined"))
                        return fail("No key");
                    key = code != KeyCode::UNDEFINED ? KeyCombination(code) : KeyCombination(token); // a text that names no key is a character
                }
                result.code_ = key.code_;
                result.character_ = key.character_;
                return result;
            }
            std::string_view name = token;
            const bool ignore = name.size() > 7 && same(name.substr(0, 7), "ignore ");
            if (ignore)
                name = trimmed(name.substr(7));
            const KeyCode key = same(name, "shift")                           ? KeyCode::SHIFT
                                : same(name, "ctrl") || same(name, "control") ? KeyCode::CONTROL
                                : same(name, "alt")                           ? KeyCode::ALT
                                : same(name, "meta") || same(name, "cmd")     ? KeyCode::META
                                : same(name, "shortcut")                      ? KeyCode::SHORTCUT
                                                                              : KeyCode::UNDEFINED;
            if (key == KeyCode::UNDEFINED)
                return fail("An unknown modifier");
            result.require(Modifier(key, ignore ? ModifierValue::ANY : ModifierValue::DOWN), given);
            rest.remove_prefix(plus + 1);
        }
    }

    bool KeyCombination::match(const KeyEvent& event) const
    {
        const auto fits = [](ModifierValue wanted, bool down) { return wanted == ModifierValue::ANY || (wanted == ModifierValue::DOWN) == down; };
        // The shortcut key is Control: where it is wanted, Control is held, and where it does not matter, neither does Control.
        const ModifierValue control = shortcut_ == ModifierValue::UP ? control_ : shortcut_;
        return code_ != KeyCode::UNDEFINED && event.getCode() == code_ && fits(shift_, event.isShiftDown()) && fits(control, event.isControlDown()) && fits(alt_, event.isAltDown()) &&
               fits(meta_, event.isMetaDown());
    }

    std::string KeyCombination::getDisplayText() const
    {
        if (isNull() || *this == NO_MATCH)
            return {};
        std::string result;
        if (control_ == ModifierValue::DOWN || shortcut_ == ModifierValue::DOWN)
            result += "Ctrl+";
        if (alt_ == ModifierValue::DOWN)
            result += "Alt+";
        if (shift_ == ModifierValue::DOWN)
            result += "Shift+";
        if (meta_ == ModifierValue::DOWN)
            result += "Meta+";
        return result + (!character_.empty() ? character_ : shownKey(code_));
    }

    std::string KeyCombination::getName() const
    {
        if (isNull() || *this == NO_MATCH)
            return {};
        std::string result;
        const auto add = [&](ModifierValue value, const char* name) {
            if (value != ModifierValue::UP)
                result += std::string(value == ModifierValue::ANY ? "Ignore " : "") + name + "+";
        };
        add(shift_, "Shift");
        add(control_, "Ctrl");
        add(alt_, "Alt");
        add(meta_, "Meta");
        add(shortcut_, "Shortcut");
        if (character_.empty())
            return result + std::string(code_.getName());
        result += '\'';
        for (const char c : character_)
            (c == '\'' ? result += '\\' : result) += c;
        return result + '\'';
    }

    namespace
    {
        struct KnownFormats
        {
            std::mutex mutex;
            std::map<std::string, DataFormat, std::less<>> byName;
        };
        KnownFormats& knownFormats()
        {
            static auto& known = *new KnownFormats; // formats may be created while the program ends
            return known;
        }
    }
    void DataFormat::remember() const
    {
        auto& known = knownFormats();
        const std::lock_guard lock(known.mutex);
        for (const auto& name : identifiers_)
            known.byName.try_emplace(name, *this);
    }
    std::optional<DataFormat> DataFormat::lookupMimeType(std::string_view mimeType)
    {
        auto& known = knownFormats();
        const std::lock_guard lock(known.mutex);
        const auto it = known.byName.find(mimeType);
        return it == known.byName.end() ? std::nullopt : std::optional(it->second);
    }

    PickResult PointerEvent::getPickResult() const
    {
        const auto at = [this](event::EventTarget* target) -> const Scene* {
            if (const auto* node = dynamic_cast<Node*>(target))
                return node->getScene();
            return dynamic_cast<Scene*>(target);
        };
        const Scene* scene = at(getTarget());
        Node* node = scene != nullptr ? scene->pickNode(scene_) : nullptr;
        return {node, node != nullptr ? node->sceneToLocal(scene_) : scene_};
    }

    Clipboard& Clipboard::getSystemClipboard()
    {
        struct System final : Clipboard
        {
        };
        static System clipboard;
        return clipboard;
    }
    ClipboardContent Clipboard::current() const
    {
        if (!backend_.read)
            return content_;
        // Another text means that another application has replaced the content.
        const std::string text = backend_.read();
        if (text == content_.getString())
            return content_;
        return ClipboardContent().putString(text);
    }
    bool Clipboard::setContent(const ClipboardContent& content)
    {
        content_ = content;
        const bool written = !backend_.write || backend_.write(content.getString());
        return written && !content.isEmpty(); // an empty content clears the clipboard and tells false, as in JavaFX
    }
    std::any Clipboard::getContent(const DataFormat& format) const
    {
        const auto content = current();
        const auto it = content.data().find(format);
        return it == content.data().end() ? std::any() : it->second;
    }
    std::set<DataFormat> Clipboard::getContentTypes() const
    {
        std::set<DataFormat> result;
        const auto content = current();
        for (const auto& [format, value] : content.data())
            result.insert(format);
        return result;
    }
}
