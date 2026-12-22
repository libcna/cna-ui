// SPDX-License-Identifier: MIT
#pragma once

#include <chrono>

#include "CNAUI/detail/Patterns.hpp"
#include "CNAUI/util/StringConverter.hpp"

namespace cnaui::util::converter
{
    /// Converts dates with a time, without a time zone. The letters of the pattern are those of
    /// LocalDateStringConverter and LocalTimeStringConverter; other letters are quoted: "yyyy-MM-dd'T'HH:mm".
    class LocalDateTimeStringConverter final : public StringConverter<std::chrono::local_seconds>
    {
    public:
        using LocalDateTime = std::chrono::local_seconds;
        explicit LocalDateTimeStringConverter(std::string pattern = "yyyy-MM-dd HH:mm") : pattern_(std::move(pattern)) {}
        [[nodiscard]] std::string toString(const LocalDateTime& value) const override
        {
            const auto day = std::chrono::floor<std::chrono::days>(value);
            const std::chrono::year_month_day date(day);
            const auto s = static_cast<int>((value - day).count());
            return detail::formatDateTime(pattern_, {static_cast<int>(date.year()), static_cast<int>(static_cast<unsigned>(date.month())), static_cast<int>(static_cast<unsigned>(date.day())), s / 3600, s / 60 % 60, s % 60});
        }
        /// An empty text gives LocalDateTime{}. Other text that does not fit throws std::invalid_argument.
        [[nodiscard]] LocalDateTime fromString(const std::string& text) const override
        {
            if (detail::isBlank(text))
                return LocalDateTime{};
            const auto f = detail::parseDateTime(pattern_, text);
            const std::chrono::year_month_day date{std::chrono::year(f.year), std::chrono::month(static_cast<unsigned>(f.month)), std::chrono::day(static_cast<unsigned>(f.day))};
            return std::chrono::local_days(date) + std::chrono::seconds(f.hour * 3600 + f.minute * 60 + f.second);
        }

    private:
        std::string pattern_;
    };
}
