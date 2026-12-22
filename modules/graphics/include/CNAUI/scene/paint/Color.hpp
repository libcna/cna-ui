// SPDX-License-Identifier: MIT
#pragma once

#include <cstdint>
#include <string>
#include <string_view>

namespace cnaui::scene::paint
{
    /// An immutable sRGB color; components and opacity are in the range 0 to 1.
    class Color
    {
    public:
        /// Opaque black.
        constexpr Color() = default;
        /// Throws std::invalid_argument when a component is outside [0, 1].
        Color(double red, double green, double blue, double opacity = 1.0);

        [[nodiscard]] static Color color(double red, double green, double blue, double opacity = 1.0) { return {red, green, blue, opacity}; }
        /// Components from 0 to 255.
        [[nodiscard]] static Color rgb(int red, int green, int blue, double opacity = 1.0);
        /// Hue in degrees (any value), saturation and brightness from 0 to 1.
        [[nodiscard]] static Color hsb(double hue, double saturation, double brightness, double opacity = 1.0);
        /// @param gray 0 to 255
        [[nodiscard]] static Color grayRgb(int gray, double opacity = 1.0) { return rgb(gray, gray, gray, opacity); }
        [[nodiscard]] static Color gray(double gray, double opacity = 1.0) { return {gray, gray, gray, opacity}; }
        /// Parses a color name, #rgb, #rgba, #rrggbb, #rrggbbaa, 0x..., rgb(), rgba(), hsl() or hsla().
        /// Throws std::invalid_argument otherwise.
        [[nodiscard]] static Color web(std::string_view text);
        [[nodiscard]] static Color web(std::string_view text, double opacity);
        [[nodiscard]] static Color valueOf(std::string_view text) { return web(text); }

        [[nodiscard]] constexpr double getRed() const { return red_; }
        [[nodiscard]] constexpr double getGreen() const { return green_; }
        [[nodiscard]] constexpr double getBlue() const { return blue_; }
        [[nodiscard]] constexpr double getOpacity() const { return opacity_; }
        [[nodiscard]] constexpr bool isOpaque() const { return opacity_ >= 1.0; }
        [[nodiscard]] double getHue() const;
        [[nodiscard]] double getSaturation() const;
        [[nodiscard]] double getBrightness() const;

        [[nodiscard]] Color deriveColor(double hueShift, double saturationFactor, double brightnessFactor, double opacityFactor) const;
        [[nodiscard]] Color brighter() const { return deriveColor(0, 1.0, 1.0 / 0.7, 1.0); }
        [[nodiscard]] Color darker() const { return deriveColor(0, 1.0, 0.7, 1.0); }
        [[nodiscard]] Color saturate() const { return deriveColor(0, 1.0 / 0.7, 1.0, 1.0); }
        [[nodiscard]] Color desaturate() const { return deriveColor(0, 0.7, 1.0, 1.0); }
        [[nodiscard]] Color grayscale() const;
        [[nodiscard]] Color invert() const { return {1 - red_, 1 - green_, 1 - blue_, opacity_}; }
        [[nodiscard]] Color interpolate(const Color& end, double t) const;

        /// 0xrrggbbaa in lower case.
        [[nodiscard]] std::string toString() const;
        friend constexpr bool operator==(const Color&, const Color&) = default;

        static const Color TRANSPARENT;
#define CNAUI_COLOR(name, value) static const Color name;
#include "CNAUI/scene/paint/NamedColors.inc"
#undef CNAUI_COLOR

    private:
        struct Unchecked
        {
        };
        constexpr Color(Unchecked, double r, double g, double b, double o) : red_(r), green_(g), blue_(b), opacity_(o) {}
        [[nodiscard]] static constexpr Color ofHex(std::uint32_t v)
        {
            return {Unchecked(), ((v >> 16) & 255) / 255.0, ((v >> 8) & 255) / 255.0, (v & 255) / 255.0, 1.0};
        }
        double red_ = 0, green_ = 0, blue_ = 0, opacity_ = 1;
    };

    inline constexpr Color Color::TRANSPARENT{Color::Unchecked(), 0, 0, 0, 0};
#define CNAUI_COLOR(name, value) inline constexpr Color Color::name = Color::ofHex(value);
#include "CNAUI/scene/paint/NamedColors.inc"
#undef CNAUI_COLOR
}
