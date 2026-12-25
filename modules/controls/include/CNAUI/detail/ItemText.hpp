// SPDX-License-Identifier: MIT
#pragma once

#include <format>
#include <sstream>
#include <string>
#include <type_traits>

#include "CNAUI/detail/EnumNames.hpp"
#include "CNAUI/detail/JavaFormat.hpp"

namespace cnaui::detail
{
    /// What controls show for an item of any type: text as it is, numbers (as Java writes them), the name of an enumerator, the result of a
    /// toString() method (also behind a pointer) or of operator<<. Other types are shown empty,
    /// so the application needs a cell factory or a converter for them.
    template <typename T>
    [[nodiscard]] std::string itemText(const T& item)
    {
        if constexpr (std::is_convertible_v<const T&, std::string>)
            return item;
        else if constexpr (std::is_same_v<T, bool>)
            return item ? "true" : "false";
        else if constexpr (std::is_same_v<T, double> || std::is_same_v<T, float>)
            return javaText(item); // as Java's Double.toString() and Float.toString(): "50.0", "1.0E7"
        else if constexpr (std::is_arithmetic_v<T>)
            return std::format("{}", item);
        else if constexpr (std::is_enum_v<T>)
        {
            // as Java's Enum.toString(): the name; a value without one shows its number
            const auto name = enumeratorNameOf(item);
            return name.empty() ? std::format("{}", static_cast<std::underlying_type_t<T>>(item)) : std::string(name);
        }
        else if constexpr (requires { { item.toString() } -> std::convertible_to<std::string>; })
            return item.toString();
        else if constexpr (requires { { item->toString() } -> std::convertible_to<std::string>; })
            return item ? item->toString() : std::string();
        else if constexpr (requires(std::ostringstream& out) { out << item; } && !std::is_pointer_v<T> && !requires { item.get(); })
        {
            std::ostringstream out;
            out << item;
            return out.str();
        }
        else
            return {};
    }
}
