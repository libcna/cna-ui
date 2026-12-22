// SPDX-License-Identifier: MIT
#include <algorithm>
#include <cctype>
#include <stdexcept>

#include "CNAUI/scene/Node.hpp"
#include "CNAUI/scene/input/Clipboard.hpp"
#include "CNAUI/scene/input/KeyCombination.hpp"

namespace cnaui::scene::input
{
    namespace
    {
        struct KeyNames
        {
            std::string_view enumerator, name;
        };
        constexpr KeyNames keyNames[] = {
#define CNAUI_KEY(key, name) {#key, name},
#include "CNAUI/scene/input/KeyCodes.inc"
#undef CNAUI_KEY
        };

        bool same(std::string_view a, std::string_view b)
        {
            return std::ranges::equal(a, b, [](unsigned char x, unsigned char y) { return std::tolower(x) == std::tolower(y); });
        }
    }

    std::string_view getName(KeyCode code) { return keyNames[static_cast<std::size_t>(code)].name; }
    std::string_view toString(KeyCode code) { return keyNames[static_cast<std::size_t>(code)].enumerator; }
    KeyCode getKeyCode(std::string_view name)
    {
        for (std::size_t i = 0; i < std::size(keyNames); ++i)
            if (same(keyNames[i].name, name))
                return static_cast<KeyCode>(i);
        return KeyCode::UNDEFINED;
    }

    geometry::Point2D PointerEvent::local() const
    {
        const auto* node = dynamic_cast<const Node*>(getSource());
        return node != nullptr ? node->sceneToLocal(scene_) : scene_;
    }

    void KeyCombination::require(Modifier modifier)
    {
        const bool any = modifier >= Modifier::SHORTCUT_ANY;
        const auto value = any ? ModifierValue::ANY : ModifierValue::DOWN;
        switch (any ? static_cast<Modifier>(static_cast<int>(modifier) - static_cast<int>(Modifier::SHORTCUT_ANY)) : modifier)
        {
        case Modifier::SHIFT_DOWN: shift_ = value; break;
        case Modifier::ALT_DOWN: alt_ = value; break;
        case Modifier::META_DOWN: meta_ = value; break;
        default: control_ = value; break; // the shortcut key is Control
        }
    }

    KeyCombination KeyCombination::valueOf(std::string_view text)
    {
        KeyCombination result;
        std::string_view rest = text;
        for (;;)
        {
            const auto plus = rest.find('+', 1); // "Ctrl++" ends with the key '+'
            std::string_view token = rest.substr(0, plus);
            while (!token.empty() && token.front() == ' ')
                token.remove_prefix(1);
            while (!token.empty() && token.back() == ' ')
                token.remove_suffix(1);
            if (plus == std::string_view::npos)
            {
                static constexpr std::pair<std::string_view, KeyCode> symbols[] = {
                    {"+", KeyCode::PLUS}, {"-", KeyCode::MINUS}, {",", KeyCode::COMMA}, {".", KeyCode::PERIOD}, {"/", KeyCode::SLASH}, {";", KeyCode::SEMICOLON}, {"=", KeyCode::EQUALS}, {"Escape", KeyCode::ESCAPE}};
                result.code_ = getKeyCode(token);
                for (const auto& [symbol, code] : symbols)
                    if (same(symbol, token))
                        result.code_ = code;
                for (std::size_t i = 0; i < std::size(keyNames) && result.code_ == KeyCode::UNDEFINED; ++i)
                    if (same(keyNames[i].enumerator, token))
                        result.code_ = static_cast<KeyCode>(i);
                if (result.code_ == KeyCode::UNDEFINED)
                    throw std::invalid_argument("Unknown key in combination: '" + std::string(text) + "'");
                return result;
            }
            if (same(token, "shift"))
                result.require(Modifier::SHIFT_DOWN);
            else if (same(token, "ctrl") || same(token, "control"))
                result.require(Modifier::CONTROL_DOWN);
            else if (same(token, "alt"))
                result.require(Modifier::ALT_DOWN);
            else if (same(token, "meta") || same(token, "cmd"))
                result.require(Modifier::META_DOWN);
            else if (same(token, "shortcut"))
                result.require(Modifier::SHORTCUT_DOWN);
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
        static constexpr std::pair<KeyCode, std::string_view> symbols[] = {{KeyCode::PLUS, "+"}, {KeyCode::MINUS, "-"}, {KeyCode::COMMA, ","}, {KeyCode::PERIOD, "."}, {KeyCode::SLASH, "/"}, {KeyCode::EQUALS, "="}};
        for (const auto& [code, symbol] : symbols)
            if (code == code_)
                return result + std::string(symbol);
        return result + std::string(input::getName(code_));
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
