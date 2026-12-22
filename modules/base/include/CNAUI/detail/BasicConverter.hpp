// SPDX-License-Identifier: MIT
#pragma once

#include <charconv>
#include <cmath>
#include <format>
#include <stdexcept>
#include <type_traits>

#include "CNAUI/detail/Numbers.hpp"
#include "CNAUI/util/StringConverter.hpp"

namespace cnaui::detail
{
    /// Converts text and numbers. Empty text gives T(); text that is not a number throws std::invalid_argument.
    template <typename T>
    class BasicConverter final : public util::StringConverter<T>
    {
    public:
        [[nodiscard]] std::string toString(const T& value) const override
        {
            if constexpr (std::is_same_v<T, std::string>)
                return value;
            else if constexpr (std::is_same_v<T, bool>)
                return value ? "true" : "false";
            else if constexpr (std::is_floating_point_v<T>)
            {
                // Like Java, a whole number has ".0".
                auto text = std::format("{}", value);
                return std::isfinite(value) && text.find_first_of(".e") == std::string::npos ? text + ".0" : text;
            }
            else
                return std::format("{}", value);
        }
        [[nodiscard]] T fromString(const std::string& text) const override
        {
            if constexpr (std::is_same_v<T, std::string>)
                return text;
            else
            {
                const auto from = text.find_first_not_of(" \t"), to = text.find_last_not_of(" \t");
                const std::string_view inner = from == std::string::npos ? std::string_view() : std::string_view(text).substr(from, to - from + 1);
                T result{};
                if (inner.empty())
                    return result;
                if constexpr (std::is_same_v<T, bool>)
                    return inner == "true" || inner == "TRUE" || inner == "True";
                else
                {
                    const auto start = inner.front() == '+' ? inner.substr(1) : inner;
                    const auto [end, error] = cnaui::detail::fromChars(start.data(), start.data() + start.size(), result);
                    if (error != std::errc() || end != start.data() + start.size())
                        throw std::invalid_argument("Not a number: \"" + text + "\"");
                    return result;
                }
            }
        }
    };
}
