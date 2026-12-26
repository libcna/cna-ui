// SPDX-License-Identifier: MIT
#pragma once

#include <algorithm>
#include <cctype>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <utility>

#include "CNAUI/css/CssValue.hpp"
#include "CNAUI/geometry/Enums.hpp"
#include "CNAUI/geometry/Insets.hpp"
#include "CNAUI/scene/paint/Paint.hpp"
#include "CNAUI/scene/shape/ShapeEnums.hpp"
#include "CNAUI/scene/text/Font.hpp"
#include "CNAUI/util/Duration.hpp"

namespace cnaui::css
{
    /// What the units of a value relate to.
    struct Units
    {
        double fontSize = scene::text::Font::DEFAULT_SIZE;
    };

    /// Turns values into C++ objects; an empty result means that the value does not fit. For
    /// properties of your own types specialize StyleConverter<T>.
    ///
    /// StyleConverter<> has the functions of JavaFX's class, such as getSizeConverter(); include
    /// CNAUI/css/converter/Converters.hpp for them.
    template <typename T = void>
    struct StyleConverter;

    /// Lengths in pixels: px (or no unit), em, ex, pt, pc, in, cm, mm. A percentage gives its
    /// number divided by 100 and sets @p percent.
    [[nodiscard]] std::optional<double> toSize(const CssValue& value, const Units& units, bool* percent = nullptr);
    /// @param strict as Paint.valueOf() reads a gradient: a stop at a position that is not a percentage makes no paint,
    /// where a style sheet leaves it out.
    [[nodiscard]] std::optional<scene::paint::Paint> toPaint(const CssValue& value, const Units& units, bool strict = false);
    [[nodiscard]] std::optional<scene::paint::Color> toColor(const CssValue& value);

    template <>
    struct StyleConverter<double>
    {
        static std::optional<double> convert(const CssValue& value, const Units& units) { return toSize(value, units); }
    };
    template <>
    struct StyleConverter<int>
    {
        static std::optional<int> convert(const CssValue& value, const Units& units)
        {
            const auto size = toSize(value, units);
            return size ? std::optional(static_cast<int>(*size)) : std::nullopt;
        }
    };
    template <>
    struct StyleConverter<float>
    {
        static std::optional<float> convert(const CssValue& value, const Units& units)
        {
            const auto size = toSize(value, units);
            return size ? std::optional(static_cast<float>(*size)) : std::nullopt;
        }
    };
    template <>
    struct StyleConverter<long long>
    {
        static std::optional<long long> convert(const CssValue& value, const Units& units)
        {
            const auto size = toSize(value, units);
            return size ? std::optional(static_cast<long long>(*size)) : std::nullopt;
        }
    };
    template <>
    struct StyleConverter<bool>
    {
        static std::optional<bool> convert(const CssValue& value, const Units&)
        {
            return value.isIdentifier("true") ? std::optional(true) : value.isIdentifier("false") ? std::optional(false) : std::nullopt;
        }
    };
    template <>
    struct StyleConverter<std::string>
    {
        static std::optional<std::string> convert(const CssValue& value, const Units&)
        {
            using Kind = CssValue::Kind;
            return value.kind == Kind::String || value.kind == Kind::Identifier || value.kind == Kind::Url ? std::optional(value.text) : std::nullopt;
        }
    };
    template <>
    struct StyleConverter<scene::paint::Paint>
    {
        static std::optional<scene::paint::Paint> convert(const CssValue& value, const Units& units) { return toPaint(value, units); }
    };
    template <>
    struct StyleConverter<scene::paint::Color>
    {
        static std::optional<scene::paint::Color> convert(const CssValue& value, const Units&) { return toColor(value); }
    };
    template <>
    struct StyleConverter<geometry::Insets>
    {
        /// One to four sizes: top, right, bottom, left.
        static std::optional<geometry::Insets> convert(const CssValue& value, const Units& units);
    };
    template <>
    struct StyleConverter<std::optional<geometry::Insets>>
    {
        /// One to four sizes, as for insets: -fx-opaque-insets.
        static std::optional<std::optional<geometry::Insets>> convert(const CssValue& value, const Units& units);
    };
    template <>
    struct StyleConverter<util::Duration>
    {
        static std::optional<util::Duration> convert(const CssValue& value, const Units&);
    };

    /// Maps an identifier to an enumerator; hyphens and underscores are the same, case is ignored.
    template <typename E>
    [[nodiscard]] std::optional<E> toEnum(const CssValue& value, std::span<const std::pair<std::string_view, E>> names)
    {
        if (value.kind != CssValue::Kind::Identifier && value.kind != CssValue::Kind::String)
            return std::nullopt;
        std::string key = value.text;
        std::ranges::transform(key, key.begin(), [](unsigned char c) { return c == '_' ? '-' : static_cast<char>(std::tolower(c)); });
        for (const auto& [name, result] : names)
            if (name == key)
                return result;
        return std::nullopt;
    }

/// Defines the converter of an enumeration; use in namespace cnaui::css.
#define CNAUI_STYLE_ENUM(Enum, ...)                                                          \
    template <>                                                                              \
    struct StyleConverter<Enum>                                                              \
    {                                                                                        \
        static std::optional<Enum> convert(const CssValue& value, const Units&)              \
        {                                                                                    \
            using E = Enum;                                                                  \
            static constexpr std::pair<std::string_view, E> names[] = {__VA_ARGS__};         \
            return toEnum<E>(value, names);                                                  \
        }                                                                                    \
    };

    CNAUI_STYLE_ENUM(scene::text::FontSmoothingType, {"gray", E::GRAY}, {"lcd", E::LCD})
    CNAUI_STYLE_ENUM(geometry::Pos, {"top-left", E::TOP_LEFT}, {"top-center", E::TOP_CENTER}, {"top-right", E::TOP_RIGHT}, {"center-left", E::CENTER_LEFT},
                     {"center", E::CENTER}, {"center-right", E::CENTER_RIGHT}, {"bottom-left", E::BOTTOM_LEFT}, {"bottom-center", E::BOTTOM_CENTER},
                     {"bottom-right", E::BOTTOM_RIGHT}, {"baseline-left", E::BASELINE_LEFT}, {"baseline-center", E::BASELINE_CENTER}, {"baseline-right", E::BASELINE_RIGHT})
    CNAUI_STYLE_ENUM(geometry::HPos, {"left", E::LEFT}, {"center", E::CENTER}, {"right", E::RIGHT})
    CNAUI_STYLE_ENUM(geometry::VPos, {"top", E::TOP}, {"center", E::CENTER}, {"baseline", E::BASELINE}, {"bottom", E::BOTTOM})
    CNAUI_STYLE_ENUM(geometry::Orientation, {"horizontal", E::HORIZONTAL}, {"vertical", E::VERTICAL})
    CNAUI_STYLE_ENUM(geometry::Side, {"top", E::TOP}, {"bottom", E::BOTTOM}, {"left", E::LEFT}, {"right", E::RIGHT})
    CNAUI_STYLE_ENUM(scene::text::TextAlignment, {"left", E::LEFT}, {"center", E::CENTER}, {"right", E::RIGHT}, {"justify", E::JUSTIFY})
    CNAUI_STYLE_ENUM(scene::text::FontPosture, {"normal", E::REGULAR}, {"regular", E::REGULAR}, {"italic", E::ITALIC}, {"oblique", E::ITALIC})
    CNAUI_STYLE_ENUM(scene::shape::FillRule, {"nonzero", E::NON_ZERO}, {"non-zero", E::NON_ZERO}, {"evenodd", E::EVEN_ODD}, {"even-odd", E::EVEN_ODD})
    CNAUI_STYLE_ENUM(scene::shape::StrokeType, {"inside", E::INSIDE}, {"outside", E::OUTSIDE}, {"centered", E::CENTERED})
    CNAUI_STYLE_ENUM(scene::shape::StrokeLineCap, {"square", E::SQUARE}, {"butt", E::BUTT}, {"round", E::ROUND})
    CNAUI_STYLE_ENUM(scene::shape::StrokeLineJoin, {"miter", E::MITER}, {"bevel", E::BEVEL}, {"round", E::ROUND})
}
