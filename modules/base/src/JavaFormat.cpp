// SPDX-License-Identifier: MIT
// Written from the documentation of java.util.Formatter and from the results of String.format() in a JDK 21.
#include "CNAUI/detail/JavaFormat.hpp"

#include <algorithm>
#include <charconv>
#include <cmath>
#include <stdexcept>

namespace cnaui::detail
{
    namespace
    {
        /// The shortest digits that give the number back, and where the decimal point is: 0.d1d2... * 10^point.
        struct Decimal
        {
            std::string digits;
            int point = 0;
        };
        template <typename Number>
        Decimal shortest(Number magnitude)
        {
            char buffer[64];
            const auto end = std::to_chars(buffer, buffer + sizeof buffer, magnitude, std::chars_format::scientific).ptr;
            const std::string_view text(buffer, static_cast<std::size_t>(end - buffer));
            const auto e = text.find('e');
            Decimal result;
            for (const char c : text.substr(0, e))
                if (c != '.')
                    result.digits += c;
            result.point = std::stoi(std::string(text.substr(e + 1))) + 1;
            while (result.digits.size() > 1 && result.digits.back() == '0')
                result.digits.pop_back();
            return result;
        }
        /// Keeps @p count digits, the half going up as in Java.
        void roundTo(Decimal& number, int count)
        {
            if (count < 0)
            {
                number = {"0", 1};
                return;
            }
            if (static_cast<std::size_t>(count) >= number.digits.size())
                return;
            const bool up = number.digits[static_cast<std::size_t>(count)] >= '5';
            number.digits.resize(static_cast<std::size_t>(count));
            if (!up)
                return;
            int i = count - 1;
            for (; i >= 0 && number.digits[static_cast<std::size_t>(i)] == '9'; --i)
                number.digits[static_cast<std::size_t>(i)] = '0';
            if (i >= 0)
                ++number.digits[static_cast<std::size_t>(i)];
            else
            {
                number.digits.insert(number.digits.begin(), '1');
                ++number.point;
            }
        }
        [[nodiscard]] char digit(const Decimal& number, int index) { return index >= 0 && static_cast<std::size_t>(index) < number.digits.size() ? number.digits[static_cast<std::size_t>(index)] : '0'; }
        /// Digits with a point after `number.point` of them and @p fraction digits behind it.
        [[nodiscard]] std::string fixed(Decimal number, int fraction, bool grouped)
        {
            roundTo(number, number.point + fraction);
            std::string whole;
            for (int i = 0; i < number.point; ++i)
                whole += digit(number, i);
            if (whole.empty())
                whole = "0";
            if (grouped)
                for (int i = static_cast<int>(whole.size()) - 3; i > 0; i -= 3)
                    whole.insert(static_cast<std::size_t>(i), ",");
            if (fraction > 0)
            {
                whole += '.';
                for (int i = 0; i < fraction; ++i)
                    whole += digit(number, number.point + i);
            }
            return whole;
        }
        [[nodiscard]] std::string scientific(Decimal number, int fraction, bool upper)
        {
            const bool zero = number.digits.find_first_not_of('0') == std::string::npos;
            roundTo(number, fraction + 1);
            std::string text(1, digit(number, 0));
            if (fraction > 0)
            {
                text += '.';
                for (int i = 1; i <= fraction; ++i)
                    text += digit(number, i);
            }
            const int exponent = zero ? 0 : number.point - 1;
            text += upper ? 'E' : 'e';
            text += exponent < 0 ? '-' : '+';
            const std::string power = std::to_string(std::abs(exponent));
            return text + (power.size() < 2 ? "0" : "") + power;
        }
        template <typename Number>
        std::string javaNumber(Number value)
        {
            if (std::isnan(value))
                return "NaN";
            if (std::isinf(value))
                return value < 0 ? "-Infinity" : "Infinity";
            const std::string sign = std::signbit(value) ? "-" : "";
            const Number magnitude = std::abs(value);
            if (magnitude == 0)
                return sign + "0.0";
            const Decimal number = shortest(magnitude);
            if (magnitude >= Number(1e-3) && magnitude < Number(1e7))
            {
                const int fraction = std::max(1, static_cast<int>(number.digits.size()) - number.point);
                return sign + fixed(number, fraction, false);
            }
            std::string text(1, number.digits[0]);
            text += '.';
            text += number.digits.size() > 1 ? number.digits.substr(1) : "0";
            return sign + text + "E" + std::to_string(number.point - 1);
        }

        struct Spec
        {
            bool left = false, zero = false, plus = false, space = false, group = false, parentheses = false, alternate = false;
            int width = -1, precision = -1;
            char conversion = 0;
        };
        [[nodiscard]] std::string upper(std::string text)
        {
            std::ranges::transform(text, text.begin(), [](unsigned char c) { return static_cast<char>(std::toupper(c)); });
            return text;
        }
        [[nodiscard]] std::string text(const FormatArgument& argument)
        {
            if (const auto* s = std::get_if<std::string>(&argument))
                return *s;
            if (const auto* b = std::get_if<bool>(&argument))
                return *b ? "true" : "false";
            if (const auto* i = std::get_if<long long>(&argument))
                return std::to_string(*i);
            return javaText(std::get<double>(argument));
        }
        [[nodiscard]] double real(const FormatArgument& argument, char conversion)
        {
            if (const auto* d = std::get_if<double>(&argument))
                return *d;
            if (const auto* i = std::get_if<long long>(&argument))
                return static_cast<double>(*i);
            throw std::invalid_argument(std::string("javaFormat: %") + conversion + " needs a number");
        }
        [[nodiscard]] long long whole(const FormatArgument& argument, char conversion)
        {
            if (const auto* i = std::get_if<long long>(&argument))
                return *i;
            if (const auto* d = std::get_if<double>(&argument))
                return std::llround(*d);
            throw std::invalid_argument(std::string("javaFormat: %") + conversion + " needs a number");
        }
        /// Sign and padding around the digits of a number.
        [[nodiscard]] std::string dressed(bool negative, std::string digits, const Spec& spec)
        {
            std::string sign = negative ? (spec.parentheses ? "(" : "-") : spec.plus ? "+" : spec.space ? " " : "";
            if (negative && spec.parentheses)
                digits += ')';
            if (spec.zero && spec.width > 0)
                while (static_cast<int>(sign.size() + digits.size()) < spec.width)
                    digits.insert(digits.begin(), '0');
            return sign + digits;
        }
        [[nodiscard]] std::string one(const Spec& spec, const FormatArgument& argument)
        {
            switch (spec.conversion)
            {
            case 's':
            case 'S':
            {
                std::string result = text(argument);
                if (spec.precision >= 0 && static_cast<std::size_t>(spec.precision) < result.size())
                    result.resize(static_cast<std::size_t>(spec.precision));
                return spec.conversion == 'S' ? upper(result) : result;
            }
            case 'b':
            case 'B':
            {
                const auto* b = std::get_if<bool>(&argument);
                const std::string result = b == nullptr || *b ? "true" : "false";
                return spec.conversion == 'B' ? upper(result) : result;
            }
            case 'c':
            case 'C':
            {
                std::string result;
                if (const auto* s = std::get_if<std::string>(&argument))
                    result = *s;
                else
                {
                    // UTF-8 of the code point.
                    const auto code = static_cast<unsigned long>(whole(argument, spec.conversion));
                    if (code < 0x80)
                        result += static_cast<char>(code);
                    else if (code < 0x800)
                        result = {static_cast<char>(0xC0 | (code >> 6)), static_cast<char>(0x80 | (code & 0x3F))};
                    else if (code < 0x10000)
                        result = {static_cast<char>(0xE0 | (code >> 12)), static_cast<char>(0x80 | ((code >> 6) & 0x3F)), static_cast<char>(0x80 | (code & 0x3F))};
                    else
                        result = {static_cast<char>(0xF0 | (code >> 18)), static_cast<char>(0x80 | ((code >> 12) & 0x3F)), static_cast<char>(0x80 | ((code >> 6) & 0x3F)),
                                  static_cast<char>(0x80 | (code & 0x3F))};
                }
                return spec.conversion == 'C' ? upper(result) : result;
            }
            case 'd':
            {
                const long long value = whole(argument, 'd');
                std::string digits = std::to_string(value < 0 ? -static_cast<unsigned long long>(value) : static_cast<unsigned long long>(value));
                if (spec.group)
                    for (int i = static_cast<int>(digits.size()) - 3; i > 0; i -= 3)
                        digits.insert(static_cast<std::size_t>(i), ",");
                return dressed(value < 0, std::move(digits), spec);
            }
            case 'x':
            case 'X':
            case 'o':
            {
                char buffer[32];
                const auto value = static_cast<unsigned long long>(whole(argument, spec.conversion));
                const auto end = std::to_chars(buffer, buffer + sizeof buffer, value, spec.conversion == 'o' ? 8 : 16).ptr;
                std::string digits(buffer, end);
                if (spec.alternate)
                    digits.insert(0, spec.conversion == 'o' ? "0" : "0x");
                digits = dressed(false, std::move(digits), spec);
                return spec.conversion == 'X' ? upper(digits) : digits;
            }
            case 'f':
            case 'e':
            case 'E':
            case 'g':
            case 'G':
            {
                const double value = real(argument, spec.conversion);
                if (std::isnan(value))
                    return "NaN";
                if (std::isinf(value))
                    return dressed(value < 0, "Infinity", Spec{.plus = spec.plus, .space = spec.space, .parentheses = spec.parentheses});
                const Decimal number = value == 0 ? Decimal{"0", 1} : shortest(std::abs(value));
                const int precision = spec.precision < 0 ? 6 : spec.precision;
                std::string digits;
                if (spec.conversion == 'f')
                    digits = fixed(number, precision, spec.group);
                else if (spec.conversion == 'e' || spec.conversion == 'E')
                    digits = scientific(number, precision, spec.conversion == 'E');
                else
                {
                    // As many digits as the precision says; scientific for very large and very small numbers.
                    const int significant = std::max(1, precision);
                    Decimal rounded = number;
                    roundTo(rounded, significant);
                    const bool plain = value == 0 || (rounded.point > -4 && rounded.point <= significant);
                    digits = plain ? fixed(rounded, std::max(0, significant - rounded.point), spec.group) : scientific(rounded, significant - 1, spec.conversion == 'G');
                }
                // Java writes "-0" for a small negative number that rounds to zero.
                const bool negative = std::signbit(value);
                return dressed(negative, std::move(digits), spec);
            }
            default: throw std::invalid_argument(std::string("javaFormat: unknown conversion %") + spec.conversion);
            }
        }
    }

    std::string javaText(double value) { return javaNumber(value); }
    std::string javaText(float value) { return javaNumber(value); }

    bool isJavaFormat(std::string_view pattern)
    {
        if (pattern.find('{') != std::string_view::npos)
            return false;
        for (std::size_t i = pattern.find('%'); i != std::string_view::npos; i = pattern.find('%', i + 1))
        {
            std::size_t j = i + 1;
            while (j < pattern.size() && std::string_view("-#+ 0,(<$.123456789").find(pattern[j]) != std::string_view::npos)
                ++j;
            if (j < pattern.size() && std::string_view("dsSfeEgGxXocCbBn%").find(pattern[j]) != std::string_view::npos)
                return true;
        }
        return false;
    }

    std::string javaFormat(std::string_view pattern, const std::vector<FormatArgument>& arguments)
    {
        std::string result;
        std::size_t next = 0; // the argument of the next conversion without an index
        for (std::size_t i = 0; i < pattern.size(); ++i)
        {
            if (pattern[i] != '%')
            {
                result += pattern[i];
                continue;
            }
            Spec spec;
            std::size_t index = std::string::npos, j = i + 1;
            const auto number = [&]() {
                int value = 0;
                while (j < pattern.size() && pattern[j] >= '0' && pattern[j] <= '9')
                    value = value * 10 + (pattern[j++] - '0');
                return value;
            };
            // An index is a number followed by '$'.
            if (const std::size_t start = j; j < pattern.size() && pattern[j] >= '1' && pattern[j] <= '9')
            {
                const int value = number();
                if (j < pattern.size() && pattern[j] == '$')
                {
                    index = static_cast<std::size_t>(value - 1);
                    ++j;
                }
                else
                    j = start;
            }
            for (; j < pattern.size(); ++j)
            {
                const char c = pattern[j];
                if (c == '-')
                    spec.left = true;
                else if (c == '0')
                    spec.zero = true;
                else if (c == '+')
                    spec.plus = true;
                else if (c == ' ')
                    spec.space = true;
                else if (c == ',')
                    spec.group = true;
                else if (c == '(')
                    spec.parentheses = true;
                else if (c == '#')
                    spec.alternate = true;
                else
                    break;
            }
            if (j < pattern.size() && pattern[j] >= '1' && pattern[j] <= '9')
                spec.width = number();
            if (j < pattern.size() && pattern[j] == '.')
            {
                ++j;
                spec.precision = number();
            }
            if (j >= pattern.size())
                throw std::invalid_argument("javaFormat: the pattern ends inside a conversion");
            spec.conversion = pattern[j];
            i = j;
            std::string piece;
            if (spec.conversion == '%')
                piece = "%";
            else if (spec.conversion == 'n')
                piece = "\n";
            else
            {
                if (index == std::string::npos)
                    index = next++;
                if (index >= arguments.size())
                    throw std::invalid_argument("javaFormat: there is no argument for a conversion of \"" + std::string(pattern) + "\"");
                piece = one(spec, arguments[index]);
            }
            if (spec.width > 0 && static_cast<int>(piece.size()) < spec.width)
                piece.insert(spec.left ? piece.size() : 0, static_cast<std::size_t>(spec.width) - piece.size(), ' ');
            result += piece;
        }
        return result;
    }
}
