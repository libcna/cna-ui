// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/util/StringConverter.hpp"

namespace cnaui::util::converter
{
    /// Converts one byte; the first one of the text. An empty text gives '\0'.
    class CharacterStringConverter final : public StringConverter<char>
    {
    public:
        [[nodiscard]] std::string toString(const char& value) const override { return value ? std::string(1, value) : std::string(); }
        [[nodiscard]] char fromString(const std::string& text) const override
        {
            const auto at = text.find_first_not_of(" \t");
            return at == std::string::npos ? '\0' : text[at];
        }
    };
}
