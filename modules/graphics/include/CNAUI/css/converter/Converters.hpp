// SPDX-License-Identifier: MIT
#pragma once

#include <memory>
#include <optional>
#include <string>
#include <utility>

#include "CNAUI/css/StyleableProperty.hpp"
#include "CNAUI/scene/Cursor.hpp"

namespace cnaui::scene::effect
{
    class Effect;
}
namespace cnaui::css
{
    /// dropshadow(...) or innershadow(...); nullptr for any other value, which means no effect.
    [[nodiscard]] std::shared_ptr<scene::effect::Effect> toEffect(const CssValue& value, const Units& units);
}

/// The converters of JavaFX by their names, for the meta data of a program's own styleable properties:
/// css::CssMetaData<Gauge, double> GAP{"-gauge-gap", css::converter::SizeConverter::getInstance(), 3.0}.
///
/// Each is a small object without state that turns the value of a declaration into a C++ object; an empty result
/// means that the value does not fit. They do what css::StyleConverter<T> does for the type.
namespace cnaui::css::converter
{
    /// true or false
    class BooleanConverter
    {
    public:
        [[nodiscard]] static const BooleanConverter& getInstance()
        {
            static const BooleanConverter instance;
            return instance;
        }
        [[nodiscard]] std::optional<bool> convert(const CssValue& value, const Units& units) const { return StyleConverter<bool>::convert(value, units); }
    };

    /// A color by name, #rrggbb, rgb(), hsb() and the other ways of writing one.
    class ColorConverter
    {
    public:
        [[nodiscard]] static const ColorConverter& getInstance()
        {
            static const ColorConverter instance;
            return instance;
        }
        [[nodiscard]] std::optional<scene::paint::Color> convert(const CssValue& value, const Units& units) const { return StyleConverter<scene::paint::Color>::convert(value, units); }
    };

    /// A color or a gradient.
    class PaintConverter
    {
    public:
        [[nodiscard]] static const PaintConverter& getInstance()
        {
            static const PaintConverter instance;
            return instance;
        }
        [[nodiscard]] std::optional<scene::paint::Paint> convert(const CssValue& value, const Units& units) const { return StyleConverter<scene::paint::Paint>::convert(value, units); }
    };

    /// A length in pixels; em and the other units are converted.
    class SizeConverter
    {
    public:
        [[nodiscard]] static const SizeConverter& getInstance()
        {
            static const SizeConverter instance;
            return instance;
        }
        [[nodiscard]] std::optional<double> convert(const CssValue& value, const Units& units) const { return StyleConverter<double>::convert(value, units); }
    };

    /// A text in quotes, or a word.
    class StringConverter
    {
    public:
        [[nodiscard]] static const StringConverter& getInstance()
        {
            static const StringConverter instance;
            return instance;
        }
        [[nodiscard]] std::optional<std::string> convert(const CssValue& value, const Units& units) const { return StyleConverter<std::string>::convert(value, units); }
    };

    /// One to four lengths: top, right, bottom, left.
    class InsetsConverter
    {
    public:
        [[nodiscard]] static const InsetsConverter& getInstance()
        {
            static const InsetsConverter instance;
            return instance;
        }
        [[nodiscard]] std::optional<geometry::Insets> convert(const CssValue& value, const Units& units) const { return StyleConverter<geometry::Insets>::convert(value, units); }
    };

    /// A time such as 250ms or 1.5s.
    class DurationConverter
    {
    public:
        [[nodiscard]] static const DurationConverter& getInstance()
        {
            static const DurationConverter instance;
            return instance;
        }
        [[nodiscard]] std::optional<util::Duration> convert(const CssValue& value, const Units& units) const { return StyleConverter<util::Duration>::convert(value, units); }
    };

    /// The name of a cursor.
    class CursorConverter
    {
    public:
        [[nodiscard]] static const CursorConverter& getInstance()
        {
            static const CursorConverter instance;
            return instance;
        }
        [[nodiscard]] std::optional<scene::Cursor> convert(const CssValue& value, const Units& units) const { return StyleConverter<scene::Cursor>::convert(value, units); }
    };

    /// url(...): the text as it stands in the style sheet. JavaFX resolves it against the location of the sheet.
    class URLConverter
    {
    public:
        [[nodiscard]] static const URLConverter& getInstance()
        {
            static const URLConverter instance;
            return instance;
        }
        [[nodiscard]] std::optional<std::string> convert(const CssValue& value, const Units&) const
        {
            return value.kind == CssValue::Kind::Url || value.kind == CssValue::Kind::String ? std::optional(value.text) : std::nullopt;
        }
    };

    /// dropshadow(...) or innershadow(...); any other value means no effect.
    class EffectConverter
    {
    public:
        [[nodiscard]] static const EffectConverter& getInstance()
        {
            static const EffectConverter instance;
            return instance;
        }
        [[nodiscard]] std::optional<std::shared_ptr<scene::effect::Effect>> convert(const CssValue& value, const Units& units) const { return toEffect(value, units); }
    };

    /// The name of an enumerator: hyphens and underscores are the same, case is ignored. The enumeration needs a
    /// css::StyleConverter, which CNAUI_STYLE_ENUM defines; those of CNAUI have one.
    template <typename E>
    class EnumConverter
    {
    public:
        [[nodiscard]] static const EnumConverter& getInstance()
        {
            static const EnumConverter instance;
            return instance;
        }
        [[nodiscard]] std::optional<E> convert(const CssValue& value, const Units& units) const { return StyleConverter<E>::convert(value, units); }
    };

    /// A font is made of several declarations: for the property -x-font these are -x-font itself and -x-font-family,
    /// -x-font-size, -x-font-weight and -x-font-style. Parts that are missing come from the font of the node.
    class FontConverter
    {
    public:
        [[nodiscard]] static const FontConverter& getInstance()
        {
            static const FontConverter instance;
            return instance;
        }
        [[nodiscard]] std::optional<std::pair<scene::text::Font, StyleOrigin>> read(const StyleLookup& styles, const std::string& property) const
        {
            return readFontNamed(styles, property);
        }
    };
}

namespace cnaui::css
{
    /// The functions of JavaFX's class StyleConverter: css::StyleConverter<>::getSizeConverter().
    template <>
    struct StyleConverter<void>
    {
        [[nodiscard]] static const converter::BooleanConverter& getBooleanConverter() { return converter::BooleanConverter::getInstance(); }
        [[nodiscard]] static const converter::ColorConverter& getColorConverter() { return converter::ColorConverter::getInstance(); }
        [[nodiscard]] static const converter::DurationConverter& getDurationConverter() { return converter::DurationConverter::getInstance(); }
        [[nodiscard]] static const converter::EffectConverter& getEffectConverter() { return converter::EffectConverter::getInstance(); }
        template <typename E>
        [[nodiscard]] static const converter::EnumConverter<E>& getEnumConverter()
        {
            return converter::EnumConverter<E>::getInstance();
        }
        [[nodiscard]] static const converter::FontConverter& getFontConverter() { return converter::FontConverter::getInstance(); }
        [[nodiscard]] static const converter::InsetsConverter& getInsetsConverter() { return converter::InsetsConverter::getInstance(); }
        [[nodiscard]] static const converter::PaintConverter& getPaintConverter() { return converter::PaintConverter::getInstance(); }
        [[nodiscard]] static const converter::SizeConverter& getSizeConverter() { return converter::SizeConverter::getInstance(); }
        [[nodiscard]] static const converter::StringConverter& getStringConverter() { return converter::StringConverter::getInstance(); }
        [[nodiscard]] static const converter::URLConverter& getUrlConverter() { return converter::URLConverter::getInstance(); }
    };
}
