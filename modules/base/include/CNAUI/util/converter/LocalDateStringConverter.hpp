// SPDX-License-Identifier: MIT
#pragma once

#include <charconv>
#include <chrono>
#include <format>
#include <stdexcept>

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
            std::string result;
            for (std::size_t i = 0; i < pattern_.size();)
            {
                const char c = pattern_[i];
                if (!isField(c))
                {
                    result += pattern_[i++];
                    continue;
                }
                const int width = run(i);
                int value = c == 'y' ? static_cast<int>(date.year()) : c == 'M' ? static_cast<int>(static_cast<unsigned>(date.month())) : static_cast<int>(static_cast<unsigned>(date.day()));
                if (c == 'y' && width == 2)
                    value %= 100;
                result += std::format("{:0{}}", value, width);
            }
            return result;
        }
        /// An empty text is no date: LocalDate{}. Text that is not a date throws std::invalid_argument.
        [[nodiscard]] LocalDate fromString(const std::string& text) const override
        {
            const auto skip = [&](std::size_t& at) {
                while (at < text.size() && text[at] == ' ')
                    ++at;
            };
            std::size_t at = 0;
            skip(at);
            if (at == text.size())
                return LocalDate{};
            int year = 0, month = 0, day = 0;
            for (std::size_t i = 0; i < pattern_.size();)
            {
                const char c = pattern_[i];
                if (c == ' ')
                {
                    skip(at);
                    ++i;
                    continue;
                }
                if (!isField(c))
                {
                    if (at >= text.size() || text[at] != c)
                        fail(text);
                    ++at;
                    ++i;
                    continue;
                }
                const int width = run(i);
                int value = 0;
                const auto read = std::from_chars(text.data() + at, text.data() + text.size(), value);
                if (read.ec != std::errc() || value < 0)
                    fail(text);
                at = static_cast<std::size_t>(read.ptr - text.data());
                (c == 'y' ? year : c == 'M' ? month : day) = c == 'y' && width == 2 && value < 100 ? 2000 + value : value;
            }
            skip(at);
            const LocalDate result{std::chrono::year(year), std::chrono::month(static_cast<unsigned>(month)), std::chrono::day(static_cast<unsigned>(day))};
            if (at != text.size() || !result.ok())
                fail(text);
            return result;
        }

    private:
        static bool isField(char c) { return c == 'y' || c == 'M' || c == 'd'; }
        /// The number of equal letters from @p i on, which moves behind them.
        [[nodiscard]] int run(std::size_t& i) const
        {
            const std::size_t start = i;
            while (i < pattern_.size() && pattern_[i] == pattern_[start])
                ++i;
            return static_cast<int>(i - start);
        }
        [[noreturn]] static void fail(const std::string& text) { throw std::invalid_argument("Not a date: " + text); }
        std::string pattern_;
    };
}
