// SPDX-License-Identifier: MIT
#include "CNAUI/detail/render/SoftwareRenderer.hpp"

#include "Blend.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <functional>
#include <optional>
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

    namespace
    {
        /// A corner in homogeneous device pixels with what is carried along.
        struct Clipped
        {
            double x, y, z, w;
            double u, v;
            Channels color;
        };

        Clipped mix(const Clipped& a, const Clipped& b, double t)
        {
            Clipped r{a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t, a.z + (b.z - a.z) * t, a.w + (b.w - a.w) * t, a.u + (b.u - a.u) * t, a.v + (b.v - a.v) * t, {}};
            for (std::size_t i = 0; i < 4; ++i)
                r.color[i] = static_cast<float>(a.color[i] + (b.color[i] - a.color[i]) * t);
            return r;
        }

        /// Cuts away what lies behind the near plane (z < 0) or beyond the far one (z > w).
        std::vector<Clipped> clipToDepth(std::vector<Clipped> polygon)
        {
            constexpr double tiny = 1e-9;
            const std::array<std::function<double(const Clipped&)>, 3> planes{[](const Clipped& c) { return c.z; }, [](const Clipped& c) { return c.w - c.z; },
                                                                               [](const Clipped& c) { return c.w - tiny; }};
            for (const auto& inside : planes)
            {
                std::vector<Clipped> kept;
                for (std::size_t i = 0; i < polygon.size(); ++i)
                {
                    const Clipped &a = polygon[i], &b = polygon[(i + 1) % polygon.size()];
                    const double da = inside(a), db = inside(b);
                    if (da >= 0)
                        kept.push_back(a);
                    if ((da >= 0) != (db >= 0))
                        kept.push_back(mix(a, b, da / (da - db)));
                }
                polygon = std::move(kept);
                if (polygon.size() < 3)
                    return {};
            }
            return polygon;
        }

        /// The part of a line between the near and the far plane, if there is one.
        std::optional<std::pair<Clipped, Clipped>> clipSegment(Clipped a, Clipped b)
        {
            constexpr double tiny = 1e-9;
            const std::array<std::function<double(const Clipped&)>, 3> planes{[](const Clipped& c) { return c.z; }, [](const Clipped& c) { return c.w - c.z; },
                                                                               [](const Clipped& c) { return c.w - tiny; }};
            for (const auto& inside : planes)
            {
                const double da = inside(a), db = inside(b);
                if (da < 0 && db < 0)
                    return std::nullopt;
                if (da < 0)
                    a = mix(a, b, da / (da - db));
                else if (db < 0)
                    b = mix(a, b, da / (da - db));
            }
            return std::pair(a, b);
        }

        /// A triangle after the division by w: x and y in device pixels, the depth, and 1 / w with the carried values
        /// divided by w, so that they are interpolated as they lie in space.
        struct Projected
        {
            Vertex at; // only x and y are used
            double depth, q, uq, vq;
            Channels colorQ;
        };

        struct Space
        {
            std::vector<float>* depth;
            bool test;
            int left, top, right, bottom; // the scissor box
            bool add = false;             // BlendMode::ADD: the colour is added to what is there
        };

        /// Puts one pixel of a triangle or line in space: hidden by what is nearer, nothing where it is transparent.
        void putSpacePixel(std::vector<Pixel>& pixels, std::size_t at, const Space& space, double depth, const Channels& color)
        {
            // Compared as it is stored, so that a second pass over the same triangle passes.
            if (space.test && static_cast<float>(depth) > (*space.depth)[at])
                return;
            if (color[3] <= 0.5f) // nothing: neither shows nor hides what is behind, as in JavaFX (DepthLab)
                return;
            if (space.test)
                (*space.depth)[at] = static_cast<float>(depth);
            Pixel& target = pixels[at];
            const Channels below = unpack(target);
            if (space.add)
            {
                const auto sum = [&](std::size_t i) { return static_cast<std::uint32_t>(std::clamp(color[i] + below[i] + 0.5f, 0.0f, 255.0f)); };
                const auto alpha = static_cast<std::uint32_t>(std::clamp(color[3] + below[3] * (1 - color[3] / 255) + 0.5f, 0.0f, 255.0f));
                target = packPixel(sum(0), sum(1), sum(2), alpha);
                return;
            }
            const auto blend = [&](std::size_t i) { return static_cast<std::uint32_t>(std::clamp(color[i] + below[i] * (1 - color[3] / 255) + 0.5f, 0.0f, 255.0f)); };
            target = packPixel(blend(0), blend(1), blend(2), blend(3));
        }

        void drawProjectedTriangle(const TextureSource& texture, bool smooth, const Projected* p0, const Projected* p1, const Projected* p2, const Space& space,
                                   std::vector<Pixel>& pixels, int width)
        {
            double area = side(p0->at, p1->at, p2->at.x, p2->at.y);
            if (area == 0 || !std::isfinite(area))
                return;
            if (area < 0)
            {
                std::swap(p1, p2);
                area = -area;
            }
            const auto owns = [](const Vertex& a, const Vertex& b) { return (a.y == b.y && b.x > a.x) || b.y < a.y; };
            const bool own0 = owns(p1->at, p2->at), own1 = owns(p2->at, p0->at), own2 = owns(p0->at, p1->at);
            const double minX = std::min({p0->at.x, p1->at.x, p2->at.x}), maxX = std::max({p0->at.x, p1->at.x, p2->at.x});
            const double minY = std::min({p0->at.y, p1->at.y, p2->at.y}), maxY = std::max({p0->at.y, p1->at.y, p2->at.y});
            const int x0 = std::max(space.left, static_cast<int>(std::clamp(std::floor(minX - 0.5), -1.0, 1e7))), x1 = std::min(space.right, static_cast<int>(std::clamp(std::ceil(maxX + 0.5), -1.0, 1e7)));
            const int y0 = std::max(space.top, static_cast<int>(std::clamp(std::floor(minY - 0.5), -1.0, 1e7))), y1 = std::min(space.bottom, static_cast<int>(std::clamp(std::ceil(maxY + 0.5), -1.0, 1e7)));
            for (int y = y0; y < y1; ++y)
                for (int x = x0; x < x1; ++x)
                {
                    const double px = x + 0.5, py = y + 0.5;
                    const double e0 = side(p1->at, p2->at, px, py), e1 = side(p2->at, p0->at, px, py), e2 = side(p0->at, p1->at, px, py);
                    if (e0 < 0 || e1 < 0 || e2 < 0 || (e0 == 0 && !own0) || (e1 == 0 && !own1) || (e2 == 0 && !own2))
                        continue;
                    const double w0 = e0 / area, w1 = e1 / area, w2 = 1 - w0 - w1;
                    const std::size_t at = static_cast<std::size_t>(y) * static_cast<std::size_t>(width) + static_cast<std::size_t>(x);
                    const double depth = w0 * p0->depth + w1 * p1->depth + w2 * p2->depth;
                    if (space.test && static_cast<float>(depth) > (*space.depth)[at])
                        continue;
                    // (the rest as putSpacePixel, but the texture is only sampled where the depth test passes)
                    const double q = w0 * p0->q + w1 * p1->q + w2 * p2->q;
                    const auto u = static_cast<float>((w0 * p0->uq + w1 * p1->uq + w2 * p2->uq) / q), v = static_cast<float>((w0 * p0->vq + w1 * p1->vq + w2 * p2->vq) / q);
                    const Channels texel = sample(texture, smooth, u, v);
                    Channels color;
                    for (std::size_t i = 0; i < 4; ++i)
                        color[i] = static_cast<float>(texel[i] * ((w0 * p0->colorQ[i] + w1 * p1->colorQ[i] + w2 * p2->colorQ[i]) / q) / 255);
                    putSpacePixel(pixels, at, space, depth, color);
                }
        }

        /// A line a pixel wide: on each pixel along its longer extent, the pixel whose centre is nearest to it, the
        /// lower one where two are as near, as GL draws it (tools/javafx-probes/WindingLab: a line at y 50 on row 49).
        void drawProjectedLine(const TextureSource& texture, bool smooth, const Projected& a, const Projected& b, const Space& space, std::vector<Pixel>& pixels, int width)
        {
            const double dx = static_cast<double>(b.at.x) - a.at.x, dy = static_cast<double>(b.at.y) - a.at.y;
            const bool alongX = std::abs(dx) >= std::abs(dy);
            const double from = alongX ? std::min(a.at.x, b.at.x) : std::min(a.at.y, b.at.y), to = alongX ? std::max(a.at.x, b.at.x) : std::max(a.at.y, b.at.y);
            const double extent = alongX ? dx : dy;
            if (extent == 0 || !std::isfinite(extent))
                return;
            const int first = static_cast<int>(std::ceil(from - 0.5)), last = static_cast<int>(std::ceil(to - 0.5)); // centres in [from, to)
            for (int major = first; major < last; ++major)
            {
                const double t = ((major + 0.5) - (alongX ? a.at.x : a.at.y)) / extent;
                const double minorAt = alongX ? a.at.y + dy * t : a.at.x + dx * t;
                const int minor = static_cast<int>(std::ceil(minorAt)) - 1;
                const int x = alongX ? major : minor, y = alongX ? minor : major;
                if (x < space.left || x >= space.right || y < space.top || y >= space.bottom)
                    continue;
                const double q = a.q + (b.q - a.q) * t;
                const auto u = static_cast<float>((a.uq + (b.uq - a.uq) * t) / q), v = static_cast<float>((a.vq + (b.vq - a.vq) * t) / q);
                const Channels texel = sample(texture, smooth, u, v);
                Channels color;
                for (std::size_t i = 0; i < 4; ++i)
                    color[i] = static_cast<float>(texel[i] * ((a.colorQ[i] + (b.colorQ[i] - a.colorQ[i]) * t) / q) / 255);
                putSpacePixel(pixels, static_cast<std::size_t>(y) * static_cast<std::size_t>(width) + static_cast<std::size_t>(x), space, a.depth + (b.depth - a.depth) * t, color);
            }
        }

        void drawSpaceBatch(const DrawList& list, const DrawBatch& batch, std::vector<float>& depth, std::vector<Pixel>& pixels, int width, int height)
        {
            // Lists for this renderer have no MeshDraws: their shapes come lit (DrawList::litMeshes is false).
            if (batch.mode.view < 0 || static_cast<std::size_t>(batch.mode.view) >= list.views.size() || batch.mode.mesh >= 0)
                return;
            const View3D& view = list.views[static_cast<std::size_t>(batch.mode.view)];
            const Space space{&depth, batch.mode.depthTest, std::max(0, static_cast<int>(std::floor(view.scissor.getMinX()))), std::max(0, static_cast<int>(std::floor(view.scissor.getMinY()))),
                              std::min(width, static_cast<int>(std::ceil(view.scissor.getMaxX()))), std::min(height, static_cast<int>(std::ceil(view.scissor.getMaxY())))};
            if (space.right <= space.left || space.bottom <= space.top)
                return;
            Space how = space;
            how.add = batch.mode.blend == BlendMode::ADD;
            const bool smooth = batch.mode.smooth && batch.texture->smooth();
            const Vertex3D* vertices = list.vertices3D.data() + batch.firstVertex;
            const std::uint16_t* indices = list.indices.data() + batch.firstIndex;
            const auto project = [](const std::vector<Clipped>& clipped) {
                std::vector<Projected> projected;
                for (const auto& c : clipped)
                {
                    const double q = 1 / c.w;
                    Projected p{{static_cast<float>(c.x * q), static_cast<float>(c.y * q), 0, 0, 0}, c.z * q, q, c.u * q, c.v * q, {}};
                    for (std::size_t j = 0; j < 4; ++j)
                        p.colorQ[j] = static_cast<float>(c.color[j] * q);
                    projected.push_back(p);
                }
                return projected;
            };
            const auto corner = [&](std::uint16_t index) {
                const Vertex3D& c = vertices[index];
                const auto h = view.toDevice.transform(c.x, c.y, c.z);
                return Clipped{h[0], h[1], h[2], h[3], c.u, c.v, unpack(c.color)};
            };
            if (batch.mode.lines)
            {
                for (std::uint32_t i = 0; i + 1 < batch.indexCount; i += 2)
                {
                    auto segment = clipSegment(corner(indices[i]), corner(indices[i + 1]));
                    if (!segment)
                        continue;
                    const auto ends = project({segment->first, segment->second});
                    drawProjectedLine(*batch.texture, smooth, ends[0], ends[1], how, pixels, width);
                }
                return;
            }
            for (std::uint32_t i = 0; i + 2 < batch.indexCount; i += 3)
            {
                std::vector<Clipped> polygon;
                for (std::uint32_t k = 0; k < 3; ++k)
                {
                    const Vertex3D& c = vertices[indices[i + k]];
                    const auto h = view.toDevice.transform(c.x, c.y, c.z);
                    polygon.push_back({h[0], h[1], h[2], h[3], c.u, c.v, unpack(c.color)});
                }
                polygon = clipToDepth(std::move(polygon));
                const auto projected = project(polygon);
                for (std::size_t k = 2; k < projected.size(); ++k)
                    drawProjectedTriangle(*batch.texture, smooth, &projected[0], &projected[k - 1], &projected[k], how, pixels, width);
            }
        }
    }

    void drawSoftware(const DrawList& list, std::vector<Pixel>& pixels, int width, int height)
    {
        std::vector<float> depth;
        int lastView = -1;
        for (const auto& batch : list.batches)
        {
            if (batch.mode.view >= 0)
            {
                if (batch.mode.view != lastView) // the depth buffer of each view starts empty
                {
                    depth.assign(static_cast<std::size_t>(width) * static_cast<std::size_t>(height), 1.0f);
                    lastView = batch.mode.view;
                }
                drawSpaceBatch(list, batch, depth, pixels, width, height);
                continue;
            }
            lastView = -1;
            const Vertex* vertices = list.vertices.data() + batch.firstVertex;
            const std::uint16_t* indices = list.indices.data() + batch.firstIndex;
            for (std::uint32_t i = 0; i + 2 < batch.indexCount; i += 3)
                drawTriangle(*batch.texture, vertices[indices[i]], &vertices[indices[i + 1]], &vertices[indices[i + 2]], batch.mode, pixels, width, height);
        }
    }
}
