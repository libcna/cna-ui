// SPDX-License-Identifier: MIT
#pragma once

#include <stdexcept>

#include "CNAUI/detail/Patterns.hpp"
#include "CNAUI/util/StringConverter.hpp"

namespace cnaui::util::converter
{
    /// Converts numbers in the notation of java.text.DecimalFormat, without exponents: "#,##0.###", "0.00 'kg'".
    /// The separators are always those of English.
    class NumberStringConverter : public StringConverter<double>
    {
    public:
        explicit NumberStringConverter(const std::string& pattern = "#,##0.###") : pattern_(pattern) {}
        [[nodiscard]] std::string toString(const double& value) const override { return pattern_.format(value); }
        /// Reads a number at the beginning of the text. Empty text is 0, other text throws std::invalid_argument.
        [[nodiscard]] double fromString(const std::string& text) const override
        {
            if (detail::isBlank(text))
                return 0;
            const auto from = text.find_first_not_of(" \t"), to = text.find_last_not_of(" \t");
            if (const auto value = pattern_.parse(std::string_view(text).substr(from, to - from + 1)))
                return *value;
            throw std::invalid_argument("Unparseable number: \"" + text + "\"");
        }

    private:
        detail::NumberPattern pattern_;
    };
}
