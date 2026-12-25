// SPDX-License-Identifier: MIT
// The text of a value as Java's String.valueOf() writes it, and that of a property or binding as JavaFX 21's
// toString() writes it (tools/javafx-probes/PropertyTextLab.java).
#pragma once

#include <format>
#include <memory>
#include <ostream>
#include <sstream>
#include <string>
#include <string_view>
#include <type_traits>

#include "CNAUI/detail/JavaFormat.hpp"

namespace cnaui::detail
{
    template <typename T>
    [[nodiscard]] std::string valueText(const T& value);

    template <typename T>
    concept TextRange = requires(const T& range) {
        range.begin();
        range.end();
    } && !std::is_convertible_v<const T&, std::string_view>;

    template <typename T>
    concept KeyValue = requires(const T& pair) {
        pair.first;
        pair.second;
    };

    /// A collection as Java writes it: "[a, b]", a map "{a=1, b=2}".
    template <TextRange R>
    [[nodiscard]] std::string rangeText(const R& range)
    {
        using Element = std::remove_cvref_t<decltype(*range.begin())>;
        constexpr bool map = KeyValue<Element>;
        std::string text = map ? "{" : "[";
        bool first = true;
        for (const auto& element : range)
        {
            if (!first)
                text += ", ";
            first = false;
            if constexpr (map)
                text += valueText(element.first) + "=" + valueText(element.second);
            else
                text += valueText(element);
        }
        return text + (map ? "}" : "]");
    }

    /// Strings as they are, numbers and booleans as Java writes them, an empty pointer or optional as "null", otherwise the
    /// value's toString() (also behind a pointer), a collection's elements, or what operator<< writes; "?" if none.
    template <typename T>
    [[nodiscard]] std::string valueText(const T& value)
    {
        if constexpr (std::is_convertible_v<const T&, std::string_view>)
            return std::string(std::string_view(value));
        else if constexpr (std::is_same_v<T, bool>)
            return value ? "true" : "false";
        else if constexpr (std::is_same_v<T, double> || std::is_same_v<T, float>)
            return javaText(value); // Java has no long double: it is written as other numbers
        else if constexpr (std::is_arithmetic_v<T>)
            return std::format("{}", value);
        else if constexpr (requires { { value.toString() } -> std::convertible_to<std::string>; })
            return value.toString();
        else if constexpr (requires { value.has_value(); value.value(); })
        {
            if (!value.has_value())
                return "null";
            return valueText(*value);
        }
        else if constexpr (requires { value.get(); *value; })
        {
            if (!value)
                return "null";
            return valueText(*value);
        }
        else if constexpr (TextRange<T>)
            return rangeText(value);
        else if constexpr (requires(std::ostream& out) { out << value; } && !std::is_pointer_v<T>)
        {
            std::ostringstream out;
            out << value;
            return out.str();
        }
        else
            return "?";
    }

    /// The word that JavaFX puts before "Property" or "Binding" for a value of this type.
    template <typename T>
    [[nodiscard]] constexpr std::string_view valueKind()
    {
        if constexpr (std::is_same_v<T, int>)
            return "Integer";
        else if constexpr (std::is_same_v<T, long long> || std::is_same_v<T, long>)
            return "Long";
        else if constexpr (std::is_same_v<T, float>)
            return "Float";
        else if constexpr (std::is_same_v<T, double>)
            return "Double";
        else if constexpr (std::is_same_v<T, bool>)
            return "Boolean";
        else if constexpr (std::is_same_v<T, std::string>)
            return "String";
        else if constexpr (requires { typename T::element_type::Change; } && requires(const T& p) { p->asVector(); })
            return "List";
        else if constexpr (requires { typename T::element_type; } && requires(const T& p) { p->begin()->first; })
            return "Map";
        else if constexpr (requires { typename T::element_type; } && requires(const T& p) { p->begin(); p->contains(*p->begin()); })
            return "Set";
        else
            return "Object";
    }

    /// "IntegerProperty [bean: ..., name: count, value: 10]". JavaFX writes the bean's toString(); a bean is a bare
    /// address here, so it is written as one.
    [[nodiscard]] inline std::string propertyText(std::string_view kind, const void* bean, std::string_view name, std::string_view state)
    {
        std::string text(kind);
        text += " [";
        if (bean != nullptr)
            text += std::format("bean: {}, ", bean);
        if (!name.empty())
            text += std::format("name: {}, ", name);
        return text.append(state) + "]";
    }
}
