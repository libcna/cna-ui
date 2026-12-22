// SPDX-License-Identifier: MIT
#pragma once

#include <concepts>
#include <type_traits>

/// The common part of an enumeration that has methods, as those of Java can.
///
/// The class declares `enum class Value`, uses this macro, declares one `static const` member of
/// its own type for each value, and defines them as `inline constexpr` behind the class. Then
/// `Side::TOP.isHorizontal()`, `switch (side) { case Side::TOP: ... }` and comparisons work.
#define CNAUI_ENUM_CLASS(Name)                                                                                                                                                         \
    constexpr Name() = default;                                                                                                                                                        \
    constexpr Name(Value value) : value_(value) {}                                                                                                                                     \
    constexpr operator Value() const { return value_; }                                                                                                                                \
    /** The place among the values, from 0. */                                                                                                                                         \
    [[nodiscard]] constexpr int ordinal() const { return static_cast<int>(value_); }                                                                                                   \
                                                                                                                                                                                       \
private:                                                                                                                                                                               \
    Value value_{};                                                                                                                                                                    \
                                                                                                                                                                                       \
public:

namespace cnaui::detail
{
    /// A class made with CNAUI_ENUM_CLASS.
    template <typename T>
    concept EnumClass = std::is_class_v<T> && requires(const T& value) {
        requires std::is_enum_v<typename T::Value>;
        { value.ordinal() } -> std::same_as<int>;
    };
}
