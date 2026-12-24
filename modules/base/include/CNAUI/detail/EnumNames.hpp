// SPDX-License-Identifier: MIT
#pragma once

#include <array>
#include <optional>
#include <string_view>
#include <type_traits>
#include <utility>

namespace cnaui::detail
{
    /// The name of an enumerator as the compiler writes it, or an empty text if there is no such value.
    template <auto V>
    [[nodiscard]] constexpr std::string_view enumeratorName()
    {
#if defined(_MSC_VER) && !defined(__clang__)
        std::string_view text = __FUNCSIG__;
        text = text.substr(0, text.rfind(">("));
#else
        std::string_view text = __PRETTY_FUNCTION__;
        text = text.substr(0, text.find_first_of(";]", text.find("V = ")));
#endif
        std::size_t start = text.size();
        while (start > 0 && (text[start - 1] == '_' || (text[start - 1] >= '0' && text[start - 1] <= '9') || (text[start - 1] >= 'A' && text[start - 1] <= 'Z') || (text[start - 1] >= 'a' && text[start - 1] <= 'z')))
            --start;
        text = text.substr(start);
        return text.empty() || (text[0] >= '0' && text[0] <= '9') ? std::string_view() : text;
    }

    /// The names of the first 64 values of an enumeration; empty for a value that has no name.
    template <typename E>
    [[nodiscard]] constexpr const std::array<std::string_view, 64>& enumeratorNames()
    {
        static constexpr auto names = []<std::size_t... I>(std::index_sequence<I...>) { return std::array{enumeratorName<static_cast<E>(I)>()...}; }(std::make_index_sequence<64>());
        return names;
    }

    /// The name of a value of an enumeration without gaps at 0, as Java's Enum.toString() gives it; empty for a value
    /// beyond the first 64 or without a name.
    template <typename E>
    [[nodiscard]] std::string_view enumeratorNameOf(E value)
    {
        const auto index = static_cast<std::make_unsigned_t<std::underlying_type_t<E>>>(value);
        return index < enumeratorNames<E>().size() ? enumeratorNames<E>()[index] : std::string_view();
    }

    /// Finds an enumerator by name among the first values of an enumeration without gaps at 0.
    template <typename E>
    [[nodiscard]] std::optional<E> enumeratorOf(std::string_view name)
    {
        const auto& names = enumeratorNames<E>();
        for (std::size_t i = 0; i < names.size(); ++i)
            if (!name.empty() && names[i] == name)
                return static_cast<E>(i);
        return std::nullopt;
    }
}
