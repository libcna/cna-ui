// SPDX-License-Identifier: MIT
#include "CNAUI/detail/render/SoftwareRenderer.hpp"

#include "Blend.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <utility>

namespace cnaui::detail
{
    namespace
    {
        using Channels = std::array<float, 4>; // premultiplied, 0 to 255

        Channels unpack(Pixel p) { return {static_cast<float>(p & 255), static_cast<float>((p >> 8) & 255), static_cast<float>((p >> 16) & 255), static_cast<float>(p >> 24)}; }

        int wrapped(int at, int size, TextureWrap wrap)
        {
            if (wrap == TextureWrap::Clamp)
                return std::clamp(at, 0, size - 1);
            const int period = wrap == TextureWrap::Mirror ? 2 * size : size;
            at = (at % period + period) % period;
            return at < size ? at : period - 1 - at;
        }

        Channels sample(const TextureSource& texture, bool smooth, float u, float v)
        {
            const auto texel = [&](int x, int y) {
                return unpack(texture.pixels()[static_cast<std::size_t>(wrapped(y, texture.height(), texture.wrap())) * static_cast<std::size_t>(texture.width()) +
                                               static_cast<std::size_t>(wrapped(x, texture.width(), texture.wrap()))]);
            };
            const float x = u * static_cast<float>(texture.width()), y = v * static_cast<float>(texture.height());
            if (!smooth)
                return texel(static_cast<int>(std::floor(x)), static_cast<int>(std::floor(y)));
            const float left = std::floor(x - 0.5f), top = std::floor(y - 0.5f);
            const float fx = x - 0.5f - left, fy = y - 0.5f - top;
            const int ix = static_cast<int>(left), iy = static_cast<int>(top);
            const Channels a = texel(ix, iy), b = texel(ix + 1, iy), c = texel(ix, iy + 1), d = texel(ix + 1, iy + 1);
            Channels result;
            for (std::size_t i = 0; i < 4; ++i)
                result[i] = (a[i] * (1 - fx) + b[i] * fx) * (1 - fy) + (c[i] * (1 - fx) + d[i] * fx) * fy;
            return result;
        }

        /// Twice the signed area of (a, b, p). Computed the same way for both directions of an edge,
        /// so that neighboring triangles never disagree about a pixel.
        double side(const Vertex& a, const Vertex& b, double x, double y)
        {
            const bool swap = b.x < a.x || (b.x == a.x && b.y < a.y);
            const Vertex &from = swap ? b : a, &to = swap ? a : b;
            const double area = (static_cast<double>(to.x) - from.x) * (y - from.y) - (static_cast<double>(to.y) - from.y) * (x - from.x);
            return swap ? -area : area;
        }

        void drawTriangle(const TextureSource& texture, const Vertex& v0, const Vertex* v1, const Vertex* v2, DrawMode how, std::vector<Pixel>& pixels, int width, int height)
        {
            const BlendMode mode = how.blend;
            const bool smooth = how.smooth && texture.smooth();
            double area = side(v0, *v1, v2->x, v2->y);
            if (area == 0 || !std::isfinite(area))
                return;
            if (area < 0)
            {
                std::swap(v1, v2);
                area = -area;
            }
            // A pixel on an edge belongs to the triangle whose top or left edge it is.
            const auto owns = [](const Vertex& a, const Vertex& b) { return (a.y == b.y && b.x > a.x) || b.y < a.y; };
            const bool own0 = owns(*v1, *v2), own1 = owns(*v2, v0), own2 = owns(v0, *v1);
            const auto first = [](float least, int limit) { return static_cast<int>(std::clamp(std::floor(least - 0.5f), 0.0f, static_cast<float>(limit))); };
            const auto last = [](float most, int limit) { return static_cast<int>(std::clamp(std::ceil(most + 0.5f), 0.0f, static_cast<float>(limit))); };
            const int x0 = first(std::min({v0.x, v1->x, v2->x}), width), x1 = last(std::max({v0.x, v1->x, v2->x}), width);
            const int y0 = first(std::min({v0.y, v1->y, v2->y}), height), y1 = last(std::max({v0.y, v1->y, v2->y}), height);
            const Channels c0 = unpack(v0.color), c1 = unpack(v1->color), c2 = unpack(v2->color);
            const bool flat = v0.u == v1->u && v0.u == v2->u && v0.v == v1->v && v0.v == v2->v && v0.color == v1->color && v0.color == v2->color;
            Channels constant{};
            if (flat)
            {
                const Channels texel = sample(texture, smooth, v0.u, v0.v);
                for (std::size_t i = 0; i < 4; ++i)
                    constant[i] = texel[i] * c0[i] / 255;
            }
            const auto wholeByte = [](float v) { return static_cast<std::uint32_t>(v + 0.5f); };
            const Pixel solid = flat && mode == BlendMode::SRC_OVER && constant[3] >= 254.99f ? packPixel(wholeByte(constant[0]), wholeByte(constant[1]), wholeByte(constant[2]), 255) : 0;
            for (int y = y0; y < y1; ++y)
            {
                // Where the row crosses the triangle, with a pixel to spare; the tests below are exact.
                double from = x1, to = x0;
                for (const auto& [a, b] : {std::pair(&v0, v1), std::pair(v1, v2), std::pair(v2, &v0)})
                {
                    const double low = std::min(a->y, b->y), high = std::max(a->y, b->y), at = std::clamp(y + 0.5, low, high);
                    if (std::abs(at - y - 0.5) > 0.51)
                        continue;
                    const double cross = high == low ? a->x : a->x + (static_cast<double>(b->x) - a->x) * (at - a->y) / (static_cast<double>(b->y) - a->y);
                    from = std::min({from, cross, high == low ? static_cast<double>(b->x) : cross});
                    to = std::max({to, cross, high == low ? static_cast<double>(b->x) : cross});
                }
                const int left = std::max(x0, static_cast<int>(std::floor(from)) - 2), right = std::min(x1, static_cast<int>(std::ceil(to)) + 2);
                for (int x = left; x < right; ++x)
                {
                    const double px = x + 0.5, py = y + 0.5;
                    const double e0 = side(*v1, *v2, px, py), e1 = side(*v2, v0, px, py), e2 = side(v0, *v1, px, py);
                    if (e0 < 0 || e1 < 0 || e2 < 0 || (e0 == 0 && !own0) || (e1 == 0 && !own1) || (e2 == 0 && !own2))
                        continue;
                    Pixel& target = pixels[static_cast<std::size_t>(y) * static_cast<std::size_t>(width) + static_cast<std::size_t>(x)];
                    if (solid != 0)
                    {
                        target = solid;
                        continue;
                    }
                    const auto w0 = static_cast<float>(e0 / area), w1 = static_cast<float>(e1 / area), w2 = 1 - w0 - w1;
                    Channels color = constant;
                    if (!flat)
                    {
                        const Channels texel = sample(texture, smooth, w0 * v0.u + w1 * v1->u + w2 * v2->u, w0 * v0.v + w1 * v1->v + w2 * v2->v);
                        for (std::size_t i = 0; i < 4; ++i)
                            color[i] = texel[i] * (w0 * c0[i] + w1 * c1[i] + w2 * c2[i]) / 255;
                    }
                    if (color[3] <= 0 && color[0] <= 0 && color[1] <= 0 && color[2] <= 0)
                        continue;
                    const Channels below = unpack(target);
                    if (mode != BlendMode::SRC_OVER)
                    {
                        const auto unit = [](Channels c) {
                            for (float& v : c)
                                v /= 255;
                            return c;
                        };
                        const Channels mixed = blendColors(mode, unit(color), unit(below));
                        const auto byte = [&](std::size_t i) { return static_cast<std::uint32_t>(std::clamp(mixed[i], 0.0f, std::min(1.0f, mixed[3])) * 255 + 0.5f); };
                        target = packPixel(byte(0), byte(1), byte(2), byte(3));
                        continue;
                    }
                    const auto blend = [&](std::size_t i) { return static_cast<std::uint32_t>(std::clamp(color[i] + below[i] * (1 - color[3] / 255) + 0.5f, 0.0f, 255.0f)); };
                    target = packPixel(blend(0), blend(1), blend(2), blend(3));
                }
            }
        }
    }

    void drawSoftware(const DrawList& list, std::vector<Pixel>& pixels, int width, int height)
    {
        for (const auto& batch : list.batches)
        {
            const Vertex* vertices = list.vertices.data() + batch.firstVertex;
            const std::uint16_t* indices = list.indices.data() + batch.firstIndex;
            for (std::uint32_t i = 0; i + 2 < batch.indexCount; i += 3)
                drawTriangle(*batch.texture, vertices[indices[i]], &vertices[indices[i + 1]], &vertices[indices[i + 2]], batch.mode, pixels, width, height);
        }
    }
}
