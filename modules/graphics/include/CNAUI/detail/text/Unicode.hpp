// SPDX-License-Identifier: MIT
#pragma once

#include <cstdint>
#include <string>
#include <string_view>

/// UTF-8 text helpers. Positions are byte offsets; invalid bytes are read as U+FFFD, one at a time.
namespace cnaui::detail
{
    struct CodePoint
    {
        char32_t value;
        int length; ///< bytes
    };
    [[nodiscard]] CodePoint decodeAt(std::string_view text, int position);
    void appendUtf8(std::string& out, char32_t codePoint);

    /// Moves to the end of the user-perceived character (grapheme cluster) that starts at @p position.
    [[nodiscard]] int nextGrapheme(std::string_view text, int position);
    [[nodiscard]] int previousGrapheme(std::string_view text, int position);
    /// The nearest grapheme boundary at or before @p position.
    [[nodiscard]] int graphemeBoundary(std::string_view text, int position);

    [[nodiscard]] bool isSpace(char32_t c);
    [[nodiscard]] bool isWordCharacter(char32_t c);
    /// Start of the next word: skips the rest of this word and the blanks after it.
    [[nodiscard]] int nextWord(std::string_view text, int position);
    [[nodiscard]] int endOfWord(std::string_view text, int position);
    [[nodiscard]] int previousWord(std::string_view text, int position);

    /// Whether a line may break between two adjacent characters.
    [[nodiscard]] bool canBreakBetween(char32_t before, char32_t after);

    enum class BidiKind { Left, Right, Number, Neutral };
    [[nodiscard]] BidiKind bidiKind(char32_t c);
    /// ISO 15924 tag as used by HarfBuzz; common and inherited characters give 0.
    [[nodiscard]] std::uint32_t scriptOf(char32_t c);
    [[nodiscard]] char32_t mirrored(char32_t c);
    [[nodiscard]] std::string toUpper(std::string_view text);
}
