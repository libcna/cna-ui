// SPDX-License-Identifier: MIT
#pragma once

#include <chrono>

#include "CNAUI/detail/Patterns.hpp"
#include "CNAUI/util/StringConverter.hpp"

namespace cnaui::util::converter
{
    /// Converts dates. The pattern has `y` for the year, `M` for the month and `d` for the day, and as
    /// many letters as digits are wanted at least: "yyyy-MM-dd", "d. M. yyyy". A year of two digits
    /// is read as one from 2000 to 2099. There are no names of months.
    class LocalDateStringConverter final : public StringConverter<std::chrono::year_month_day>
    {
    public:
        using LocalDate = std::chrono::year_month_day;
        explicit LocalDateStringConverter(std::string pattern = "yyyy-MM-dd") : pattern_(std::move(pattern)) {}
        [[nodiscard]] std::string toString(const LocalDate& date) const override
        {
            if (!date.ok())
                return {};
            return detail::formatDateTime(pattern_, {static_cast<int>(date.year()), static_cast<int>(static_cast<unsigned>(date.month())), static_cast<int>(static_cast<unsigned>(date.day()))});
        }
        /// An empty text is no date: LocalDate{}. Text that is not a date throws std::invalid_argument.
        [[nodiscard]] LocalDate fromString(const std::string& text) const override
        {
            if (detail::isBlank(text))
                return LocalDate{};
            const auto f = detail::parseDateTime(pattern_, text);
            return {std::chrono::year(f.year), std::chrono::month(static_cast<unsigned>(f.month)), std::chrono::day(static_cast<unsigned>(f.day))};
        }

    private:
        std::string pattern_;
    };
}
