// SPDX-License-Identifier: MIT
#include "CNAUI/detail/text/Unicode.hpp"

#include <algorithm>
#include <cwctype>
#include <hb.h>

namespace cnaui::detail
{
    namespace
    {
        hb_unicode_general_category_t category(char32_t c) { return hb_unicode_general_category(hb_unicode_funcs_get_default(), c); }

        bool extendsGrapheme(char32_t c)
        {
            if (c < 0x300)
                return false;
            const auto cat = category(c);
            return cat == HB_UNICODE_GENERAL_CATEGORY_NON_SPACING_MARK || cat == HB_UNICODE_GENERAL_CATEGORY_ENCLOSING_MARK ||
                   cat == HB_UNICODE_GENERAL_CATEGORY_SPACING_MARK || c == 0x200D || c == 0x200C || (c >= 0x1F3FB && c <= 0x1F3FF) || (c >= 0xE0020 && c <= 0xE007F);
        }
        bool isRegional(char32_t c) { return c >= 0x1F1E6 && c <= 0x1F1FF; }
        bool isPictographic(char32_t c) { return (c >= 0x1F000 && c <= 0x1FAFF) || (c >= 0x2190 && c <= 0x2BFF) || c == 0xA9 || c == 0xAE; }
        bool isIdeographic(char32_t c)
        {
            return (c >= 0x2E80 && c <= 0xA4CF && !(c >= 0x3000 && c <= 0x3002)) || (c >= 0xAC00 && c <= 0xD7A3) || (c >= 0xF900 && c <= 0xFAFF) ||
                   (c >= 0x20000 && c <= 0x3FFFF);
        }
        /// Hangul syllable type: 1 leading, 2 vowel, 3 trailing, 4 LV, 5 LVT.
        int hangul(char32_t c)
        {
            if (c >= 0x1100 && c <= 0x115F)
                return 1;
            if (c >= 0x1160 && c <= 0x11A7)
                return 2;
            if (c >= 0x11A8 && c <= 0x11FF)
                return 3;
            if (c >= 0xAC00 && c <= 0xD7A3)
                return (c - 0xAC00) % 28 == 0 ? 4 : 5;
            return 0;
        }
        int size(std::string_view text) { return static_cast<int>(text.size()); }
        int previousCodePoint(std::string_view text, int position)
        {
            int at = position - 1;
            while (at > 0 && position - at < 4 && (static_cast<unsigned char>(text[static_cast<std::size_t>(at)]) & 0xC0) == 0x80)
                --at;
            return at + decodeAt(text, at).length == position ? at : position - 1;
        }
    }

    CodePoint decodeAt(std::string_view text, int position)
    {
        const auto byte = [&](int i) { return position + i < size(text) ? static_cast<unsigned char>(text[static_cast<std::size_t>(position + i)]) : 0u; };
        const unsigned lead = byte(0);
        if (lead < 0x80)
            return {lead, 1};
        const int length = lead >= 0xC2 && lead <= 0xDF ? 2 : (lead & 0xF0) == 0xE0 ? 3 : lead >= 0xF0 && lead <= 0xF4 ? 4 : 0;
        if (length == 0)
            return {0xFFFD, 1};
        char32_t value = lead & (0x7Fu >> length);
        for (int i = 1; i < length; ++i)
        {
            if ((byte(i) & 0xC0) != 0x80)
                return {0xFFFD, 1};
            value = (value << 6) | (byte(i) & 0x3F);
        }
        const bool overlong = (length == 3 && value < 0x800) || (length == 4 && value < 0x10000);
        if (overlong || value > 0x10FFFF || (value >= 0xD800 && value <= 0xDFFF))
            return {0xFFFD, 1};
        return {value, length};
    }

    void appendUtf8(std::string& out, char32_t c)
    {
        if (c > 0x10FFFF || (c >= 0xD800 && c <= 0xDFFF))
            c = 0xFFFD;
        if (c < 0x80)
            out += static_cast<char>(c);
        else if (c < 0x800)
        {
            out += static_cast<char>(0xC0 | (c >> 6));
            out += static_cast<char>(0x80 | (c & 0x3F));
        }
        else if (c < 0x10000)
        {
            out += static_cast<char>(0xE0 | (c >> 12));
            out += static_cast<char>(0x80 | ((c >> 6) & 0x3F));
            out += static_cast<char>(0x80 | (c & 0x3F));
        }
        else
        {
            out += static_cast<char>(0xF0 | (c >> 18));
            out += static_cast<char>(0x80 | ((c >> 12) & 0x3F));
            out += static_cast<char>(0x80 | ((c >> 6) & 0x3F));
            out += static_cast<char>(0x80 | (c & 0x3F));
        }
    }

    int nextGrapheme(std::string_view text, int position)
    {
        if (position >= size(text))
            return size(text);
        auto [previous, length] = decodeAt(text, position);
        int at = position + length;
        const bool pictographic = isPictographic(previous);
        if (previous == '\r' && at < size(text) && text[static_cast<std::size_t>(at)] == '\n')
            return at + 1;
        if (previous < 0x20)
            return at;
        bool flag = isRegional(previous);
        while (at < size(text))
        {
            const auto [c, n] = decodeAt(text, at);
            const int h = hangul(previous), k = hangul(c);
            const bool syllable = (h == 1 && (k == 1 || k == 2 || k >= 4)) || ((h == 2 || h == 4) && (k == 2 || k == 3)) || ((h == 3 || h == 5) && k == 3);
            const bool joined = previous == 0x200D && pictographic && isPictographic(c);
            const bool secondOfFlag = flag && isRegional(c);
            if (!extendsGrapheme(c) && !syllable && !joined && !secondOfFlag)
                break;
            if (secondOfFlag)
                flag = false;
            previous = c;
            at += n;
        }
        return at;
    }

    int graphemeBoundary(std::string_view text, int position)
    {
        position = std::clamp(position, 0, size(text));
        if (position == 0 || position == size(text))
            return position;
        // Start again from a line break or from far enough before, then walk forwards.
        int start = position;
        for (int i = 0; i < 64 && start > 0; ++i)
        {
            start = previousCodePoint(text, start);
            if (text[static_cast<std::size_t>(start)] == '\n' && start + 1 <= position)
            {
                ++start;
                break;
            }
        }
        for (;;)
        {
            const int next = nextGrapheme(text, start);
            if (next > position)
                return start;
            start = next;
            if (start == position)
                return start;
        }
    }

    int previousGrapheme(std::string_view text, int position) { return position <= 0 ? 0 : graphemeBoundary(text, std::min(position, size(text)) - 1); }

    bool isSpace(char32_t c) { return c == ' ' || (c >= 9 && c <= 13) || (c > 0x7F && c != 0xA0 && c != 0x202F && category(c) == HB_UNICODE_GENERAL_CATEGORY_SPACE_SEPARATOR); }

    bool isWordCharacter(char32_t c)
    {
        if (c < 0x80)
            return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_';
        const auto cat = category(c);
        return (cat >= HB_UNICODE_GENERAL_CATEGORY_LOWERCASE_LETTER && cat <= HB_UNICODE_GENERAL_CATEGORY_UPPERCASE_LETTER) ||
               cat == HB_UNICODE_GENERAL_CATEGORY_MODIFIER_LETTER || cat == HB_UNICODE_GENERAL_CATEGORY_TITLECASE_LETTER ||
               cat == HB_UNICODE_GENERAL_CATEGORY_OTHER_LETTER || cat == HB_UNICODE_GENERAL_CATEGORY_SPACING_MARK ||
               cat == HB_UNICODE_GENERAL_CATEGORY_NON_SPACING_MARK || cat == HB_UNICODE_GENERAL_CATEGORY_DECIMAL_NUMBER;
    }

    int endOfWord(std::string_view text, int position)
    {
        const auto skip = [&](auto predicate) {
            while (position < size(text) && predicate(decodeAt(text, position).value))
                position = nextGrapheme(text, position);
        };
        skip([](char32_t c) { return isSpace(c); });
        if (position < size(text) && isWordCharacter(decodeAt(text, position).value))
            skip([](char32_t c) { return isWordCharacter(c); });
        else
            skip([](char32_t c) { return !isWordCharacter(c) && !isSpace(c); });
        return position;
    }

    int nextWord(std::string_view text, int position)
    {
        const auto skip = [&](auto predicate) {
            while (position < size(text) && predicate(decodeAt(text, position).value))
                position = nextGrapheme(text, position);
        };
        if (position < size(text) && isWordCharacter(decodeAt(text, position).value))
            skip([](char32_t c) { return isWordCharacter(c); });
        else
            skip([](char32_t c) { return !isWordCharacter(c) && !isSpace(c); });
        skip([](char32_t c) { return isSpace(c); });
        return position;
    }

    int previousWord(std::string_view text, int position)
    {
        const auto before = [&] { return decodeAt(text, previousCodePoint(text, position)).value; };
        while (position > 0 && isSpace(before()))
            position = previousGrapheme(text, position);
        if (position > 0 && isWordCharacter(before()))
            while (position > 0 && isWordCharacter(before()))
                position = previousGrapheme(text, position);
        else
            while (position > 0 && !isWordCharacter(before()) && !isSpace(before()))
                position = previousGrapheme(text, position);
        return position;
    }

    bool canBreakBetween(char32_t before, char32_t after)
    {
        if (isSpace(after))
            return false;
        if (isSpace(before) || before == 0x200B)
            return true;
        if (before == '-' || before == 0x2010 || before == 0x2013 || before == 0x2014)
            return isWordCharacter(after) && !(after >= '0' && after <= '9');
        const auto closing = [](char32_t c) {
            const auto cat = c < 0x80 ? HB_UNICODE_GENERAL_CATEGORY_OTHER_LETTER : category(c);
            return cat == HB_UNICODE_GENERAL_CATEGORY_CLOSE_PUNCTUATION || cat == HB_UNICODE_GENERAL_CATEGORY_OTHER_PUNCTUATION || cat == HB_UNICODE_GENERAL_CATEGORY_FINAL_PUNCTUATION ||
                   c == ')' || c == ',' || c == '.' || c == '!' || c == '?' || c == ':' || c == ';' || (c >= 0x3001 && c <= 0x3002) || c == 0x30FC;
        };
        const auto opening = [](char32_t c) { return c == '(' || (c >= 0x80 && category(c) == HB_UNICODE_GENERAL_CATEGORY_OPEN_PUNCTUATION); };
        return (isIdeographic(before) || isIdeographic(after)) && !closing(after) && !opening(before);
    }

    std::uint32_t scriptOf(char32_t c)
    {
        const hb_script_t script = hb_unicode_script(hb_unicode_funcs_get_default(), c);
        return script == HB_SCRIPT_COMMON || script == HB_SCRIPT_INHERITED || script == HB_SCRIPT_UNKNOWN ? 0u : static_cast<std::uint32_t>(script);
    }

    BidiKind bidiKind(char32_t c)
    {
        if (c >= '0' && c <= '9')
            return BidiKind::Number;
        if (c < 0x80)
            return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ? BidiKind::Left : BidiKind::Neutral;
        if (c == 0x200E)
            return BidiKind::Left;
        if (c == 0x200F)
            return BidiKind::Right;
        const auto cat = category(c);
        if (cat == HB_UNICODE_GENERAL_CATEGORY_DECIMAL_NUMBER)
            return BidiKind::Number;
        const auto script = scriptOf(c);
        if (script == 0 || cat >= HB_UNICODE_GENERAL_CATEGORY_CONNECT_PUNCTUATION)
            return BidiKind::Neutral;
        return hb_script_get_horizontal_direction(static_cast<hb_script_t>(script)) == HB_DIRECTION_RTL ? BidiKind::Right : BidiKind::Left;
    }

    char32_t mirrored(char32_t c) { return hb_unicode_mirroring(hb_unicode_funcs_get_default(), c); }

    std::string toUpper(std::string_view text)
    {
        std::string result;
        for (int at = 0; at < size(text);)
        {
            const auto [c, n] = decodeAt(text, at);
            const bool small = c < 0x80;
            appendUtf8(result, small ? static_cast<char32_t>(std::toupper(static_cast<int>(c))) : static_cast<char32_t>(std::towupper(static_cast<std::wint_t>(c))));
            at += n;
        }
        return result;
    }
}
