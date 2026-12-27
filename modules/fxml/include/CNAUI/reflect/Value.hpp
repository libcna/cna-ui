// SPDX-License-Identifier: MIT
#pragma once

#include <algorithm>
#include <any>
#include <charconv>
#include <functional>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>

#include "CNAUI/detail/Numbers.hpp"
#include "CNAUI/event/Event.hpp"
#include "CNAUI/event/EventHandler.hpp"
#include "CNAUI/detail/EnumNames.hpp"
#include "CNAUI/scene/image/Image.hpp"
#include "CNAUI/scene/paint/Paint.hpp"
#include "CNAUI/scene/text/Font.hpp"

namespace cnaui::reflect
{
    class Type;

    /// A shared object together with its described type.
    class Object
    {
    public:
        Object() = default;
        Object(std::shared_ptr<void> pointer, const Type& type) : pointer_(std::move(pointer)), type_(&type) {}
        [[nodiscard]] void* get() const { return pointer_.get(); }
        [[nodiscard]] const std::shared_ptr<void>& shared() const { return pointer_; }
        [[nodiscard]] const Type& type() const { return *type_; }
        explicit operator bool() const { return pointer_ != nullptr; }
        /// The object as a T, or null if T is neither its type nor a described base of it.
        template <typename T>
        [[nodiscard]] std::shared_ptr<T> as() const
        {
            return std::static_pointer_cast<T>(cast(typeid(T)));
        }

    private:
        [[nodiscard]] std::shared_ptr<void> cast(const std::type_info& target) const;
        std::shared_ptr<void> pointer_;
        const Type* type_ = nullptr;
    };

    /// Text that is still to be converted, an Object, an event handler, or a value of any other
    /// type. An empty one is null.
    using Value = std::any;
    /// An event handler that takes any event.
    using AnyHandler = std::function<void(event::Event&)>;

    [[noreturn]] void conversionFailed(const Value& value, const std::type_info& target);
    /// The text of a value, as Java would write it.
    [[nodiscard]] std::string toText(const Value& value);

    namespace detail
    {
        template <typename T>
        struct IsShared : std::false_type
        {
        };
        template <typename T>
        struct IsShared<std::shared_ptr<T>> : std::true_type
        {
        };
        template <typename T>
        struct IsOptional : std::false_type
        {
        };
        template <typename T>
        struct IsOptional<std::optional<T>> : std::true_type
        {
        };
        template <typename T>
        struct IsHandler : std::false_type
        {
        };
        template <typename E>
        struct IsHandler<event::EventHandler<E>> : std::true_type
        {
            using Event = E;
        };
        [[nodiscard]] std::optional<double> numberOf(const Value& value);
        /// An int or a long long as it is, without the loss of a double above 2^53; nothing for other values.
        [[nodiscard]] std::optional<long long> wholeOf(const Value& value);
    }

    /// Reads a value from text; throws std::invalid_argument if the text means nothing to T.
    template <typename T>
    [[nodiscard]] T fromText(const std::string& text)
    {
        if constexpr (std::is_same_v<T, std::string>)
            return text;
        else if constexpr (std::is_same_v<T, bool>)
            return text.size() == 4 && std::ranges::equal(text, std::string_view("true"), [](char a, char b) { return (a | 0x20) == b; });
        else if constexpr (std::is_arithmetic_v<T>)
        {
            T result{};
            const char *first = text.data() + (text.starts_with('+') ? 1 : 0), *last = text.data() + text.size();
            const auto read = cnaui::detail::fromChars(first, last, result);
            if (read.ec != std::errc() || read.ptr != last)
                throw std::invalid_argument("\"" + text + "\" is not a number");
            return result;
        }
        else if constexpr (std::is_enum_v<T>)
        {
            if (const auto result = cnaui::detail::enumeratorOf<T>(text))
                return *result;
            throw std::invalid_argument("\"" + text + "\" is not an enumerator");
        }
        else if constexpr (cnaui::detail::EnumClass<T>)
            return fromText<typename T::Value>(text);
        else if constexpr (std::is_same_v<T, scene::text::Font>)
            return scene::text::Font(fromText<double>(text));
        else if constexpr (requires { { T::valueOf(std::string_view()) } -> std::convertible_to<T>; })
            return T::valueOf(text);
        else if constexpr (std::is_same_v<T, std::shared_ptr<const scene::image::Image>> || std::is_same_v<T, std::shared_ptr<scene::image::Image>>)
            return std::make_shared<scene::image::Image>(text);
        else
            conversionFailed(text, typeid(T));
    }

    /// Converts a value to T; throws std::invalid_argument if that is not possible.
    template <typename T>
    [[nodiscard]] T convert(const Value& value)
    {
        if (const auto* same = std::any_cast<T>(&value))
            return *same;
        if constexpr (std::is_same_v<T, std::any>)
            return value;
        else if constexpr (detail::IsOptional<T>::value)
            return value.has_value() ? T(convert<typename T::value_type>(value)) : T();
        else
        {
            if (!value.has_value())
            {
                if constexpr (std::is_default_constructible_v<T>)
                    return T();
                else
                    conversionFailed(value, typeid(T));
            }
            if constexpr (std::is_same_v<T, std::string>)
                return toText(value);
            else
            {
                if (const auto* text = std::any_cast<std::string>(&value))
                    return fromText<T>(*text);
                if constexpr (detail::IsShared<T>::value)
                {
                    if (const auto* object = std::any_cast<Object>(&value))
                        if (auto result = object->as<std::remove_const_t<typename T::element_type>>())
                            return result;
                }
                else if constexpr (detail::IsHandler<T>::value)
                {
                    if (const auto* handler = std::any_cast<AnyHandler>(&value))
                        return T([handler = *handler](typename detail::IsHandler<T>::Event& event) { handler(event); });
                }
                else if constexpr (std::is_arithmetic_v<T> && !std::is_same_v<T, bool>)
                {
                    if constexpr (std::is_integral_v<T>)
                        if (const auto whole = detail::wholeOf(value))
                            return static_cast<T>(*whole);
                    if (const auto number = detail::numberOf(value))
                        return static_cast<T>(*number);
                }
                else if constexpr (std::is_same_v<T, scene::paint::Paint>)
                {
                    if (const auto* color = std::any_cast<scene::paint::Color>(&value))
                        return *color;
                    if (const auto* linear = std::any_cast<scene::paint::LinearGradient>(&value))
                        return *linear;
                    if (const auto* radial = std::any_cast<scene::paint::RadialGradient>(&value))
                        return *radial;
                }
                conversionFailed(value, typeid(T));
            }
        }
    }
}
