// SPDX-License-Identifier: MIT
#include "CNAUI/detail/Numbers.hpp"
#include "CNAUI/scene/paint/Paint.hpp"

#include <algorithm>
#include <cctype>
#include <charconv>
#include <cmath>
#include <format>
#include <stdexcept>

#include "CNAUI/scene/image/Image.hpp"

namespace cnaui::scene::paint
{
    namespace
    {
        struct Hsb
        {
            double hue, saturation, brightness;
        };

        Hsb toHsb(double r, double g, double b)
        {
            const double high = std::max({r, g, b}), low = std::min({r, g, b}), range = high - low;
            double hue = 0;
            if (range > 0)
            {
                if (high == r)
                    hue = (g - b) / range;
                else if (high == g)
                    hue = 2 + (b - r) / range;
                else
                    hue = 4 + (r - g) / range;
                hue *= 60;
                if (hue < 0)
                    hue += 360;
            }
            return {hue, high == 0 ? 0 : range / high, high};
        }

        [[noreturn]] void invalid(std::string_view text) { throw std::invalid_argument("Invalid color specification: '" + std::string(text) + "'"); }

        std::string lower(std::string_view text)
        {
            std::string result;
            for (const char c : text)
                if (!std::isspace(static_cast<unsigned char>(c)))
                    result += static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
            return result;
        }

        double number(std::string_view token, bool& percent, std::string_view whole)
        {
            double value = 0;
            const auto [end, error] = cnaui::detail::fromChars(token.data(), token.data() + token.size(), value);
            const std::string_view rest(end, static_cast<std::size_t>(token.data() + token.size() - end));
            percent = rest == "%";
            if (error != std::errc() || !(rest.empty() || percent))
                invalid(whole);
            return value;
        }

        Color parseFunction(const std::string& text, std::string_view original)
        {
            const auto open = text.find('(');
            if (open == std::string::npos || text.back() != ')')
                invalid(original);
            const std::string name = text.substr(0, open);
            std::vector<double> values;
            std::vector<bool> percents;
            for (std::size_t at = open + 1; at < text.size();)
            {
                const auto end = std::min(text.find(',', at), text.size() - 1);
                bool percent = false;
                values.push_back(number(std::string_view(text).substr(at, end - at), percent, original));
                percents.push_back(percent);
                at = end + 1;
            }
            const bool hsl = name == "hsl" || name == "hsla", rgb = name == "rgb" || name == "rgba", alpha = name.back() == 'a';
            if (!(hsl || rgb) || values.size() != (alpha ? 4u : 3u))
                invalid(original);
            if (alpha && percents[3]) // the opacity is a number from 0 to 1
                invalid(original);
            const double opacity = alpha ? std::clamp(values[3], 0.0, 1.0) : 1.0;
            if (rgb)
            {
                // A number from 0 to 255 is whole; a share is not.
                for (std::size_t i = 0; i < 3; ++i)
                    if (!percents[i] && values[i] != std::floor(values[i]))
                        invalid(original);
                const auto component = [&](std::size_t i) { return std::clamp(percents[i] ? values[i] / 100 : values[i] / 255, 0.0, 1.0); };
                return {component(0), component(1), component(2), opacity};
            }
            // JavaFX reads the three numbers of hsl() as hue, saturation and brightness: hsl(120, 100%, 50%) is a dark
            // green there, not the green of a web page. A program that is ported expects the color of JavaFX.
            if (percents[0])
                invalid(original);
            return Color::hsb(values[0], std::clamp(values[1] / 100, 0.0, 1.0), std::clamp(values[2] / 100, 0.0, 1.0), opacity);
        }
    }

    Color::Color(double red, double green, double blue, double opacity) : red_(red), green_(green), blue_(blue), opacity_(opacity)
    {
        for (const double value : {red, green, blue, opacity})
            if (!(value >= 0 && value <= 1))
                throw std::invalid_argument(std::format("Color components must be in the range 0.0-1.0 ({}, {}, {}, {})", red, green, blue, opacity));
    }

    Color Color::rgb(int red, int green, int blue, double opacity)
    {
        for (const int value : {red, green, blue})
            if (value < 0 || value > 255)
                throw std::invalid_argument(std::format("Color.rgb parameters must be 0-255 ({}, {}, {})", red, green, blue));
        return {red / 255.0, green / 255.0, blue / 255.0, opacity};
    }

    Color Color::hsb(double hue, double saturation, double brightness, double opacity)
    {
        const double h = (hue - std::floor(hue / 360) * 360) / 60;
        const auto channel = [&](double n) {
            const double k = std::fmod(n + h, 6.0);
            return std::clamp(brightness - brightness * saturation * std::max(0.0, std::min({k, 4 - k, 1.0})), 0.0, 1.0);
        };
        return {channel(5), channel(3), channel(1), opacity};
    }

    Color Color::web(std::string_view original)
    {
        std::string text = lower(original);
        if (text.empty())
            invalid(original);
        if (text.back() == ')')
            return parseFunction(text, original);
        // Only rgb() and its relatives may have blanks.
        if (text.size() != original.size())
            invalid(original);
        if (text == "transparent")
            return TRANSPARENT;
#define CNAUI_COLOR(name, value)                                                                                          \
    if (text.size() == sizeof(#name) - 1 &&                                                                               \
        std::ranges::equal(text, std::string_view(#name), [](char a, char b) { return std::toupper(static_cast<unsigned char>(a)) == b; })) \
        return name;
#include "CNAUI/scene/paint/NamedColors.inc"
#undef CNAUI_COLOR
        if (text.starts_with('#'))
            text.erase(0, 1);
        else if (text.starts_with("0x"))
            text.erase(0, 2);
        if (text.size() == 3 || text.size() == 4)
        {
            std::string wide;
            for (const char c : text)
                wide.append(2, c);
            text = wide;
        }
        if (text.size() == 6)
            text += "ff";
        std::uint32_t value = 0;
        const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), value, 16);
        if (text.size() != 8 || error != std::errc() || end != text.data() + text.size())
            invalid(original);
        return {(value >> 24) / 255.0, ((value >> 16) & 255) / 255.0, ((value >> 8) & 255) / 255.0, (value & 255) / 255.0};
    }

    Color Color::web(std::string_view text, double opacity)
    {
        const Color c = web(text);
        return {c.red_, c.green_, c.blue_, c.opacity_ * opacity};
    }

    double Color::getHue() const { return toHsb(red_, green_, blue_).hue; }
    double Color::getSaturation() const { return toHsb(red_, green_, blue_).saturation; }
    double Color::getBrightness() const { return toHsb(red_, green_, blue_).brightness; }

    Color Color::deriveColor(double hueShift, double saturationFactor, double brightnessFactor, double opacityFactor) const
    {
        const auto [h, s, b] = toHsb(red_, green_, blue_);
        // Black cannot be scaled brighter; start from a dark gray, as the JavaFX documentation asks.
        const double base = b == 0 && brightnessFactor > 1 ? 0.05 : b;
        return hsb(h + hueShift, std::clamp(s * saturationFactor, 0.0, 1.0), std::clamp(base * brightnessFactor, 0.0, 1.0),
                   std::clamp(opacity_ * opacityFactor, 0.0, 1.0));
    }

    Color Color::grayscale() const
    {
        const double g = std::clamp(0.21 * red_ + 0.71 * green_ + 0.07 * blue_, 0.0, 1.0);
        return {g, g, g, opacity_};
    }

    Color Color::interpolate(const Color& end, double t) const
    {
        if (t <= 0)
            return *this;
        if (t >= 1)
            return end;
        return {red_ + (end.red_ - red_) * t, green_ + (end.green_ - green_) * t, blue_ + (end.blue_ - blue_) * t, opacity_ + (end.opacity_ - opacity_) * t};
    }

    std::string Color::toString() const
    {
        const auto byte = [](double v) { return static_cast<int>(std::lround(v * 255)); };
        return std::format("0x{:02x}{:02x}{:02x}{:02x}", byte(red_), byte(green_), byte(blue_), byte(opacity_));
    }

    // A Stop keeps the offset it is given; the gradient holds it to 0..1 (StopNormLab).
    Stop::Stop(double stopOffset, const Color& stopColor) : offset(stopOffset), color(stopColor) {}

    std::vector<Stop> normalizeStops(std::vector<Stop> given)
    {
        if (given.empty())
            return {{0, Color::TRANSPARENT}, {1, Color::TRANSPARENT}};
        if (given.size() == 1)
            return {{0, given.front().color}, {1, given.front().color}};
        // As measured in JavaFX 21 (StopNormLab): in order of the offsets as given, held to 0..1; of stops at one place
        // only the last stays at 0, the first at 1, the first and the last between.
        std::ranges::stable_sort(given, {}, &Stop::offset);
        for (auto& stop : given)
            stop.offset = std::clamp(stop.offset, 0.0, 1.0);
        std::vector<Stop> stops;
        for (std::size_t i = 0; i < given.size();)
        {
            std::size_t j = i;
            while (j + 1 < given.size() && given[j + 1].offset == given[i].offset)
                ++j;
            if (given[i].offset <= 0)
                stops.push_back(given[j]);
            else if (given[i].offset >= 1 || i == j)
                stops.push_back(given[i]);
            else
            {
                stops.push_back(given[i]);
                stops.push_back(given[j]);
            }
            i = j + 1;
        }
        if (stops.front().offset > 0)
            stops.insert(stops.begin(), Stop(0, stops.front().color));
        if (stops.back().offset < 1)
            stops.emplace_back(1, stops.back().color);
        return stops;
    }

    Color colorAt(const std::vector<Stop>& stops, double t)
    {
        std::size_t next = 0;
        while (next < stops.size() && stops[next].offset <= t)
            ++next;
        if (next == 0)
            return stops.front().color;
        if (next == stops.size())
            return stops.back().color;
        const auto& a = stops[next - 1];
        const auto& b = stops[next];
        return a.color.interpolate(b.color, (t - a.offset) / (b.offset - a.offset));
    }

    LinearGradient::LinearGradient(double startX, double startY, double endX, double endY, bool proportional, CycleMethod cycle, std::vector<Stop> stops)
        : startX_(startX), startY_(startY), endX_(endX), endY_(endY), proportional_(proportional), cycle_(cycle), stops_(normalizeStops(std::move(stops)))
    {
    }

    RadialGradient::RadialGradient(double focusAngle, double focusDistance, double centerX, double centerY, double radius, bool proportional,
                                   CycleMethod cycle, std::vector<Stop> stops)
        : focusAngle_(focusAngle), focusDistance_(focusDistance), centerX_(centerX), centerY_(centerY), radius_(radius), proportional_(proportional),
          cycle_(cycle), stops_(normalizeStops(std::move(stops)))
    {
    }

    namespace
    {
        bool allOpaque(const std::vector<Stop>& stops)
        {
            return std::ranges::all_of(stops, [](const Stop& stop) { return stop.color.isOpaque(); });
        }
    }
    bool LinearGradient::isOpaque() const { return allOpaque(stops_); }
    bool RadialGradient::isOpaque() const { return allOpaque(stops_); }
    bool ImagePattern::isOpaque() const
    {
        const auto reader = image_ ? image_->getPixelReader() : nullptr;
        if (!reader)
            return false;
        for (int y = 0; y < static_cast<int>(image_->getHeight()); ++y)
            for (int x = 0; x < static_cast<int>(image_->getWidth()); ++x)
                if (!reader->getColor(x, y).isOpaque())
                    return false;
        return true;
    }
    bool Paint::isOpaque() const
    {
        return std::visit(
            [](const auto& value) {
                if constexpr (std::is_same_v<std::decay_t<decltype(value)>, std::monostate>)
                    return false;
                else if constexpr (std::is_same_v<std::decay_t<decltype(value)>, Color>)
                    return value.isOpaque();
                else
                    return value->isOpaque();
            },
            value_);
    }

    bool Paint::isVisible() const
    {
        if (const auto* color = asColor())
            return color->getOpacity() > 0;
        return !isNull();
    }

    bool operator==(const Paint& a, const Paint& b)
    {
        if (a.value_ == b.value_)
            return true;
        const auto same = [](const auto* x, const auto* y) { return x && y && *x == *y; };
        return same(a.asLinearGradient(), b.asLinearGradient()) || same(a.asRadialGradient(), b.asRadialGradient()) ||
               same(a.asImagePattern(), b.asImagePattern());
    }
}
