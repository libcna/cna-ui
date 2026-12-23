// SPDX-License-Identifier: MIT
// For the tests that tools/gen_defaults_test.py writes: asks a new object for a value and holds it against what the
// same getter of JavaFX 21 told.
#pragma once

#include "UiFixture.hpp"

#include <array>
#include <concepts>
#include <map>
#include <optional>
#include <string>

#include "CNAUI/detail/JavaFormat.hpp"
#include "CNAUI/reflect/EnumNames.hpp"

namespace cnaui::test
{
    /// A value as Java writes it; nothing if this test does not know how.
    template <typename T>
    std::optional<std::string> tell(const T& value)
    {
        using V = std::remove_cvref_t<T>;
        if constexpr (std::same_as<V, bool>)
            return value ? "true" : "false";
        else if constexpr (std::integral<V>)
            return std::to_string(value);
        else if constexpr (std::floating_point<V>)
            return detail::javaText(static_cast<double>(value));
        else if constexpr (std::convertible_to<V, std::string_view>)
            return "\"" + std::string(std::string_view(value)) + "\"";
        else if constexpr (std::is_enum_v<V>)
        {
            static constexpr auto names = []<std::size_t... I>(std::index_sequence<I...>) { return std::array{detail::enumeratorName<static_cast<V>(I)>()...}; }(std::make_index_sequence<96>());
            const auto index = static_cast<std::size_t>(value);
            return index < names.size() ? std::optional(std::string(names[index])) : std::nullopt;
        }
        else if constexpr (requires { typename V::Value; value.ordinal(); }) // an enumeration with functions
            return tell(static_cast<typename V::Value>(value.ordinal()));
        else if constexpr (requires { value.has_value(); *value; }) // an optional value
            return value.has_value() ? tell(*value) : std::optional<std::string>("null");
        else if constexpr (requires { { value.toString() } -> std::convertible_to<std::string>; })
            return std::string(value.toString());
        else
            return std::nullopt;
    }

    class GettersLikeJavaFX : public UiTest
    {
    protected:
        /// A new object, or nothing if the class cannot be made without arguments.
        template <typename T>
        static std::shared_ptr<T> make()
        {
            if constexpr (std::default_initializable<T>)
                return std::make_shared<T>();
            else
                return nullptr;
        }
        void check(const std::string& what, const std::optional<std::string>& ours, const std::string& expected)
        {
            if (!ours)
            {
                ++skipped_;
                return;
            }
            ++compared_;
            const auto every = known().find("*" + what.substr(what.find(' '))); // the same for every class
            if (const auto different = known().find(what); different != known().end() || every != known().end())
                EXPECT_EQ(*ours, (different != known().end() ? different : every)->second) << what << ", where JavaFX has " << expected;
            else if (expected == "-0.0" && *ours == "0.0")
                return; // the sign of a zero is nothing to compare
            else if (expected == "null" && *ours == "\"\"")
                return; // a text is never null here
            else
                EXPECT_EQ(*ours, expected) << what;
        }
        void finish() const
        {
            EXPECT_GT(compared_, 100);
            RecordProperty("compared", compared_);
            RecordProperty("skipped", skipped_);
        }
        /// What is different on purpose, see docs/api-compatibility/differences.md.
        static const std::map<std::string, std::string>& known();

    private:
        int compared_ = 0, skipped_ = 0;
    };
}
using cnaui::test::GettersLikeJavaFX;

/// Asks @p o for a value with one of two getters, whichever the class has, and compares.
#define CNAUI_GETTER(what, get, is, expected)                                                       \
    check(what,                                                                                     \
          [](auto& object) -> std::optional<std::string> {                                          \
              if constexpr (requires { object.get(); })                                             \
                  return cnaui::test::tell(object.get());                                           \
              else if constexpr (requires { object.is(); })                                         \
                  return cnaui::test::tell(object.is());                                            \
              else                                                                                  \
                  return std::nullopt;                                                              \
          }(*o),                                                                                    \
          expected)
