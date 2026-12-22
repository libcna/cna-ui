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
            const auto code = character.size() == 1 ? KeyCode::getKeyCode(character) : KeyCode::UNDEFINED;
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
            if (same(keyNames[i].name, name))
                return static_cast<Value>(i);
        return KeyCode::UNDEFINED;
    }

    geometry::Point2D PointerEvent::local() const
    {
        const auto* node = dynamic_cast<const Node*>(getSource());
        return node != nullptr ? node->sceneToLocal(scene_) : scene_;
    }

    void KeyCombination::require(Modifier modifier)
    {
        switch (modifier.getKey())
        {
        case KeyCode::SHIFT: shift_ = modifier.getValue(); break;
        case KeyCode::ALT: alt_ = modifier.getValue(); break;
        case KeyCode::META: meta_ = modifier.getValue(); break;
        default: control_ = modifier.getValue(); break; // the shortcut key is Control
        }
    }

    KeyCombination::KeyCombination(std::string_view character) : code_(keyOf(character)), character_(character)
    {
        if (code_ == KeyCode::UNDEFINED)
            throw std::invalid_argument("No key has the character '" + std::string(character) + "'");
    }

    KeyCombination KeyCombination::valueOf(std::string_view text)
    {
        KeyCombination result;
        std::string_view rest = text;
        for (;;)
        {
            const auto plus = rest.starts_with('\'') ? std::string_view::npos : rest.find('+', 1); // "Ctrl++" ends with the key '+'
            std::string_view token = rest.substr(0, plus);
            while (!token.empty() && token.front() == ' ')
                token.remove_prefix(1);
            while (!token.empty() && token.back() == ' ')
                token.remove_suffix(1);
            if (plus == std::string_view::npos)
            {
                if (token.size() > 2 && token.front() == '\'' && token.back() == '\'')
                {
                    const KeyCombination key(token.substr(1, token.size() - 2));
                    result.code_ = key.code_;
                    result.character_ = key.character_;
                    return result;
                }
                result.code_ = same(token, "Escape") ? KeyCode::ESCAPE : KeyCode::getKeyCode(token);
                if (result.code_ == KeyCode::UNDEFINED)
                    result.code_ = keyOf(token);
                for (std::size_t i = 0; i < std::size(keyNames) && result.code_ == KeyCode::UNDEFINED; ++i)
                    if (same(keyNames[i].enumerator, token))
                        result.code_ = static_cast<KeyCode::Value>(i);
                if (result.code_ == KeyCode::UNDEFINED)
                    throw std::invalid_argument("Unknown key in combination: '" + std::string(text) + "'");
                return result;
            }
            if (same(token, "shift"))
                result.require(SHIFT_DOWN);
            else if (same(token, "ctrl") || same(token, "control"))
                result.require(CONTROL_DOWN);
            else if (same(token, "alt"))
                result.require(ALT_DOWN);
            else if (same(token, "meta") || same(token, "cmd"))
                result.require(META_DOWN);
            else if (same(token, "shortcut"))
                result.require(SHORTCUT_DOWN);
            else
                throw std::invalid_argument("Unknown modifier in combination: '" + std::string(text) + "'");
            rest.remove_prefix(plus + 1);
        }
    }

    bool KeyCombination::match(const KeyEvent& event) const
    {
        const auto fits = [](ModifierValue wanted, bool down) { return wanted == ModifierValue::ANY || (wanted == ModifierValue::DOWN) == down; };
        return !isNull() && event.getCode() == code_ && fits(shift_, event.isShiftDown()) && fits(control_, event.isControlDown()) && fits(alt_, event.isAltDown()) &&
               fits(meta_, event.isMetaDown());
    }

    std::string KeyCombination::getDisplayText() const
    {
        if (isNull())
            return {};
        std::string result;
        if (control_ == ModifierValue::DOWN)
            result += "Ctrl+";
        if (alt_ == ModifierValue::DOWN)
            result += "Alt+";
        if (shift_ == ModifierValue::DOWN)
            result += "Shift+";
        if (meta_ == ModifierValue::DOWN)
            result += "Meta+";
        if (!character_.empty())
            return result + character_;
        for (const auto& [symbol, code] : symbols)
            if (code == code_ && code != KeyCode::SPACE)
                return result + std::string(symbol);
        return result + std::string(code_.getName());
    }

    std::string KeyCombination::getName() const
    {
        std::string text = getDisplayText();
        if (!character_.empty())
            text.replace(text.size() - character_.size(), character_.size(), "'" + character_ + "'");
        return text;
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
        return !backend_.write || backend_.write(content.getString());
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
