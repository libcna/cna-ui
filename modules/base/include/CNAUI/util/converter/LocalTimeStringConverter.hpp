// SPDX-License-Identifier: MIT
#pragma once

#include <chrono>

#include "CNAUI/detail/Patterns.hpp"
#include "CNAUI/util/StringConverter.hpp"

namespace cnaui::util::converter
{
    /// Converts times of a day, given as the seconds since midnight. The pattern has `H` for hours from 0 to 23, `h` with
    /// `a` for hours from 1 to 12 with AM or PM, `m` for minutes and `s` for seconds: "HH:mm:ss", "h:mm a".
    class LocalTimeStringConverter final : public StringConverter<std::chrono::seconds>
    {
    public:
        using LocalTime = std::chrono::seconds;
        explicit LocalTimeStringConverter(std::string pattern = "HH:mm") : pattern_(std::move(pattern)) {}
        [[nodiscard]] std::string toString(const LocalTime& time) const override
        {
            const auto s = static_cast<int>(time.count());
            return detail::formatDateTime(pattern_, {0, 1, 1, s / 3600, s / 60 % 60, s % 60});
        }
        /// An empty text is midnight. Text that is not a time throws std::invalid_argument.
        [[nodiscard]] LocalTime fromString(const std::string& text) const override
        {
            if (detail::isBlank(text))
                return LocalTime{};
            const auto f = detail::parseDateTime(pattern_, text);
            return LocalTime(f.hour * 3600 + f.minute * 60 + f.second);
        }

    private:
        std::string pattern_;
    };
}
