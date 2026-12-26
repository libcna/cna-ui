// SPDX-License-Identifier: MIT
#include "CNAUI/css/StyleConverter.hpp"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <numbers>
#include <vector>

#include "CNAUI/scene/image/Image.hpp"

namespace cnaui::css
{
    using namespace scene::paint;
    using Kind = CssValue::Kind;

    std::optional<double> toSize(const CssValue& value, const Units& units, bool* percent)
    {
        if (percent != nullptr)
            *percent = false;
        if (value.kind != Kind::Number)
            return std::nullopt;
        const auto& unit = value.text;
        if (unit.empty() || unit == "px" || unit == "deg")
            return value.number;
        if (unit == "%")
        {
            if (percent != nullptr)
                *percent = true;
            return value.number / 100;
        }
        // As measured in JavaFX 21 (EmLab.java among the probes): a length that depends on the font is rounded to tenths
        // of a pixel, the other units are not.
        if (unit == "em")
            return std::round(value.number * units.fontSize * 10) / 10;
        if (unit == "ex")
            return std::round(value.number * units.fontSize / 2 * 10) / 10;
        const std::pair<std::string_view, double> absolute[] = {{"in", 96}, {"cm", 96 / 2.54}, {"mm", 96 / 25.4}, {"pt", 96.0 / 72}, {"pc", 16},
                                                                {"rad", 180 / std::numbers::pi}, {"grad", 0.9}, {"turn", 360}};
        for (const auto& [name, factor] : absolute)
            if (unit == name)
                return value.number * factor;
        return std::nullopt;
    }

    namespace
    {
        /// The CSS function derive(): a lighter (> 0) or darker (< 0) color.
        ///
        /// The rule was found by measuring what JavaFX 21 gives for greys in steps of 5 % and for some colors
        /// (DeriveLab2.java among the probes), not taken from its source: how much lighter depends on how light
        /// the color already looks, in six bands; saturation and brightness move by the same share; a dark
        /// color darkens less. tests/unit/CssTests.cpp has the measured table.
        Color derive(const Color& c, double amount)
        {
            // A color that lies on the edge of a band belongs to the lighter one: the greys of 20, 40 and 60 % do.
            const double looks = 0.299 * c.getRed() + 0.587 * c.getGreen() + 0.114 * c.getBlue() + 1e-9;
            if (amount < 0)
            {
                const double share = std::max(-1.0, amount * (looks < 0.2 ? 0.6 : 1.0));
                return Color::hsb(c.getHue(), c.getSaturation(), c.getBrightness() * (1 + share), c.getOpacity());
            }
            const double band = looks > 0.85 ? 1.6 : looks > 0.6 ? 1.0 : looks > 0.5 ? 0.9 : looks > 0.4 ? 0.8 : looks > 0.3 ? 0.7 : 0.6;
            const double share = std::min(1.0, amount * band);
            return Color::hsb(c.getHue(), c.getSaturation() * (1 - share), c.getBrightness() + (1 - c.getBrightness()) * share, c.getOpacity());
        }

        double luminance(const Color& c) { return 0.3 * c.getRed() + 0.59 * c.getGreen() + 0.11 * c.getBlue(); }

        /// A stop as a style sheet writes it: where it is, if it says so, and whether that is a length rather than a
        /// share of the way.
        struct CssStop
        {
            Color color;
            double offset = -1; ///< -1: not said
            bool length = false;
            bool percent = false;
        };

        std::optional<CssStop> toStop(const CssValue& value)
        {
            const auto parts = value.parts();
            const auto color = toColor(*parts[0]);
            if (!color)
                return std::nullopt;
            CssStop stop{*color};
            if (parts.size() > 1)
            {
                const CssValue& position = *parts[1];
                if (position.kind != Kind::Number)
                    return std::nullopt;
                // As measured in JavaFX 21 (GradientStopLab): a percentage or a number up to 1 is a share of the way, held
                // to 0..1; a larger number or one with a unit is a length.
                if (position.text == "%")
                    stop.offset = std::clamp(position.number / 100, 0.0, 1.0), stop.percent = true;
                else if (position.text.empty() && position.number <= 1)
                    stop.offset = std::max(position.number, 0.0);
                else
                    stop.offset = 1, stop.length = true;
            }
            return stop;
        }

        /// Stops without a position are spread evenly between their neighbours. @p percents: reckoned in percent, as a
        /// style sheet of JavaFX 21 does (GradientStopLab: 60.0% between 30% and 90%, where Paint.valueOf() says
        /// 60.00000000000001%).
        template <typename S>
        void spread(std::vector<S>& stops, bool percents = false)
        {
            if (stops.empty())
                return;
            if (stops.front().offset < 0)
                stops.front().offset = 0;
            if (stops.back().offset < 0)
                stops.back().offset = 1;
            for (std::size_t i = 1; i < stops.size(); ++i)
            {
                if (stops[i].offset >= 0)
                    continue;
                std::size_t next = i;
                while (stops[next].offset < 0)
                    ++next;
                const double from = stops[i - 1].offset, step = (stops[next].offset - from) / static_cast<double>(next - i + 1);
                for (std::size_t k = i; k < next; ++k)
                {
                    const auto n = static_cast<double>(next - i + 1), at = static_cast<double>(k - i + 1);
                    stops[k].offset = percents ? (from * 100 + (stops[next].offset * 100 - from * 100) * at / n) / 100 : from + step * at;
                }
            }
        }

        /// The stops of a gradient of a style sheet, as measured in JavaFX 21 (GradientStopLab): the first stop at the end
        /// of the way ends them, or else the first stop with a length; stops with a length before it are left out; a stop
        /// before its predecessor moves up to it. Fewer than two stops make no gradient.
        std::optional<std::vector<Stop>> gradientStops(std::vector<CssStop> stops, bool strict)
        {
            // Paint.valueOf() refuses any position but a percentage instead (GradientStopLab, "valueOf").
            if (strict ? stops.empty() || std::ranges::any_of(stops, [](const CssStop& stop) { return stop.offset >= 0 && !stop.percent; }) : stops.size() < 2)
                return std::nullopt;
            spread(stops, !strict);
            auto end = std::ranges::find_if(stops, [](const CssStop& stop) { return !stop.length && stop.offset >= 1; });
            if (end == stops.end())
                end = std::ranges::find_if(stops, &CssStop::length);
            std::vector<Stop> result;
            for (auto it = stops.begin(); it != stops.end(); ++it)
            {
                if (it != end && it->length)
                    continue;
                result.emplace_back(result.empty() ? it->offset : std::max(it->offset, result.back().offset), it->color);
                if (it == end)
                    break;
            }
            return result;
        }

        std::optional<CycleMethod> toCycle(const CssValue& value)
        {
            if (value.isIdentifier("repeat"))
                return CycleMethod::REPEAT;
            if (value.isIdentifier("reflect"))
                return CycleMethod::REFLECT;
            if (value.isIdentifier("no-cycle"))
                return CycleMethod::NO_CYCLE;
            return std::nullopt;
        }

        std::optional<Paint> toLinearGradient(const CssValue& value, const Units& units, bool strict)
        {
            double x0 = 0, y0 = 0, x1 = 0, y1 = 1;
            bool proportional = true;
            CycleMethod cycle = CycleMethod::NO_CYCLE;
            std::vector<CssStop> stops;
            for (std::size_t i = 0; i < value.items.size(); ++i)
            {
                const auto parts = value.items[i].parts();
                if (i == 0 && parts[0]->isIdentifier("from"))
                {
                    std::vector<double> numbers;
                    for (const auto* part : parts)
                        if (bool percent = false; const auto size = toSize(*part, units, &percent))
                        {
                            numbers.push_back(*size);
                            proportional = percent || (numbers.size() > 1 && proportional && *size == 0);
                        }
                    if (numbers.size() != 4)
                        return std::nullopt;
                    x0 = numbers[0], y0 = numbers[1], x1 = numbers[2], y1 = numbers[3];
                    continue;
                }
                if (i == 0 && parts[0]->isIdentifier("to"))
                {
                    x0 = x1 = y0 = y1 = 0;
                    for (std::size_t k = 1; k < parts.size(); ++k)
                    {
                        if (parts[k]->isIdentifier("top"))
                            y0 = 1, y1 = 0;
                        else if (parts[k]->isIdentifier("bottom"))
                            y0 = 0, y1 = 1;
                        else if (parts[k]->isIdentifier("left"))
                            x0 = 1, x1 = 0;
                        else if (parts[k]->isIdentifier("right"))
                            x0 = 0, x1 = 1;
                        else
                            return std::nullopt;
                    }
                    continue;
                }
                if (const auto method = toCycle(value.items[i]))
                {
                    cycle = *method;
                    continue;
                }
                const auto stop = toStop(value.items[i]);
                if (!stop)
                    return std::nullopt;
                stops.push_back(*stop);
            }
            auto made = gradientStops(std::move(stops), strict);
            if (!made)
                return std::nullopt;
            return Paint(LinearGradient(x0, y0, x1, y1, proportional, cycle, std::move(*made)));
        }

        std::optional<Paint> toRadialGradient(const CssValue& value, const Units& units, bool strict)
        {
            double focusAngle = 0, focusDistance = 0, x = 0, y = 0, radius = 0; // without a center it is the corner, as in JavaFX
            bool sized = false;
            bool proportional = true;
            CycleMethod cycle = CycleMethod::NO_CYCLE;
            std::vector<CssStop> stops;
            for (const auto& item : value.items)
            {
                const auto parts = item.parts();
                const auto size = [&](std::size_t i, bool* percent = nullptr) { return i < parts.size() ? toSize(*parts[i], units, percent) : std::nullopt; };
                if (parts[0]->isIdentifier("focus-angle"))
                    focusAngle = size(1).value_or(0);
                else if (parts[0]->isIdentifier("focus-distance"))
                    focusDistance = size(1).value_or(0);
                else if (parts[0]->isIdentifier("center"))
                {
                    x = size(1).value_or(0);
                    y = size(2).value_or(0);
                }
                else if (parts[0]->isIdentifier("radius"))
                {
                    const auto r = size(1, &proportional);
                    if (!r)
                        return std::nullopt;
                    radius = *r;
                    sized = true;
                }
                else if (const auto method = toCycle(item))
                    cycle = *method;
                else if (const auto stop = toStop(item))
                    stops.push_back(*stop);
                else
                    return std::nullopt;
            }
            auto made = gradientStops(std::move(stops), strict);
            if (!made || !sized) // the radius must be said
                return std::nullopt;
            return Paint(RadialGradient(focusAngle, focusDistance, x, y, radius, proportional, cycle, std::move(*made)));
        }
    }

    std::optional<Color> toColor(const CssValue& value)
    {
        try
        {
            if (value.kind == Kind::Hash)
                return Color::web("#" + value.text);
            if (value.kind == Kind::Identifier || value.kind == Kind::String)
                return Color::web(value.text);
            if (value.kind != Kind::Function)
                return std::nullopt;
            if (value.text == "derive" && value.items.size() == 2)
            {
                const auto base = toColor(value.items[0]);
                const auto amount = toSize(value.items[1], {});
                return base && amount ? std::optional(derive(*base, *amount)) : std::nullopt;
            }
            if (value.text == "ladder" && value.items.size() >= 2)
            {
                const auto base = toColor(value.items[0]);
                std::vector<Stop> stops;
                for (std::size_t i = 1; i < value.items.size(); ++i)
                    if (const auto stop = toStop(value.items[i]); stop && (stop->offset < 0 || stop->percent))
                        stops.emplace_back(stop->offset, stop->color);
                spread(stops);
                return base && !stops.empty() ? std::optional(colorAt(stops, luminance(*base))) : std::nullopt;
            }
            if (value.text == "hsb" || value.text == "hsba")
            {
                std::vector<double> n;
                for (const auto& item : value.items)
                    n.push_back(toSize(item, {}).value_or(0));
                if (n.size() < 3)
                    return std::nullopt;
                return Color::hsb(n[0], std::clamp(n[1], 0.0, 1.0), std::clamp(n[2], 0.0, 1.0), n.size() > 3 ? std::clamp(n[3], 0.0, 1.0) : 1.0);
            }
            return Color::web(value.toString());
        }
        catch (const std::invalid_argument&)
        {
            return std::nullopt;
        }
    }

    std::optional<Paint> toPaint(const CssValue& value, const Units& units, bool strict)
    {
        if (value.isIdentifier("null") || value.isIdentifier("none"))
            return Paint();
        if (value.kind == Kind::Function && value.text == "linear-gradient")
            return toLinearGradient(value, units, strict);
        if (value.kind == Kind::Function && value.text == "radial-gradient")
            return toRadialGradient(value, units, strict);
        if (value.kind == Kind::Function && value.text == "ladder" && !value.items.empty())
        {
            // A ladder may lead to gradients; those are not interpolated, the nearest step below wins.
            if (const auto color = toColor(value))
                return Paint(*color);
            return std::nullopt;
        }
        if (value.kind == Kind::Function && (value.text == "image-pattern" || value.text == "repeating-image-pattern") && !value.items.empty())
        {
            const auto image = std::make_shared<scene::image::Image>(value.items[0].text);
            std::vector<double> n;
            for (std::size_t i = 1; i < std::min<std::size_t>(value.items.size(), 5); ++i)
                n.push_back(toSize(value.items[i], units).value_or(0));
            const bool proportional = value.items.size() < 6 || !value.items[5].isIdentifier("false");
            if (value.text == "repeating-image-pattern")
                return Paint(ImagePattern(image, 0, 0, 0, 0, false));
            return n.size() == 4 ? Paint(ImagePattern(image, n[0], n[1], n[2], n[3], proportional)) : Paint(ImagePattern(image));
        }
        const auto color = toColor(value);
        return color ? std::optional<Paint>(*color) : std::nullopt;
    }

    std::optional<std::optional<geometry::Insets>> StyleConverter<std::optional<geometry::Insets>>::convert(const CssValue& value, const Units& units)
    {
        if (auto insets = StyleConverter<geometry::Insets>::convert(value, units))
            return std::optional<geometry::Insets>(*insets);
        return std::nullopt;
    }

    std::optional<geometry::Insets> StyleConverter<geometry::Insets>::convert(const CssValue& value, const Units& units)
    {
        std::vector<double> n;
        for (const auto* part : value.parts())
        {
            const auto size = toSize(*part, units);
            if (!size)
                return std::nullopt;
            n.push_back(*size);
        }
        if (n.size() > 4)
            return std::nullopt;
        const double top = n[0], right = n.size() > 1 ? n[1] : top;
        return geometry::Insets(top, right, n.size() > 2 ? n[2] : top, n.size() > 3 ? n[3] : right);
    }

    std::optional<util::Duration> StyleConverter<util::Duration>::convert(const CssValue& value, const Units&)
    {
        if (value.isIdentifier("indefinite"))
            return util::Duration::INDEFINITE;
        if (value.kind != Kind::Number)
            return std::nullopt;
        if (value.text == "s")
            return util::Duration::seconds(value.number);
        if (value.text == "ms" || value.text.empty())
            return util::Duration::millis(value.number);
        return std::nullopt;
    }
}

namespace cnaui::scene::paint
{
    Paint Paint::valueOf(std::string_view text)
    {
        const bool blank = !text.empty() && std::isspace(static_cast<unsigned char>(text.front())) != 0; // refused by JavaFX
        const auto paint = blank ? std::nullopt : css::toPaint(css::CssParser::parseValue(text), {}, true);
        if (!paint)
            throw std::invalid_argument("Invalid paint specification: '" + std::string(text) + "'");
        return *paint;
    }
}
