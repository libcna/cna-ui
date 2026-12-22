// SPDX-License-Identifier: MIT
#pragma once

#include <cerrno>
#include <charconv>
#include <cmath>
#include <concepts>
#include <cstdlib>
#include <string>
#include <system_error>
#include <version>

#if !(defined(__cpp_lib_to_chars) && __cpp_lib_to_chars >= 201611L) && (defined(__APPLE__) || defined(__FreeBSD__))
#include <xlocale.h>
#endif

namespace cnaui::detail
{
    /// std::from_chars, also for floating point where the standard library has it for whole numbers only, as
    /// libc++ did for a long time. The rules are those of std::from_chars: no white space and no plus sign before the
    /// number, and the longest beginning that is a number is read.
    template <std::integral T>
    std::from_chars_result fromChars(const char* first, const char* last, T& value, int base = 10)
    {
        return std::from_chars(first, last, value, base);
    }
    template <std::floating_point T>
    std::from_chars_result fromChars(const char* first, const char* last, T& value, std::chars_format format = std::chars_format::general)
    {
#if defined(__cpp_lib_to_chars) && __cpp_lib_to_chars >= 201611L
        return std::from_chars(first, last, value, format);
#else
        // What can belong to the number: strtod() would also take white space, a plus sign, hexadecimal digits and,
        // for the fixed format, an exponent.
        const char* end = first;
        if (end != last && *end == '-')
            ++end;
        const auto letter = [](char c) { return static_cast<char>(c | 0x20); };
        if (end != last && (letter(*end) == 'i' || letter(*end) == 'n'))
            while (end != last && letter(*end) >= 'a' && letter(*end) <= 'z')
                ++end;
        else
        {
            const auto digits = [&] {
                while (end != last && *end >= '0' && *end <= '9')
                    ++end;
            };
            digits();
            if (end != last && *end == '.')
            {
                ++end;
                digits();
            }
            if (format != std::chars_format::fixed && end != last && letter(*end) == 'e')
            {
                const char* exponent = end + 1;
                if (exponent != last && (*exponent == '+' || *exponent == '-'))
                    ++exponent;
                if (exponent != last && *exponent >= '0' && *exponent <= '9')
                {
                    end = exponent;
                    digits();
                }
            }
        }
        const std::string text(first, end);
        char* stop = nullptr;
        errno = 0;
#if defined(__APPLE__) || defined(__FreeBSD__)
        const double parsed = ::strtod_l(text.c_str(), &stop, nullptr); // no locale: that of C
#else
        const double parsed = std::strtod(text.c_str(), &stop);
#endif
        if (stop == text.c_str())
            return {first, std::errc::invalid_argument};
        const char* read = first + (stop - text.c_str());
        if (errno == ERANGE && (std::isinf(parsed) || parsed == 0)) // too large, or too small to be anything but zero
            return {read, std::errc::result_out_of_range};
        value = static_cast<T>(parsed);
        return {read, std::errc()};
#endif
    }
}
