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
#include "CNAUI/scene/layout/Pane.hpp"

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
            const auto& meant = differences();
            const auto every = meant.find("*" + what.substr(what.find(' '))); // the same for every class
            if (const auto different = meant.find(what); different != meant.end())
                EXPECT_EQ(*ours, different->second) << what << ", where JavaFX has " << expected;
            else if (every != meant.end() && *ours != expected) // what every class may tell instead of the value of JavaFX
                EXPECT_EQ(*ours, every->second) << what << ", where JavaFX has " << expected;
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
        [[nodiscard]] virtual const std::map<std::string, std::string>& differences() const { return known(); }

    private:
        int compared_ = 0, skipped_ = 0;
    };
}
namespace cnaui::test
{
    /// For the tests that tools/gen_setters_test.py writes.
    class SettersLikeJavaFX : public GettersLikeJavaFX
    {
    protected:
        static const std::map<std::string, std::string>& knownSetters();
        [[nodiscard]] const std::map<std::string, std::string>& differences() const override { return knownSetters(); }
    };
}
namespace cnaui::test
{
    /// For the tests of nodes that are in a scene and styled.
    class StyledLikeJavaFX : public GettersLikeJavaFX
    {
    protected:
        /// A new node in a scene, with the style sheet applied and laid out; nothing if the class cannot be made
        /// without arguments.
        template <typename T>
        std::shared_ptr<T> shown()
        {
            auto node = make<T>();
            if constexpr (std::derived_from<T, scene::Node>)
            {
                if (!node)
                    return nullptr;
                auto root = std::make_shared<scene::layout::Pane>();
                root->getChildren().add(node);
                show(root, 600, 400);
                frame();
                return node;
            }
            else
                return nullptr;
        }
        static const std::map<std::string, std::string>& knownStyled();
        [[nodiscard]] const std::map<std::string, std::string>& differences() const override { return knownStyled(); }
    };
}
using cnaui::test::GettersLikeJavaFX;
using cnaui::test::SettersLikeJavaFX;
using cnaui::test::StyledLikeJavaFX;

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

/// Gives a new object of the type T a value with its setter and compares what its getter tells then; "!Exception" if
/// the setter refuses the value.
#define CNAUI_SETTER(what, set, get, given, expected)                                               \
    check(what,                                                                                     \
          []<typename U>(std::type_identity<U>) -> std::optional<std::string> {                     \
              if constexpr (std::default_initializable<U> && requires(U& object) {                  \
                                object.set(given);                                                  \
                                object.get();                                                       \
                            })                                                                      \
              {                                                                                     \
                  const auto object = std::make_shared<U>();                                        \
                  try                                                                               \
                  {                                                                                 \
                      object->set(given);                                                           \
                      return cnaui::test::tell(object->get());                                      \
                  }                                                                                 \
                  catch (const std::exception&)                                                     \
                  {                                                                                 \
                      return std::string("!Exception");                                             \
                  }                                                                                 \
              }                                                                                     \
              else                                                                                  \
                  return std::nullopt;                                                              \
          }(std::type_identity<T>()),                                                               \
          expected)
