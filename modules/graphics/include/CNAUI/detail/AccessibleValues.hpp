// SPDX-License-Identifier: MIT
#pragma once

#include <any>
#include <optional>
#include <string>
#include <vector>

namespace cnaui::detail
{
    /// The values that come with Node::executeAccessibleAction() and queryAccessibleAttribute(), read leniently: a
    /// number may be given as an int or a double, a text as a string or a literal.
    inline std::optional<double> accessibleNumber(const std::vector<std::any>& parameters, std::size_t index = 0)
    {
        if (index >= parameters.size())
            return std::nullopt;
        const std::any& value = parameters[index];
        if (const auto* number = std::any_cast<double>(&value))
            return *number;
        if (const auto* number = std::any_cast<int>(&value))
            return *number;
        if (const auto* number = std::any_cast<float>(&value))
            return *number;
        if (const auto* number = std::any_cast<long>(&value))
            return static_cast<double>(*number);
        return std::nullopt;
    }
    inline std::optional<std::string> accessibleString(const std::vector<std::any>& parameters, std::size_t index = 0)
    {
        if (index >= parameters.size())
            return std::nullopt;
        const std::any& value = parameters[index];
        if (const auto* text = std::any_cast<std::string>(&value))
            return *text;
        if (const auto* text = std::any_cast<const char*>(&value))
            return std::string(*text);
        return std::nullopt;
    }
    /// A text as an answer: nothing for an empty one.
    inline std::any accessibleText(const std::string& text) { return text.empty() ? std::any() : std::any(text); }
}
