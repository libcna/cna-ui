// SPDX-License-Identifier: MIT
#include "CNAUI/detail/Numbers.hpp"
#include "CNAUI/detail/Patterns.hpp"

#include <algorithm>
#include <charconv>
#include <chrono>
#include <cmath>
#include <format>
#include <stdexcept>

namespace cnaui::detail
{
    namespace
    {
        constexpr std::string_view INFINITE = "∞";
        bool isDigit(char c) { return c >= '0' && c <= '9'; }

        /// Reads quoted and plain text up to the number or the end.
        std::string affix(std::string_view pattern, std::size_t& at, double& multiplier)
        {
            std::string result;
            bool quoted = false;
            for (; at < pattern.size(); ++at)
            {
                const char c = pattern[at];
                if (c == '\'')
                {
                    if (at + 1 < pattern.size() && pattern[at + 1] == '\'')
                        result += pattern[++at];
                    else
                        quoted = !quoted;
                    continue;
                }
                if (!quoted && (c == '#' || c == '0' || c == ',' || c == '.' || c == ';'))
                    break;
                if (!quoted && c == '%')
                    multiplier = 100;
                result += c;
            }
            if (quoted)
                throw std::invalid_argument("Pattern of numbers: a quote is not closed");
            return result;
        }
    }

    NumberPattern::NumberPattern(std::string_view pattern)
    {
        std::size_t at = 0;
        prefix_ = affix(pattern, at, multiplier_);
        bool fraction = false;
        int sinceComma = -1;
        for (; at < pattern.size(); ++at)
        {
            const char c = pattern[at];
            if (c == '.')
                fraction = true;
            else if (c == ',')
                sinceComma = 0;
            else if (c == '#' || c == '0')
            {
                if (fraction)
                {
                    ++maxFraction_;
                    if (c == '0')
                        minFraction_ = maxFraction_;
                }
                else
                {
                    minInteger_ += c == '0';
                    if (sinceComma >= 0)
                        ++sinceComma;
                }
            }
            else
                break;
        }
        grouping_ = std::max(0, sinceComma);
        suffix_ = affix(pattern, at, multiplier_);
        negativePrefix_ = "-" + prefix_;
        negativeSuffix_ = suffix_;
        if (at < pattern.size() && pattern[at] == ';')
        {
            double ignored = 1;
            negativePrefix_ = affix(pattern, ++at, ignored);
            while (at < pattern.size() && std::string_view("#0,.").contains(pattern[at]))
                ++at;
            negativeSuffix_ = affix(pattern, at, ignored);
        }
        if (at != pattern.size())
            throw std::invalid_argument("Pattern of numbers: \"" + std::string(pattern) + "\"");
    }

    std::string NumberPattern::format(double value) const
    {
        if (std::isnan(value))
            return "NaN";
        const bool negative = std::signbit(value);
        std::string digits;
        if (std::isinf(value))
            digits = INFINITE;
        else
        {
            digits = std::format("{:.{}f}", std::abs(value) * multiplier_, maxFraction_);
            auto point = std::min(digits.find('.'), digits.size());
            while (digits.size() > point + 1 + static_cast<std::size_t>(minFraction_) && digits.back() == '0')
                digits.pop_back();
            if (digits.back() == '.')
                digits.pop_back();
            if (minInteger_ == 0 && digits.starts_with("0."))
            {
                digits.erase(0, 1);
                point = 0;
            }
            if (point < static_cast<std::size_t>(minInteger_))
            {
                digits.insert(0, static_cast<std::size_t>(minInteger_) - point, '0');
                point = static_cast<std::size_t>(minInteger_);
            }
            if (grouping_ > 0)
                for (auto i = point; i > static_cast<std::size_t>(grouping_);)
                    digits.insert(i -= static_cast<std::size_t>(grouping_), 1, ',');
        }
        return (negative ? negativePrefix_ : prefix_) + digits + (negative ? negativeSuffix_ : suffix_);
    }

    std::optional<double> NumberPattern::parse(std::string_view text) const
    {
        const auto read = [&](std::string_view prefix, std::string_view suffix) -> std::optional<double> {
            if (!text.starts_with(prefix))
                return std::nullopt;
            auto rest = text.substr(prefix.size());
            if (rest.starts_with(INFINITE) && rest.substr(INFINITE.size()).starts_with(suffix))
                return HUGE_VAL;
            std::string digits;
            bool point = false, any = false;
            std::size_t at = 0;
            for (; at < rest.size(); ++at)
            {
                if (isDigit(rest[at]))
                    any = true;
                else if (rest[at] == '.' && !point)
                    point = true;
                else if (rest[at] == ',' && !point && grouping_ > 0)
                    continue;
                else
                    break;
                digits += rest[at];
            }
            double value = 0;
            if (!any || !rest.substr(at).starts_with(suffix))
                return std::nullopt;
            cnaui::detail::fromChars(digits.data(), digits.data() + digits.size(), value);
            return value / multiplier_;
        };
        if (const auto value = read(prefix_, suffix_))
            return value;
        if (const auto value = read(negativePrefix_, negativeSuffix_))
            return -*value;
        return std::nullopt;
    }

    bool isBlank(std::string_view text) { return text.find_first_not_of(" \t") == std::string_view::npos; }

    namespace
    {
        /// Calls field(letter, count) and literal(character) for the parts of a pattern.
        template <typename Field, typename Literal>
        void walk(std::string_view pattern, Field field, Literal literal)
        {
            bool quoted = false;
            for (std::size_t i = 0; i < pattern.size();)
            {
                const char c = pattern[i];
                if (c == '\'')
                {
                    if (i + 1 < pattern.size() && pattern[i + 1] == '\'')
                        literal(pattern[i++]);
                    else
                        quoted = !quoted;
                    ++i;
                }
                else if (quoted || !((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z')))
                {
                    literal(c);
                    ++i;
                }
                else
                {
                    const auto start = i;
                    while (i < pattern.size() && pattern[i] == c)
                        ++i;
                    if (!std::string_view("yMdHhmsa").contains(c))
                        throw std::invalid_argument(std::string("Pattern of dates and times: unknown letter ") + c);
                    field(c, static_cast<int>(i - start));
                }
            }
        }
    }

    std::string formatDateTime(std::string_view pattern, const DateTimeFields& f)
    {
        std::string result;
        walk(
            pattern,
            [&](char c, int width) {
                if (c == 'a')
                {
                    result += f.hour < 12 ? "AM" : "PM";
                    return;
                }
                const int value = c == 'y' ? (width == 2 ? f.year % 100 : f.year) : c == 'M' ? f.month : c == 'd' ? f.day
                    : c == 'H' ? f.hour : c == 'h' ? (f.hour + 11) % 12 + 1 : c == 'm' ? f.minute : f.second;
                result += std::format("{:0{}}", value, width);
            },
            [&](char c) { result += c; });
        return result;
    }

    DateTimeFields parseDateTime(std::string_view pattern, const std::string& text)
    {
        const auto fail = [&] { throw std::invalid_argument("\"" + text + "\" is not of the form " + std::string(pattern)); };
        std::size_t at = 0;
        const auto skip = [&] {
            while (at < text.size() && text[at] == ' ')
                ++at;
        };
        DateTimeFields f;
        std::optional<bool> afternoon;
        bool half = false;
        skip();
        walk(
            pattern,
            [&](char c, int width) {
                if (c == 'a')
                {
                    const auto word = text.substr(at, 2);
                    if (word != "AM" && word != "PM" && word != "am" && word != "pm")
                        fail();
                    afternoon = word[0] == 'P' || word[0] == 'p';
                    at += 2;
                    return;
                }
                int value = 0;
                const auto read = std::from_chars(text.data() + at, text.data() + text.size(), value);
                if (read.ec != std::errc() || value < 0)
                    fail();
                at = static_cast<std::size_t>(read.ptr - text.data());
                switch (c)
                {
                case 'y': f.year = width == 2 && value < 100 ? 2000 + value : value; break;
                case 'M': f.month = value; break;
                case 'd': f.day = value; break;
                case 'm': f.minute = value; break;
                case 's': f.second = value; break;
                default:
                    f.hour = value;
                    half = c == 'h';
                    if (half && (value < 1 || value > 12))
                        fail();
                }
            },
            [&](char c) {
                if (c == ' ')
                    return skip();
                if (at >= text.size() || text[at] != c)
                    fail();
                ++at;
            });
        skip();
        if (half)
            f.hour = f.hour % 12 + (afternoon.value_or(false) ? 12 : 0);
        const std::chrono::year_month_day date{std::chrono::year(f.year), std::chrono::month(static_cast<unsigned>(f.month)), std::chrono::day(static_cast<unsigned>(f.day))};
        if (at != text.size() || !date.ok() || f.hour > 23 || f.minute > 59 || f.second > 59)
            fail();
        return f;
    }
}
