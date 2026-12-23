// SPDX-License-Identifier: MIT
#include "CNAUI/detail/JavaFormat.hpp"
#include "CNAUI/detail/Numbers.hpp"
#include "CNAUI/util/Duration.hpp"

#include <cctype>
#include <charconv>
#include <format>
#include <stdexcept>

namespace cnaui::util
{
    Duration Duration::valueOf(std::string_view text)
    {
        // As in JavaFX: an optional minus, digits with at most one point, and the unit at once; no exponent, no blanks.
        std::size_t at = !text.empty() && text.front() == '-' ? 1 : 0, digits = 0, points = 0;
        for (; at < text.size() && (std::isdigit(static_cast<unsigned char>(text[at])) || text[at] == '.'); ++at)
            text[at] == '.' ? ++points : ++digits;
        std::string number = "0" + std::string(text.substr(text.starts_with('-') ? 1 : 0, at - (text.starts_with('-') ? 1 : 0))); // ".5" is 0.5
        if (number.back() == '.')
            number += '0'; // "5." is 5
        double value = 0.0;
        const auto [end, error] = cnaui::detail::fromChars(number.data(), number.data() + number.size(), value);
        if (text.starts_with('-'))
            value = -value;
        const std::string_view unit = text.substr(at);
        if (error == std::errc() && end == number.data() + number.size() && digits > 0 && points <= 1)
        {
            if (unit == "ms")
                return millis(value);
            if (unit == "s")
                return seconds(value);
            if (unit == "m")
                return minutes(value);
            if (unit == "h")
                return hours(value);
        }
        throw std::invalid_argument("Invalid duration: '" + std::string(text) + "'");
    }

    std::string Duration::toString() const
    {
        if (isIndefinite())
            return "INDEFINITE";
        if (isUnknown())
            return "UNKNOWN";
        return cnaui::detail::javaText(millis_) + " ms"; // "1500.0 ms", as JavaFX writes it
    }
}
