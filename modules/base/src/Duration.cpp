// SPDX-License-Identifier: MIT
#include "CNAUI/detail/Numbers.hpp"
#include "CNAUI/util/Duration.hpp"

#include <charconv>
#include <format>
#include <stdexcept>

namespace cnaui::util
{
    Duration Duration::valueOf(std::string_view text)
    {
        double value = 0.0;
        const auto [end, error] = cnaui::detail::fromChars(text.data(), text.data() + text.size(), value);
        const std::string_view unit(end, static_cast<std::size_t>(text.data() + text.size() - end));
        if (error == std::errc())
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
        return std::format("{} ms", millis_);
    }
}
