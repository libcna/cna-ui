// SPDX-License-Identifier: MIT
// Effects work on pixels in memory. The formulas are those of the documentation of JavaFX, of the
// W3C specifications for blending and lighting, and fits to pixels measured with JavaFX.
#include "CNAUI/scene/effect/Effects.hpp"

#include <array>
#include <atomic>
#include <cmath>
#include <functional>
#include <numbers>
#include <stdexcept>

#include "CNAUI/detail/render/Painter.hpp"
#include "CNAUI/detail/render/Raster.hpp"
#include "CNAUI/detail/render/SoftwareRenderer.hpp"

namespace cnaui::detail
{
    Raster::Raster(int left, int top, int w, int h)
        : x(left), y(top), width(std::max(0, w)), height(std::max(0, h)), pixels(static_cast<std::size_t>(width) * static_cast<std::size_t>(height))
    {
    }

    Raster Raster::cropped(int left, int top, int w, int h) const
    {
        Raster result(left, top, w, h);
        const int x0 = std::max(x, left), x1 = std::min(x + width, left + w), y0 = std::max(y, top), y1 = std::min(y + height, top + h);
        for (int py = y0; py < y1 && x0 < x1; ++py)
            std::copy_n(&pixels[index(x0, py)], x1 - x0, &result(x0, py));
        return result;
    }
}

namespace cnaui::scene::effect
{
    using detail::EffectContext;
    using detail::Pixel;
    using detail::Raster;
    using geometry::Bounds;
    using geometry::Point2D;

    namespace
    {
        using Channels = std::array<float, 4>; // premultiplied, 0 to 1

        Channels unpack(Pixel p)
        {
            constexpr float unit = 1 / 255.0f;
            return {static_cast<float>(p & 255) * unit, static_cast<float>((p >> 8) & 255) * unit, static_cast<float>((p >> 16) & 255) * unit, static_cast<float>(p >> 24) * unit};
        }
        Pixel pack(const Channels& c)
        {
            // Colors above the opacity would not be valid.
            const float a = std::clamp(c[3], 0.0f, 1.0f);
            const auto byte = [](float v) { return static_cast<std::uint32_t>(v * 255 + 0.5f); };
            return detail::packPixel(byte(std::clamp(c[0], 0.0f, a)), byte(std::clamp(c[1], 0.0f, a)), byte(std::clamp(c[2], 0.0f, a)), byte(a));
        }
        Channels premultiplied(const paint::Color& color)
        {
            const double a = color.getOpacity();
            return {static_cast<float>(color.getRed() * a), static_cast<float>(color.getGreen() * a), static_cast<float>(color.getBlue() * a), static_cast<float>(a)};
        }

        template <typename F>
        Raster mapped(Raster image, F f)
        {
            for (auto& pixel : image.pixels)
                if (pixel != 0)
                    pixel = pack(f(unpack(pixel)));
            return image;
        }
        /// The smallest area with both, filled with f(x, y).
        template <typename F>
        Raster filled(int left, int top, int right, int bottom, F f)
        {
            Raster result(left, top, right - left, bottom - top);
            for (int y = top; y < bottom; ++y)
                for (int x = left; x < right; ++x)
                    result(x, y) = f(x, y);
            return result;
        }
        template <typename F>
        Raster joined(const Raster& a, const Raster& b, F f)
        {
            if (a.empty() && b.empty())
                return {};
            const Raster &p = a.empty() ? b : a, &q = b.empty() ? a : b;
            return filled(std::min(p.x, q.x), std::min(p.y, q.y), std::max(p.x + p.width, q.x + q.width), std::max(p.y + p.height, q.y + q.height),
                          [&](int x, int y) { return f(a.at(x, y), b.at(x, y)); });
        }
        Pixel over(Pixel above, Pixel below)
        {
            if (above >> 24 == 255 || below == 0)
                return above;
            if (above == 0)
                return below;
            const Channels a = unpack(above), b = unpack(below);
            Channels c;
            for (std::size_t i = 0; i < 4; ++i)
                c[i] = a[i] + b[i] * (1 - a[3]);
            return pack(c);
        }

        /// Weights for the pixels around one, odd in number, with the sum 1.
        using Kernel = std::vector<float>;

        Kernel gaussian(double radius)
        {
            const int reach = static_cast<int>(std::ceil(radius));
            if (reach <= 0)
                return {1};
            const double sigma = radius / 3;
            Kernel kernel;
            double sum = 0;
            for (int i = -reach; i <= reach; ++i)
                sum += kernel.emplace_back(static_cast<float>(std::exp(-i * i / (2 * sigma * sigma))));
            for (auto& weight : kernel)
                weight = static_cast<float>(weight / sum);
            return kernel;
        }
        /// Averages over a width, several times.
        Kernel boxes(double width, int passes)
        {
            if (width <= 1 || passes <= 0)
                return {1};
            const int reach = static_cast<int>(std::ceil((width - 1) / 2 - 1e-9));
            Kernel box(static_cast<std::size_t>(2 * reach + 1), static_cast<float>(1 / width));
            box.front() = box.back() = static_cast<float>((width - (2 * reach - 1)) / 2 / width);
            Kernel kernel{1};
            for (int pass = 0; pass < passes; ++pass)
            {
                Kernel next(kernel.size() + box.size() - 1);
                for (std::size_t i = 0; i < kernel.size(); ++i)
                    for (std::size_t j = 0; j < box.size(); ++j)
                        next[i + j] += kernel[i] * box[j];
                kernel = std::move(next);
            }
            return kernel;
        }
        /// Width of one box for the shadow of a given width.
        double boxWidth(double width) { return std::max(1.0, std::floor(width / 3)); }
        int passes(BlurType type) { return type == BlurType::ONE_PASS_BOX ? 1 : type == BlurType::TWO_PASS_BOX ? 2 : 3; }
        Kernel shadowKernel(BlurType type, double width, double scale)
        {
            return type == BlurType::GAUSSIAN ? gaussian(std::max(0.0, (width - 1) / 2) * scale) : boxes(boxWidth(width) * scale, passes(type));
        }
        double shadowReach(BlurType type, double width)
        {
            return type == BlurType::GAUSSIAN ? std::max(0.0, (width - 1) / 2) : std::ceil((boxWidth(width) - 1) / 2) * passes(type);
        }

        /// Blurs along rows and columns; the result is larger by the reach of the kernels.
        Raster blurred(const Raster& source, const Kernel& horizontal, const Kernel& vertical)
        {
            const int rx = static_cast<int>(horizontal.size() / 2), ry = static_cast<int>(vertical.size() / 2);
            if (source.empty() || (rx == 0 && ry == 0))
                return source;
            const int width = source.width + 2 * rx, height = source.height + 2 * ry;
            std::vector<Channels> rows(static_cast<std::size_t>(width) * static_cast<std::size_t>(source.height));
            const auto row = [&](int y) { return rows.data() + static_cast<std::ptrdiff_t>(y) * width; };
            for (int y = 0; y < source.height; ++y)
                for (int x = 0; x < source.width; ++x)
                {
                    const Pixel pixel = source.at(source.x + x, source.y + y);
                    if (pixel == 0)
                        continue;
                    const Channels c = unpack(pixel);
                    Channels* target = row(y) + x;
                    for (const float weight : horizontal)
                    {
                        for (std::size_t i = 0; i < 4; ++i)
                            (*target)[i] += c[i] * weight;
                        ++target;
                    }
                }
            Raster result(source.x - rx, source.y - ry, width, height);
            std::vector<Channels> line(static_cast<std::size_t>(width));
            for (int y = 0; y < height; ++y)
            {
                std::ranges::fill(line, Channels{});
                for (int k = 0; k < static_cast<int>(vertical.size()); ++k)
                {
                    const int from = y - k;
                    if (from < 0 || from >= source.height)
                        continue;
                    const float weight = vertical[static_cast<std::size_t>(k)];
                    const Channels* values = row(from);
                    for (std::size_t x = 0; x < line.size(); ++x)
                        for (std::size_t i = 0; i < 4; ++i)
                            line[x][i] += values[x][i] * weight;
                }
                for (int x = 0; x < width; ++x)
                    result(result.x + x, result.y + y) = pack(line[static_cast<std::size_t>(x)]);
            }
            return result;
        }

        /// Between the pixels around a point.
        Channels sampled(const Raster& image, double x, double y)
        {
            const double left = std::floor(x - 0.5), top = std::floor(y - 0.5);
            const auto fx = static_cast<float>(x - 0.5 - left), fy = static_cast<float>(y - 0.5 - top);
            const int ix = static_cast<int>(left), iy = static_cast<int>(top);
            const Channels a = unpack(image.at(ix, iy)), b = unpack(image.at(ix + 1, iy)), c = unpack(image.at(ix, iy + 1)), d = unpack(image.at(ix + 1, iy + 1));
            Channels result;
            for (std::size_t i = 0; i < 4; ++i)
                result[i] = (a[i] * (1 - fx) + b[i] * fx) * (1 - fy) + (c[i] * (1 - fx) + d[i] * fx) * fy;
            return result;
        }

        /// The shadow of an image in one color, with a hard part of the blurred edge.
        Raster shadowOf(const Raster& source, const ShadowBase& shadow, double spread, double scale)
        {
            Raster result = blurred(source, shadowKernel(shadow.getBlurType(), shadow.getWidth(), scale), shadowKernel(shadow.getBlurType(), shadow.getHeight(), scale));
            const Channels color = premultiplied(shadow.getColor());
            const auto factor = static_cast<float>(1 / std::max(1e-3, 1 - std::clamp(spread, 0.0, 1.0)));
            return mapped(std::move(result), [&](Channels c) {
                const float strength = std::min(1.0f, c[3] * factor);
                for (std::size_t i = 0; i < 4; ++i)
                    c[i] = color[i] * strength;
                return c;
            });
        }

        float blend(BlendMode mode, float top, float bottom)
        {
            switch (mode)
            {
                case BlendMode::ADD: return std::min(1.0f, top + bottom);
                case BlendMode::MULTIPLY: return top * bottom;
                case BlendMode::SCREEN: return top + bottom - top * bottom;
                case BlendMode::OVERLAY: return blend(BlendMode::HARD_LIGHT, bottom, top);
                case BlendMode::DARKEN: return std::min(top, bottom);
                case BlendMode::LIGHTEN: return std::max(top, bottom);
                case BlendMode::COLOR_DODGE: return bottom <= 0 ? 0 : top >= 1 ? 1 : std::min(1.0f, bottom / (1 - top));
                case BlendMode::COLOR_BURN: return bottom >= 1 ? 1 : top <= 0 ? 0 : 1 - std::min(1.0f, (1 - bottom) / top);
                case BlendMode::HARD_LIGHT: return top <= 0.5f ? 2 * top * bottom : 1 - 2 * (1 - top) * (1 - bottom);
                case BlendMode::SOFT_LIGHT:
                {
                    if (top <= 0.5f)
                        return bottom - (1 - 2 * top) * bottom * (1 - bottom);
                    const float d = bottom <= 0.25f ? ((16 * bottom - 12) * bottom + 4) * bottom : std::sqrt(bottom);
                    return bottom + (2 * top - 1) * (d - bottom);
                }
                case BlendMode::DIFFERENCE: return std::abs(top - bottom);
                case BlendMode::EXCLUSION: return top + bottom - 2 * top * bottom;
                default: return top;
            }
        }
        Pixel blended(BlendMode mode, Pixel above, Pixel below, float opacity)
        {
            Channels t = unpack(above);
            for (auto& v : t)
                v *= opacity;
            const Channels b = unpack(below);
            const float at = t[3], ab = b[3];
            Channels result;
            result[3] = at + ab - at * ab;
            if (mode == BlendMode::SRC_ATOP)
            {
                for (std::size_t i = 0; i < 3; ++i)
                    result[i] = t[i] * ab + b[i] * (1 - at);
                result[3] = ab;
                return pack(result);
            }
            for (std::size_t i = 0; i < 3; ++i)
                if (mode == BlendMode::SRC_OVER)
                    result[i] = t[i] + b[i] * (1 - at);
                else if (mode >= BlendMode::RED)
                    result[i] = static_cast<int>(mode) - static_cast<int>(BlendMode::RED) == static_cast<int>(i) ? t[i] + b[i] * (1 - at) : b[i];
                else
                    result[i] = t[i] * (1 - ab) + b[i] * (1 - at) + (at > 0 && ab > 0 ? at * ab * blend(mode, t[i] / at, b[i] / ab) : 0);
            return pack(result);
        }
        /// Adds a blurred image, only within the first one.
        Raster glowing(const Raster& image, const Raster& bright, double level, double scale)
        {
            const Kernel kernel = gaussian(10 * scale);
            const Raster light = blurred(bright, kernel, kernel);
            Raster result = image;
            for (int y = image.y; y < image.y + image.height; ++y)
                for (int x = image.x; x < image.x + image.width; ++x)
                {
                    const Channels below = unpack(image.at(x, y)), added = unpack(blended(BlendMode::ADD, light.at(x, y), image.at(x, y), 1));
                    Channels c;
                    for (std::size_t i = 0; i < 4; ++i)
                        c[i] = below[i] + (added[i] - below[i]) * static_cast<float>(level);
                    result(x, y) = pack(c);
                }
            return result;
        }

        /// What a painter draws in an area of the node.
        Raster painted(const EffectContext& context, const Bounds& area, const std::function<void(detail::Painter&)>& paint)
        {
            const Bounds device = context.toPixels.transform(area);
            if (area.isEmpty())
                return {};
            const int left = static_cast<int>(std::floor(device.getMinX())), top = static_cast<int>(std::floor(device.getMinY()));
            Raster result(left, top, static_cast<int>(std::ceil(device.getMaxX())) - left, static_cast<int>(std::ceil(device.getMaxY())) - top);
            detail::DrawList list;
            detail::Painter painter(list, Bounds(0, 0, result.width, result.height));
            painter.concat(transform::Matrix::translation(-left, -top) * context.toPixels);
            paint(painter);
            detail::drawSoftware(list, result.pixels, result.width, result.height);
            return result;
        }
    }

    // ---- Effect -------------------------------------------------------------------------------

    Effect::Effect() : stamp_(this, "stamp", 0) { changed(); }
    void Effect::changed()
    {
        static std::atomic<std::uint64_t> last = 0;
        stamp_.store(++last);
    }

    Effect::Input::Input(Effect& owner, std::string_view name, std::shared_ptr<Effect> initial)
        : OwnedProperty(&owner, name, std::move(initial), [this, &owner] { replaced(owner); })
    {
        owner.inputs_.push_back(this);
    }
    void Effect::Input::replaced(Effect& owner)
    {
        const std::function<bool(const Effect*)> uses = [&](const Effect* effect) {
            return effect != nullptr && (effect == &owner || std::ranges::any_of(effect->inputs_, [&](const Input* input) { return uses(input->get().get()); }));
        };
        if (uses(get().get()))
        {
            set(nullptr);
            throw std::invalid_argument("An effect cannot be its own input");
        }
        watch_ = get() ? util::ScopedSubscription(get()->stampProperty().addListener([&owner](const beans::Observable&) { owner.changed(); })) : util::ScopedSubscription();
        owner.changed();
    }
    Raster Effect::Input::pixels(const EffectContext& context, const Raster& source) const { return get() ? get()->apply(context, source) : source; }

    // ---- Shadows ------------------------------------------------------------------------------

    void ShadowBase::sizeChanged()
    {
        if (syncing_)
            return;
        syncing_ = true;
        setRadius(std::max(0.0, ((getWidth() + getHeight()) / 2 - 1) / 2));
        syncing_ = false;
        changed();
    }
    double ShadowBase::spreadX() const { return shadowReach(getBlurType(), getWidth()); }
    double ShadowBase::spreadY() const { return shadowReach(getBlurType(), getHeight()); }

    Bounds Shadow::boundsFor(const Bounds& content) const
    {
        const Bounds b = input_.bounds(content);
        return {b.getMinX() - spreadX(), b.getMinY() - spreadY(), b.getWidth() + 2 * spreadX(), b.getHeight() + 2 * spreadY()};
    }
    Raster Shadow::apply(const EffectContext& context, const Raster& source) const { return shadowOf(input_.pixels(context, source), *this, 0, context.scale); }

    double DropShadow::reach() const { return std::max(spreadX() + std::abs(getOffsetX()), spreadY() + std::abs(getOffsetY())) + input_.reach(); }
    Bounds DropShadow::boundsFor(const Bounds& content) const
    {
        const Bounds b = input_.bounds(content);
        return b.united({b.getMinX() - spreadX() + getOffsetX(), b.getMinY() - spreadY() + getOffsetY(), b.getWidth() + 2 * spreadX(), b.getHeight() + 2 * spreadY()});
    }
    Raster DropShadow::apply(const EffectContext& context, const Raster& source) const
    {
        const Raster image = input_.pixels(context, source);
        Raster shadow = shadowOf(image, *this, getSpread(), context.scale);
        shadow.x += static_cast<int>(std::lround(getOffsetX() * context.scale));
        shadow.y += static_cast<int>(std::lround(getOffsetY() * context.scale));
        return joined(image, shadow, over);
    }

    double InnerShadow::reach() const { return std::max(spreadX() + std::abs(getOffsetX()), spreadY() + std::abs(getOffsetY())) + input_.reach(); }
    Bounds InnerShadow::boundsFor(const Bounds& content) const { return input_.bounds(content); }
    Raster InnerShadow::apply(const EffectContext& context, const Raster& source) const
    {
        Raster image = input_.pixels(context, source);
        const Raster inside = blurred(image, shadowKernel(getBlurType(), getWidth(), context.scale), shadowKernel(getBlurType(), getHeight(), context.scale));
        const int dx = static_cast<int>(std::lround(getOffsetX() * context.scale)), dy = static_cast<int>(std::lround(getOffsetY() * context.scale));
        const Channels color = premultiplied(getColor());
        const auto factor = static_cast<float>(1 / std::max(1e-3, 1 - std::clamp(getChoke(), 0.0, 1.0)));
        for (int y = image.y; y < image.y + image.height; ++y)
            for (int x = image.x; x < image.x + image.width; ++x)
                if (Pixel& pixel = image(x, y); pixel != 0)
                {
                    Channels c = unpack(pixel);
                    const float strength = std::min(1.0f, (1 - unpack(inside.at(x - dx, y - dy))[3]) * factor);
                    for (std::size_t i = 0; i < 3; ++i)
                        c[i] = c[i] * (1 - strength * color[3]) + color[i] * strength * c[3];
                    pixel = pack(c);
                }
        return image;
    }

    // ---- Blurs --------------------------------------------------------------------------------

    Bounds GaussianBlur::boundsFor(const Bounds& content) const { return input_.bounds(content).expanded(std::max(0.0, getRadius())); }
    Raster GaussianBlur::apply(const EffectContext& context, const Raster& source) const
    {
        const Kernel kernel = gaussian(std::clamp(getRadius(), 0.0, 63.0) * context.scale);
        return blurred(input_.pixels(context, source), kernel, kernel);
    }

    double BoxBlur::reach() const { return std::ceil(std::max({0.0, getWidth() - 1, getHeight() - 1}) / 2 * getIterations()) + input_.reach(); }
    Bounds BoxBlur::boundsFor(const Bounds& content) const
    {
        const Bounds b = input_.bounds(content);
        const double x = std::ceil(std::max(0.0, getWidth() - 1) / 2 * getIterations()), y = std::ceil(std::max(0.0, getHeight() - 1) / 2 * getIterations());
        return {b.getMinX() - x, b.getMinY() - y, b.getWidth() + 2 * x, b.getHeight() + 2 * y};
    }
    Raster BoxBlur::apply(const EffectContext& context, const Raster& source) const
    {
        const auto kernel = [&](double size) { return boxes(std::clamp(size, 0.0, 255.0) * context.scale, std::clamp(getIterations(), 0, 3)); };
        return blurred(input_.pixels(context, source), kernel(getWidth()), kernel(getHeight()));
    }

    Bounds MotionBlur::boundsFor(const Bounds& content) const
    {
        const Bounds b = input_.bounds(content);
        const double angle = getAngle() * std::numbers::pi / 180, r = std::max(0.0, getRadius());
        const double x = std::ceil(std::abs(std::cos(angle)) * r - 1e-9), y = std::ceil(std::abs(std::sin(angle)) * r - 1e-9);
        return {b.getMinX() - x, b.getMinY() - y, b.getWidth() + 2 * x, b.getHeight() + 2 * y};
    }
    Raster MotionBlur::apply(const EffectContext& context, const Raster& source) const
    {
        const Raster image = input_.pixels(context, source);
        const Kernel kernel = gaussian(std::clamp(getRadius(), 0.0, 63.0) * context.scale);
        const int reach = static_cast<int>(kernel.size() / 2);
        if (image.empty() || reach == 0)
            return image;
        const double angle = getAngle() * std::numbers::pi / 180, dx = std::cos(angle), dy = std::sin(angle);
        const int rx = static_cast<int>(std::ceil(std::abs(dx) * reach - 1e-9)), ry = static_cast<int>(std::ceil(std::abs(dy) * reach - 1e-9));
        return filled(image.x - rx, image.y - ry, image.x + image.width + rx, image.y + image.height + ry, [&](int x, int y) {
            Channels sum{};
            for (int k = -reach; k <= reach; ++k)
            {
                const Channels c = sampled(image, x + 0.5 + k * dx, y + 0.5 + k * dy);
                for (std::size_t i = 0; i < 4; ++i)
                    sum[i] += c[i] * kernel[static_cast<std::size_t>(k + reach)];
            }
            return pack(sum);
        });
    }

    // ---- Light and color ----------------------------------------------------------------------

    Bounds Bloom::boundsFor(const Bounds& content) const { return input_.bounds(content); }
    Raster Bloom::apply(const EffectContext& context, const Raster& source) const
    {
        const Raster image = input_.pixels(context, source);
        const auto threshold = static_cast<float>(getThreshold());
        const Raster bright = mapped(image, [&](const Channels& c) { return c[0] * 0.2125f + c[1] * 0.7154f + c[2] * 0.0721f >= threshold * c[3] ? c : Channels{}; });
        return glowing(image, bright, 1, context.scale);
    }
    Bounds Glow::boundsFor(const Bounds& content) const { return input_.bounds(content); }
    Raster Glow::apply(const EffectContext& context, const Raster& source) const
    {
        const Raster image = input_.pixels(context, source);
        return glowing(image, image, std::clamp(getLevel(), 0.0, 1.0), context.scale);
    }

    Bounds ColorAdjust::boundsFor(const Bounds& content) const { return input_.bounds(content); }
    Raster ColorAdjust::apply(const EffectContext& context, const Raster& source) const
    {
        const auto limited = [](double v) { return std::clamp(v, -1.0, 1.0); };
        const double hue = limited(getHue()) * 180, saturation = limited(getSaturation()), brightness = limited(getBrightness()), contrast = limited(getContrast());
        const double factor = contrast > 0 ? 1 + 3 * contrast : 1 + contrast;
        const auto towards = [](double value, double change) { return change > 0 ? value + (1 - value) * change : value * (1 + change); };
        return mapped(input_.pixels(context, source), [&](const Channels& c) {
            std::array<double, 3> rgb;
            for (std::size_t i = 0; i < 3; ++i)
                rgb[i] = (c[i] / c[3] - 0.5) * factor + 0.5; // not limited until the end
            const double most = std::max({rgb[0], rgb[1], rgb[2]}), least = std::min({rgb[0], rgb[1], rgb[2]}), range = most - least;
            double h = 0;
            if (range > 0)
                h = 60 * (most == rgb[0] ? (rgb[1] - rgb[2]) / range : most == rgb[1] ? 2 + (rgb[2] - rgb[0]) / range : 4 + (rgb[0] - rgb[1]) / range);
            double s = most == 0 ? 0 : range / most, b = most;
            s = std::clamp(towards(s, saturation) * (brightness > 0 ? 1 - brightness : 1), 0.0, 1.0);
            b = std::clamp(towards(b, brightness), 0.0, 1.0);
            h = std::fmod(h + hue + 720, 360) / 60;
            Channels result;
            result[3] = c[3];
            for (std::size_t i = 0; i < 3; ++i)
            {
                const double k = std::fmod((i == 0 ? 5 : i == 1 ? 3 : 1) + h, 6);
                result[i] = static_cast<float>(b - b * s * std::max(0.0, std::min({k, 4 - k, 1.0}))) * c[3];
            }
            return result;
        });
    }

    Bounds SepiaTone::boundsFor(const Bounds& content) const { return input_.bounds(content); }
    Raster SepiaTone::apply(const EffectContext& context, const Raster& source) const
    {
        const auto level = static_cast<float>(std::clamp(getLevel(), 0.0, 1.0));
        return mapped(input_.pixels(context, source), [&](Channels c) {
            const float gray = c[0] * 0.3f + c[1] * 0.59f + c[2] * 0.11f;
            constexpr float tone[] = {1.6f, 1.2f, 0.9f};
            for (std::size_t i = 0; i < 3; ++i)
                c[i] += (std::min(c[3], gray * tone[i]) - c[i]) * level;
            return c;
        });
    }

    // ---- Combinations -------------------------------------------------------------------------

    Bounds Reflection::boundsFor(const Bounds& content) const
    {
        const Bounds b = input_.bounds(content);
        return b.united({b.getMinX(), b.getMaxY() + getTopOffset(), b.getWidth(), b.getHeight() * std::clamp(getFraction(), 0.0, 1.0)});
    }
    Raster Reflection::apply(const EffectContext& context, const Raster& source) const
    {
        const Raster image = input_.pixels(context, source);
        const Bounds area = context.toPixels.transform(input_.bounds(context.content));
        const int bottom = static_cast<int>(std::lround(area.getMaxY())), top = bottom + static_cast<int>(std::lround(getTopOffset() * context.scale));
        const int height = static_cast<int>(std::lround(area.getHeight() * std::clamp(getFraction(), 0.0, 1.0)));
        const Raster mirrored = filled(image.x, top, image.x + image.width, top + height, [&](int x, int y) {
            Channels c = unpack(image.at(x, bottom - 1 - (y - top)));
            const double opacity = getTopOpacity() + (getBottomOpacity() - getTopOpacity()) * (y - top) / height;
            for (auto& v : c)
                v *= static_cast<float>(std::clamp(opacity, 0.0, 1.0));
            return pack(c);
        });
        return joined(image, mirrored, over);
    }

    Bounds Blend::boundsFor(const Bounds& content) const { return bottomInput_.bounds(content).united(topInput_.bounds(content)); }
    Raster Blend::apply(const EffectContext& context, const Raster& source) const
    {
        const auto opacity = static_cast<float>(std::clamp(getOpacity(), 0.0, 1.0));
        return joined(topInput_.pixels(context, source), bottomInput_.pixels(context, source), [&](Pixel top, Pixel bottom) { return blended(getMode(), top, bottom, opacity); });
    }

    Bounds ColorInput::boundsFor(const Bounds&) const { return {getX(), getY(), getWidth(), getHeight()}; }
    Raster ColorInput::apply(const EffectContext& context, const Raster&) const
    {
        const Bounds area = boundsFor({});
        return painted(context, area, [&](detail::Painter& painter) { painter.fillRect(area, getPaint()); });
    }

    Bounds ImageInput::boundsFor(const Bounds&) const { return getSource() ? Bounds(getX(), getY(), getSource()->getWidth(), getSource()->getHeight()) : Bounds(); }
    Raster ImageInput::apply(const EffectContext& context, const Raster&) const
    {
        const Bounds area = boundsFor({});
        const auto texture = getSource() ? getSource()->texture() : nullptr;
        return painted(context, area, [&](detail::Painter& painter) {
            if (texture)
                painter.drawImage(texture, Bounds(0, 0, texture->width(), texture->height()), area);
        });
    }

    // ---- Moving pixels ------------------------------------------------------------------------

    Bounds PerspectiveTransform::boundsFor(const Bounds&) const
    {
        return Bounds::ofCorners(std::min({getUlx(), getUrx(), getLrx(), getLlx()}), std::min({getUly(), getUry(), getLry(), getLly()}), std::max({getUlx(), getUrx(), getLrx(), getLlx()}),
                                 std::max({getUly(), getUry(), getLry(), getLly()}));
    }
    Raster PerspectiveTransform::apply(const EffectContext& context, const Raster& source) const
    {
        const Raster image = input_.pixels(context, source);
        const Bounds from = context.toPixels.transform(input_.bounds(context.content)), to = context.toPixels.transform(boundsFor({}));
        const Point2D p0 = context.toPixels.transform(Point2D(getUlx(), getUly())), p1 = context.toPixels.transform(Point2D(getUrx(), getUry())),
                      p2 = context.toPixels.transform(Point2D(getLrx(), getLry())), p3 = context.toPixels.transform(Point2D(getLlx(), getLly()));
        // The projection of the unit square to the four points: x = (a u + b v + c) / (g u + h v + 1), y = (d u + e v + f) / ...
        const double sx = p0.getX() - p1.getX() + p2.getX() - p3.getX(), sy = p0.getY() - p1.getY() + p2.getY() - p3.getY();
        const double dx1 = p1.getX() - p2.getX(), dx2 = p3.getX() - p2.getX(), dy1 = p1.getY() - p2.getY(), dy2 = p3.getY() - p2.getY(), det = dx1 * dy2 - dx2 * dy1;
        if (det == 0 || image.empty())
            return {};
        const double g = (sx * dy2 - dx2 * sy) / det, h = (dx1 * sy - sx * dy1) / det;
        const double a = p1.getX() - p0.getX() + g * p1.getX(), b = p3.getX() - p0.getX() + h * p3.getX(), c = p0.getX();
        const double d = p1.getY() - p0.getY() + g * p1.getY(), e = p3.getY() - p0.getY() + h * p3.getY(), f = p0.getY();
        return filled(static_cast<int>(std::floor(to.getMinX())), static_cast<int>(std::floor(to.getMinY())), static_cast<int>(std::ceil(to.getMaxX())), static_cast<int>(std::ceil(to.getMaxY())),
                      [&](int px, int py) {
                          const double x = px + 0.5, y = py + 0.5;
                          // The adjugate of the matrix is its inverse up to a factor, which cancels out.
                          const double u = (e - f * h) * x + (c * h - b) * y + (b * f - c * e), v = (f * g - d) * x + (a - c * g) * y + (c * d - a * f), w = (d * h - e * g) * x + (b * g - a * h) * y + (a * e - b * d);
                          if (w == 0 || u / w < -0.1 || u / w > 1.1 || v / w < -0.1 || v / w > 1.1)
                              return Pixel(0);
                          return pack(sampled(image, from.getMinX() + u / w * from.getWidth(), from.getMinY() + v / w * from.getHeight()));
                      });
    }

    FloatMap::FloatMap(int width, int height) : width_(width), height_(height)
    {
        if (width < 1 || height < 1 || width > 4096 || height > 4096)
            throw std::invalid_argument("The size of a FloatMap must be from 1 to 4096");
        samples_.resize(static_cast<std::size_t>(width) * static_cast<std::size_t>(height) * 4);
    }
    void FloatMap::resize(int width, int height)
    {
        FloatMap other(width, height);
        for (int y = 0; y < std::min(height, height_); ++y)
            for (int x = 0; x < std::min(width, width_); ++x)
                for (int band = 0; band < 4; ++band)
                    other.setSample(x, y, band, getSample(x, y, band));
        *this = std::move(other);
    }
    std::size_t FloatMap::index(int x, int y, int band) const
    {
        if (x < 0 || y < 0 || x >= width_ || y >= height_ || band < 0 || band > 3)
            throw std::out_of_range("No such sample in the FloatMap");
        return (static_cast<std::size_t>(y) * static_cast<std::size_t>(width_) + static_cast<std::size_t>(x)) * 4 + static_cast<std::size_t>(band);
    }
    void FloatMap::setSample(int x, int y, int band, float s) { samples_[index(x, y, band)] = s; }

    Bounds DisplacementMap::boundsFor(const Bounds& content) const { return input_.bounds(content); }
    Raster DisplacementMap::apply(const EffectContext& context, const Raster& source) const
    {
        const Raster image = input_.pixels(context, source);
        if (!getMapData() || image.empty())
            return image;
        const auto& map = *getMapData();
        const Bounds area = context.toPixels.transform(input_.bounds(context.content));
        return filled(image.x, image.y, image.x + image.width, image.y + image.height, [&](int x, int y) {
            const double u = (x + 0.5 - area.getMinX()) / area.getWidth(), v = (y + 0.5 - area.getMinY()) / area.getHeight();
            const int mx = std::clamp(static_cast<int>(u * map.getWidth()), 0, map.getWidth() - 1), my = std::clamp(static_cast<int>(v * map.getHeight()), 0, map.getHeight() - 1);
            double fromU = u + getOffsetX() + getScaleX() * static_cast<double>(map.getSample(mx, my, 0)), fromV = v + getOffsetY() + getScaleY() * static_cast<double>(map.getSample(mx, my, 1));
            if (isWrap())
            {
                fromU -= std::floor(fromU);
                fromV -= std::floor(fromV);
            }
            return pack(sampled(image, area.getMinX() + fromU * area.getWidth(), area.getMinY() + fromV * area.getHeight()));
        });
    }

    // ---- Lighting -----------------------------------------------------------------------------

    Lighting::Lighting()
    {
        setLight(std::make_shared<Light::Distant>());
        setBumpInput(std::make_shared<Shadow>(10, paint::Color::BLACK));
    }
    Bounds Lighting::boundsFor(const Bounds& content) const { return contentInput_.bounds(content); }
    Raster Lighting::apply(const EffectContext& context, const Raster& source) const
    {
        using Vector = std::array<double, 3>;
        const auto unit = [](const Vector& v) {
            const double length = std::sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
            return length > 0 ? Vector{v[0] / length, v[1] / length, v[2] / length} : v;
        };
        const auto dot = [](const Vector& p, const Vector& q) { return p[0] * q[0] + p[1] * q[1] + p[2] * q[2]; };

        Raster image = contentInput_.pixels(context, source);
        if (!getLight())
            return image;
        const Raster bumps = bumpInput_.pixels(context, source);
        const auto height = [&](int x, int y) { return static_cast<double>(bumps.at(x, y) >> 24) / 255; };
        const Bounds origin = context.toPixels.transform(contentInput_.bounds(context.content));
        const auto* distant = dynamic_cast<const Light::Distant*>(getLight().get());
        const auto* point = dynamic_cast<const Light::Point*>(getLight().get());
        const auto* spot = dynamic_cast<const Light::Spot*>(getLight().get());
        Vector direction{}, place{}, axis{};
        if (distant != nullptr)
        {
            const double azimuth = distant->getAzimuth() * std::numbers::pi / 180, elevation = distant->getElevation() * std::numbers::pi / 180;
            direction = {std::cos(azimuth) * std::cos(elevation), std::sin(azimuth) * std::cos(elevation), std::sin(elevation)};
        }
        if (point != nullptr)
            place = {origin.getMinX() + point->getX() * context.scale, origin.getMinY() + point->getY() * context.scale, point->getZ() * context.scale};
        if (spot != nullptr)
            axis = unit({spot->getPointsAtX() - spot->getX(), spot->getPointsAtY() - spot->getY(), spot->getPointsAtZ() - spot->getZ()});
        const auto& tint = getLight()->getColor();
        const double color[] = {tint.getRed(), tint.getGreen(), tint.getBlue()};
        const double depth = getSurfaceScale();
        for (int y = image.y; y < image.y + image.height; ++y)
            for (int x = image.x; x < image.x + image.width; ++x)
            {
                Pixel& pixel = image(x, y);
                if (pixel == 0)
                    continue;
                const double left = height(x - 1, y - 1) + 2 * height(x - 1, y) + height(x - 1, y + 1), right = height(x + 1, y - 1) + 2 * height(x + 1, y) + height(x + 1, y + 1);
                const double above = height(x - 1, y - 1) + 2 * height(x, y - 1) + height(x + 1, y - 1), below = height(x - 1, y + 1) + 2 * height(x, y + 1) + height(x + 1, y + 1);
                const Vector normal = unit({-depth * (right - left) / 4, -depth * (below - above) / 4, 1});
                const Vector light = point != nullptr ? unit({place[0] - x - 0.5, place[1] - y - 0.5, place[2] - depth * height(x, y)}) : direction;
                double power = 1;
                if (spot != nullptr)
                    power = std::pow(std::max(0.0, -dot(light, axis)), spot->getSpecularExponent());
                const double diffuse = std::max(0.0, dot(normal, light)) * getDiffuseConstant() * power;
                const double specular = std::pow(std::max(0.0, dot(normal, unit({light[0], light[1], light[2] + 1}))), getSpecularExponent()) * getSpecularConstant() * power;
                Channels c = unpack(pixel);
                const double shine = std::clamp(specular * std::max({color[0], color[1], color[2]}), 0.0, 1.0);
                for (std::size_t i = 0; i < 3; ++i)
                    c[i] = static_cast<float>(std::clamp(specular * color[i], 0.0, 1.0) * static_cast<double>(c[3]) + static_cast<double>(c[i]) * std::min(1.0, diffuse * color[i]) * (1 - shine));
                pixel = pack(c);
            }
        return image;
    }
}
