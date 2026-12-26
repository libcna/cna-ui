// SPDX-License-Identifier: MIT
#include "CNAUI/detail/render/Painter.hpp"

#include <utility>
#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <numbers>

#include "CNAUI/detail/render/Raster.hpp"
#include "CNAUI/detail/render/SoftwareRenderer.hpp"
#include "CNAUI/scene/effect/Effect.hpp"
#include "CNAUI/scene/image/Image.hpp"
#include "PathRasterizer.hpp"

namespace cnaui::detail
{
    using scene::paint::Color;
    using scene::paint::CycleMethod;
    using scene::paint::Paint;
    using scene::shape::FillRule;
    using scene::shape::StrokeType;

    namespace
    {
        Pixel premultiply(const Color& color, double alpha)
        {
            const double a = std::clamp(color.getOpacity() * alpha, 0.0, 1.0);
            const auto byte = [a](double c) { return static_cast<std::uint32_t>(std::lround(c * a * 255)); };
            return packPixel(byte(color.getRed()), byte(color.getGreen()), byte(color.getBlue()), byte(1.0));
        }

        /// FNV-1a over the bytes of numbers; identifies generated images in the cache.
        class Hash
        {
        public:
            Hash& add(std::uint64_t value)
            {
                for (int i = 0; i < 8; ++i)
                {
                    state_ = (state_ ^ (value & 255)) * 1099511628211ULL;
                    value >>= 8;
                }
                return *this;
            }
            Hash& add(double value) { return add(std::bit_cast<std::uint64_t>(value)); }
            Hash& add(int value) { return add(static_cast<std::uint64_t>(static_cast<std::int64_t>(value))); }
            Hash& add(const Color& c) { return add(c.getRed()).add(c.getGreen()).add(c.getBlue()).add(c.getOpacity()); }
            Hash& add(const std::vector<scene::paint::Stop>& stops)
            {
                for (const auto& stop : stops)
                    add(stop.offset).add(stop.color);
                return *this;
            }
            [[nodiscard]] std::uint64_t value() const { return state_; }

        private:
            std::uint64_t state_ = 14695981039346656037ULL;
        };

        double cycled(double t, CycleMethod cycle)
        {
            if (cycle == CycleMethod::REPEAT)
                return t - std::floor(t);
            if (cycle == CycleMethod::REFLECT)
                return 1 - std::abs(t - 2 * std::floor(t / 2) - 1);
            return std::clamp(t, 0.0, 1.0);
        }

        /// Gradient parameter at a point given in the units of the gradient's own coordinates.
        double parameterAt(const scene::paint::LinearGradient& g, Point2D p)
        {
            const double dx = g.getEndX() - g.getStartX(), dy = g.getEndY() - g.getStartY(), square = dx * dx + dy * dy;
            return square == 0 ? 1.0 : ((p.getX() - g.getStartX()) * dx + (p.getY() - g.getStartY()) * dy) / square;
        }
        double parameterAt(const scene::paint::RadialGradient& g, Point2D p)
        {
            if (g.getRadius() <= 0)
                return 1.0;
            // On the unit circle: the distance from the focus relative to that of the edge behind p.
            const double x = (p.getX() - g.getCenterX()) / g.getRadius(), y = (p.getY() - g.getCenterY()) / g.getRadius();
            const double f = std::clamp(g.getFocusDistance(), -0.99, 0.99), angle = g.getFocusAngle() * std::numbers::pi / 180;
            const double fx = f * std::cos(angle), fy = f * std::sin(angle), dx = x - fx, dy = y - fy, square = dx * dx + dy * dy;
            if (square == 0)
                return 0.0;
            const double b = fx * dx + fy * dy, c = fx * fx + fy * fy - 1;
            return square / (-b + std::sqrt(std::max(0.0, b * b - square * c)));
        }

        Matrix unitSpace(bool proportional, const Bounds& b)
        {
            if (!proportional)
                return {};
            const double w = b.getWidth() > 0 ? b.getWidth() : 1, h = b.getHeight() > 0 ? b.getHeight() : 1;
            return Matrix::scaling(1 / w, 1 / h) * Matrix::translation(-b.getMinX(), -b.getMinY());
        }

        template <typename Distance>
        void clipHalfPlane(std::vector<Vertex>& polygon, std::vector<Vertex>& scratch, Distance distance)
        {
            scratch.clear();
            for (std::size_t i = 0; i < polygon.size(); ++i)
            {
                const Vertex& a = polygon[i];
                const Vertex& b = polygon[(i + 1) % polygon.size()];
                const double da = distance(a), db = distance(b);
                if (da >= 0)
                    scratch.push_back(a);
                if ((da >= 0) == (db >= 0))
                    continue;
                const double t = da / (da - db);
                const auto mix = [t](float p, float q) { return static_cast<float>(p + (q - p) * t); };
                Vertex v{mix(a.x, b.x), mix(a.y, b.y), mix(a.u, b.u), mix(a.v, b.v), 0};
                for (unsigned shift = 0; shift < 32; shift += 8)
                {
                    const double p = (a.color >> shift) & 255, q = (b.color >> shift) & 255;
                    v.color |= static_cast<Pixel>(std::lround(p + (q - p) * t)) << shift;
                }
                scratch.push_back(v);
            }
            polygon.swap(scratch);
        }

        /// Shapes thinner than a pixel cannot be inset by half a pixel. Their profile is a triangle,
        /// which has the right area with this height.
        double peakCoverage(double thickness) { return thickness >= 1 ? 1.0 : 2 * thickness / (1 + thickness); }

        double signedArea(const std::vector<Point2D>& p)
        {
            double area = 0;
            for (std::size_t i = 0; i < p.size(); ++i)
            {
                const auto& a = p[i];
                const auto& b = p[(i + 1) % p.size()];
                area += a.getX() * b.getY() - b.getX() * a.getY();
            }
            return area / 2;
        }
    }

    bool Corners::isSquare() const
    {
        for (std::size_t i = 0; i < 4; ++i)
            if (rx[i] > 0 && ry[i] > 0)
                return false;
        return true;
    }

    Corners Corners::fitted(double width, double height) const
    {
        double factor = 1;
        const auto limit = [&factor](double sum, double available) {
            if (sum > available && sum > 0)
                factor = std::min(factor, std::max(0.0, available) / sum);
        };
        limit(rx[0] + rx[1], width);
        limit(rx[3] + rx[2], width);
        limit(ry[0] + ry[3], height);
        limit(ry[1] + ry[2], height);
        Corners result = *this;
        for (std::size_t i = 0; i < 4; ++i)
        {
            result.rx[i] *= factor;
            result.ry[i] *= factor;
        }
        return result;
    }

    Corners Corners::grown(double top, double right, double bottom, double left) const
    {
        const double horizontal[] = {left, right, right, left}, vertical[] = {top, top, bottom, bottom};
        Corners result;
        for (std::size_t i = 0; i < 4; ++i)
            if (rx[i] > 0 && ry[i] > 0)
            {
                result.rx[i] = std::max(0.0, rx[i] + horizontal[i]);
                result.ry[i] = std::max(0.0, ry[i] + vertical[i]);
            }
        return result;
    }

    Painter::Painter(DrawList& target, const Bounds& deviceBounds, double scale) : target_(target), outputScale_(scale)
    {
        state_.transform = Matrix::scaling(scale, scale);
        state_.clipBounds = deviceBounds;
    }

    namespace
    {
        /// Where @p local lies on the device, or in a layer, which are flat: what z it is at does not matter.
        Bounds onDevice(const Matrix& m, const Bounds& local)
        {
            const Bounds box = m.transform(local);
            return box.isEmpty() ? box : Bounds(box.getMinX(), box.getMinY(), box.getWidth(), box.getHeight());
        }
    }

    double Painter::deviceScale() const { return std::sqrt(std::abs(state_.transform.determinant())); }

    bool Painter::isHidden(const Bounds& local) const
    {
        const Bounds device = onDevice(state_.transform, local).expanded(1);
        return state_.opacity <= 0 || state_.clipBounds.isEmpty() || !device.intersects(state_.clipBounds);
    }

    void Painter::clip(const Bounds& local)
    {
        const auto& m = state_.transform;
        if (m.isAxisAligned() && state_.clipPolygon.empty())
        {
            const Bounds d = onDevice(m, local);
            state_.clipBounds = state_.clipBounds.intersected(
                Bounds::ofCorners(std::round(d.getMinX()), std::round(d.getMinY()), std::round(d.getMaxX()), std::round(d.getMaxY())));
            return;
        }
        clipToPolygon({m.transform({local.getMinX(), local.getMinY()}), m.transform({local.getMaxX(), local.getMinY()}),
                       m.transform({local.getMaxX(), local.getMaxY()}), m.transform({local.getMinX(), local.getMaxY()})});
    }

    void Painter::clip(const Path2D& path)
    {
        std::vector<Point2D> points;
        for (const auto& line : path.flatten(state_.transform))
            points.insert(points.end(), line.points.begin(), line.points.end());
        if (points.size() < 3)
        {
            state_.clipBounds = {};
            return;
        }
        // Andrew's monotone chain.
        std::ranges::sort(points, [](Point2D a, Point2D b) { return a.getX() != b.getX() ? a.getX() < b.getX() : a.getY() < b.getY(); });
        const auto turn = [](Point2D o, Point2D a, Point2D b) { return (a.getX() - o.getX()) * (b.getY() - o.getY()) - (a.getY() - o.getY()) * (b.getX() - o.getX()); };
        std::vector<Point2D> hull(points.size() * 2);
        std::size_t k = 0;
        for (const auto& p : points)
        {
            while (k >= 2 && turn(hull[k - 2], hull[k - 1], p) <= 0)
                --k;
            hull[k++] = p;
        }
        for (std::size_t i = points.size() - 1, lower = k + 1; i-- > 0;)
        {
            while (k >= lower && turn(hull[k - 2], hull[k - 1], points[i]) <= 0)
                --k;
            hull[k++] = points[i];
        }
        hull.resize(k - 1);
        clipToPolygon(std::move(hull));
    }

    void Painter::clipToPolygon(std::vector<Point2D> polygon)
    {
        if (polygon.size() < 3 || state_.clipBounds.isEmpty())
        {
            state_.clipBounds = {};
            return;
        }
        if (signedArea(polygon) < 0)
            std::ranges::reverse(polygon);
        std::vector<Vertex> region, scratch;
        if (state_.clipPolygon.empty())
        {
            const auto& b = state_.clipBounds;
            for (const Point2D p : {Point2D(b.getMinX(), b.getMinY()), Point2D(b.getMaxX(), b.getMinY()), Point2D(b.getMaxX(), b.getMaxY()), Point2D(b.getMinX(), b.getMaxY())})
                region.push_back({static_cast<float>(p.getX()), static_cast<float>(p.getY()), 0, 0, 0});
        }
        else
            for (const auto& p : state_.clipPolygon)
                region.push_back({static_cast<float>(p.getX()), static_cast<float>(p.getY()), 0, 0, 0});
        for (std::size_t i = 0; i < polygon.size() && !region.empty(); ++i)
        {
            const Point2D a = polygon[i], e = polygon[(i + 1) % polygon.size()] - a;
            clipHalfPlane(region, scratch, [&](const Vertex& v) { return e.getX() * (v.y - a.getY()) - e.getY() * (v.x - a.getX()); });
        }
        state_.clipPolygon.clear();
        state_.clipBounds = {};
        if (region.size() < 3)
            return;
        for (const auto& v : region)
        {
            state_.clipPolygon.emplace_back(v.x, v.y);
            state_.clipBounds = state_.clipBounds.united({v.x, v.y, 0, 0});
        }
    }

    Painter::Source Painter::sourceFor(const Paint& paint, const Bounds& paintBounds) const
    {
        auto& cache = RenderCache::instance();
        Source source;
        source.color = Color::WHITE;
        const double determinant = state_.transform.determinant();
        const Matrix toLocal = determinant == 0 || !std::isfinite(determinant) ? Matrix() : state_.transform.createInverse();

        if (const auto* linear = paint.asLinearGradient())
        {
            constexpr int texels = 260; // 256 for the gradient and two on each side to bleed into
            const bool cyclic = linear->getCycleMethod() != CycleMethod::NO_CYCLE;
            const auto key = Hash().add(1).add(static_cast<int>(linear->getCycleMethod())).add(linear->getStops()).value();
            const TextureRegion ramp = cache.cached(key, [&] {
                std::vector<Pixel> row;
                for (int i = 0; i < (cyclic ? 256 : texels); ++i)
                    row.push_back(premultiply(colorAt(linear->getStops(), cyclic ? (i + 0.5) / 256 : (i - 2) / 255.0), 1));
                TextureRegion region;
                if (cyclic)
                {
                    region.texture = std::make_shared<TextureSource>(256, 1, row, true,
                                                                     linear->getCycleMethod() == CycleMethod::REPEAT ? TextureWrap::Repeat : TextureWrap::Mirror);
                    region.u1 = region.v1 = 1;
                    region.width = 256;
                    return region;
                }
                std::vector<Pixel> rows;
                for (int i = 0; i < 3; ++i)
                    rows.insert(rows.end(), row.begin(), row.end());
                return cache.store(texels, 3, rows);
            });
            const double dx = linear->getEndX() - linear->getStartX(), dy = linear->getEndY() - linear->getStartY(), square = dx * dx + dy * dy;
            // The row whose x is the gradient parameter t.
            const Matrix parameter = square == 0 ? Matrix(0, 0, 1, 0, 0, 0)
                                                 : Matrix(dx / square, dy / square, -(linear->getStartX() * dx + linear->getStartY() * dy) / square, 0, 0, 0);
            const double texel = (ramp.u1 - ramp.u0) / ramp.width, v = (ramp.v0 + ramp.v1) / 2;
            const Matrix toRamp = cyclic ? Matrix(1, 0, 0, 0, 0, 0.5) : Matrix(255 * texel, 0, ramp.u0 + 2.5 * texel, 0, 0, v);
            source.texture = ramp.texture;
            source.toTexture = toRamp * parameter * unitSpace(linear->isProportional(), paintBounds) * toLocal;
            source.clampU = !cyclic;
            source.minU = static_cast<float>(ramp.u0 + 2.5 * texel);
            source.maxU = static_cast<float>(ramp.u0 + 257.5 * texel);
            return source;
        }
        if (const auto* radial = paint.asRadialGradient())
        {
            // The texture spans the circle, or, when the gradient repeats, as many rings as reach the farthest corner of what is
            // painted: beyond the texture the rings would be wrong (tools/javafx-probes/RadialRepeatLab, rings 7 radii out).
            const bool cyclic = radial->getCycleMethod() != CycleMethod::NO_CYCLE;
            double reach = 1.02;
            if (cyclic)
            {
                const Matrix toGradient = unitSpace(radial->isProportional(), paintBounds);
                const double radius = std::max(radial->getRadius(), 1e-9);
                double farthest = 4;
                for (const Point2D corner : {Point2D(paintBounds.getMinX(), paintBounds.getMinY()), Point2D(paintBounds.getMaxX(), paintBounds.getMinY()),
                                             Point2D(paintBounds.getMinX(), paintBounds.getMaxY()), Point2D(paintBounds.getMaxX(), paintBounds.getMaxY())})
                {
                    const Point2D p = toGradient.transform(corner);
                    farthest = std::max(farthest, std::hypot(p.getX() - radial->getCenterX(), p.getY() - radial->getCenterY()) / radius * 1.05);
                }
                reach = std::min(std::ceil(farthest), 256.0); // whole rings, so that few textures are made
            }
            const int size = cyclic ? std::clamp(static_cast<int>(reach) * 128, 512, 2048) : 128;
            const auto key = Hash().add(2).add(static_cast<int>(radial->getCycleMethod())).add(radial->getFocusAngle()).add(radial->getFocusDistance()).add(radial->getStops()).add(reach).value();
            source.texture = cache.cached(key, [&] {
                std::vector<Pixel> pixels;
                pixels.reserve(static_cast<std::size_t>(size) * static_cast<std::size_t>(size));
                const scene::paint::RadialGradient unit(radial->getFocusAngle(), radial->getFocusDistance(), 0, 0, 1, false, radial->getCycleMethod(), radial->getStops());
                for (int y = 0; y < size; ++y)
                    for (int x = 0; x < size; ++x)
                    {
                        const double t = parameterAt(unit, {((x + 0.5) / size * 2 - 1) * reach, ((y + 0.5) / size * 2 - 1) * reach});
                        pixels.push_back(premultiply(colorAt(unit.getStops(), cycled(t, unit.getCycleMethod())), 1));
                    }
                TextureRegion region;
                region.texture = std::make_shared<TextureSource>(size, size, std::move(pixels));
                return region;
            }).texture;
            const double r = std::max(radial->getRadius(), 1e-9) * reach * 2;
            source.toTexture = Matrix(1 / r, 0, 0.5 - radial->getCenterX() / r, 0, 1 / r, 0.5 - radial->getCenterY() / r) *
                               unitSpace(radial->isProportional(), paintBounds) * toLocal;
            return source;
        }
        if (const auto* pattern = paint.asImagePattern(); pattern && pattern->getImage() && pattern->getImage()->texture())
        {
            const auto& image = *pattern->getImage();
            Bounds tile(pattern->getX(), pattern->getY(), pattern->getWidth(), pattern->getHeight());
            if (tile.getWidth() <= 0 || tile.getHeight() <= 0)
                tile = {paintBounds.getMinX() + tile.getMinX(), paintBounds.getMinY() + tile.getMinY(), image.getWidth(), image.getHeight()};
            else if (pattern->isProportional())
                tile = {paintBounds.getMinX() + tile.getMinX() * paintBounds.getWidth(), paintBounds.getMinY() + tile.getMinY() * paintBounds.getHeight(),
                        tile.getWidth() * paintBounds.getWidth(), tile.getHeight() * paintBounds.getHeight()};
            source.texture = image.texture();
            source.toTexture = unitSpace(true, tile) * toLocal;
            source.tiled = true;
            return source;
        }
        const TextureRegion white = cache.white();
        source.texture = white.texture;
        source.toTexture = {0, 0, white.u0, 0, 0, white.v0};
        source.color = paint.asColor() != nullptr ? *paint.asColor() : Color::TRANSPARENT;
        return source;
    }

    Vertex Painter::vertex(const Source& source, const Corner& corner) const
    {
        const Point2D uv = source.toTexture.transform(corner.position);
        return {static_cast<float>(corner.position.getX()), static_cast<float>(corner.position.getY()), static_cast<float>(uv.getX()),
                static_cast<float>(uv.getY()), premultiply(source.color, corner.coverage * state_.opacity)};
    }

    void Painter::emit(const TexturePtr& texture, const Vertex* polygon, std::size_t count)
    {
        double x0 = polygon[0].x, x1 = x0, y0 = polygon[0].y, y1 = y0;
        for (std::size_t i = 1; i < count; ++i)
        {
            x0 = std::min<double>(x0, polygon[i].x);
            x1 = std::max<double>(x1, polygon[i].x);
            y0 = std::min<double>(y0, polygon[i].y);
            y1 = std::max<double>(y1, polygon[i].y);
        }
        const Bounds& clip = state_.clipBounds;
        if (clip.isEmpty() || x1 <= clip.getMinX() || y1 <= clip.getMinY() || x0 >= clip.getMaxX() || y0 >= clip.getMaxY())
            return;
        const bool inside = x0 >= clip.getMinX() && y0 >= clip.getMinY() && x1 <= clip.getMaxX() && y1 <= clip.getMaxY();
        if (inside && state_.clipPolygon.empty())
        {
            target_.addPolygon(texture, polygon, count, state_.mode);
            return;
        }
        std::vector<Vertex> work(polygon, polygon + count);
        if (!inside)
        {
            clipHalfPlane(work, clipped_, [&](const Vertex& v) { return v.x - clip.getMinX(); });
            clipHalfPlane(work, clipped_, [&](const Vertex& v) { return clip.getMaxX() - v.x; });
            clipHalfPlane(work, clipped_, [&](const Vertex& v) { return v.y - clip.getMinY(); });
            clipHalfPlane(work, clipped_, [&](const Vertex& v) { return clip.getMaxY() - v.y; });
        }
        const auto& edges = state_.clipPolygon;
        for (std::size_t i = 0; i < edges.size() && work.size() >= 3; ++i)
        {
            const Point2D a = edges[i], e = edges[(i + 1) % edges.size()] - a;
            clipHalfPlane(work, clipped_, [&](const Vertex& v) { return e.getX() * (v.y - a.getY()) - e.getY() * (v.x - a.getX()); });
        }
        target_.addPolygon(texture, work.data(), work.size(), state_.mode);
    }

    void Painter::emitTiles(const Source& source, const std::vector<Vertex>& polygon)
    {
        const auto [minU, maxU] = std::ranges::minmax(polygon, {}, &Vertex::u);
        const auto [minV, maxV] = std::ranges::minmax(polygon, {}, &Vertex::v);
        const int u0 = static_cast<int>(std::floor(minU.u + 1e-4)), u1 = static_cast<int>(std::ceil(maxU.u - 1e-4));
        const int v0 = static_cast<int>(std::floor(minV.v + 1e-4)), v1 = static_cast<int>(std::ceil(maxV.v - 1e-4));
        if (static_cast<double>(u1 - u0) * (v1 - v0) > 20000) // a pattern finer than anyone can see
            return;
        for (int tv = v0; tv < v1; ++tv)
            for (int tu = u0; tu < u1; ++tu)
            {
                std::vector<Vertex> tile = polygon;
                clipHalfPlane(tile, clipped_, [tu](const Vertex& v) { return static_cast<double>(v.u) - tu; });
                clipHalfPlane(tile, clipped_, [tu](const Vertex& v) { return tu + 1.0 - v.u; });
                clipHalfPlane(tile, clipped_, [tv](const Vertex& v) { return static_cast<double>(v.v) - tv; });
                clipHalfPlane(tile, clipped_, [tv](const Vertex& v) { return tv + 1.0 - v.v; });
                for (auto& v : tile)
                {
                    v.u -= static_cast<float>(tu);
                    v.v -= static_cast<float>(tv);
                }
                if (tile.size() >= 3)
                    emit(source.texture, tile.data(), tile.size());
            }
    }

    void Painter::emit(const Source& source, const Corner* corners, std::size_t count)
    {
        scratch_.clear();
        for (std::size_t i = 0; i < count; ++i)
            scratch_.push_back(vertex(source, corners[i]));
        if (source.tiled)
            return emitTiles(source, scratch_);
        if (source.clampU)
        {
            const float slack = (source.maxU - source.minU) / 150;
            const auto below = [&](const Vertex& v) { return v.u < source.minU - slack; };
            const auto above = [&](const Vertex& v) { return v.u > source.maxU + slack; };
            if (std::ranges::any_of(scratch_, below) || std::ranges::any_of(scratch_, above))
            {
                // Outside the ramp the color is constant: cut the polygon where that begins.
                const std::vector<Vertex> whole = scratch_;
                for (int part = 0; part < 3; ++part)
                {
                    std::vector<Vertex> piece = whole;
                    if (part > 0)
                        clipHalfPlane(piece, clipped_, [&](const Vertex& v) { return static_cast<double>(v.u) - (part == 1 ? source.minU : source.maxU); });
                    if (part < 2)
                        clipHalfPlane(piece, clipped_, [&](const Vertex& v) { return (part == 1 ? static_cast<double>(source.maxU) : source.minU) - v.u; });
                    for (auto& v : piece)
                        v.u = std::clamp(v.u, source.minU, source.maxU);
                    if (piece.size() >= 3)
                        emit(source.texture, piece.data(), piece.size());
                }
                return;
            }
        }
        const std::vector<Vertex> polygon = scratch_;
        emit(source.texture, polygon.data(), polygon.size());
    }

    void Painter::fillDeviceRect(const Bounds& d, const Source& source)
    {
        struct Span
        {
            double from, to, coverage;
        };
        // Splits a side into its partially covered first and last pixel and the whole pixels between.
        const auto spans = [](double a, double b, Span* out) {
            constexpr double snap = 1.0 / 512;
            if (std::abs(a - std::round(a)) < snap)
                a = std::round(a);
            if (std::abs(b - std::round(b)) < snap)
                b = std::round(b);
            std::size_t n = 0;
            const double first = std::floor(a), last = std::ceil(b);
            if (last - first <= 1)
            {
                if (b > a)
                    out[n++] = {first, first + 1, b - a};
                return n;
            }
            const double innerFrom = std::ceil(a), innerTo = std::floor(b);
            if (innerFrom > a)
                out[n++] = {first, innerFrom, innerFrom - a};
            if (innerTo > innerFrom)
                out[n++] = {innerFrom, innerTo, 1.0};
            if (b > innerTo)
                out[n++] = {innerTo, last, b - innerTo};
            return n;
        };
        Span columns[3], rows[3];
        const std::size_t nx = spans(d.getMinX(), d.getMaxX(), columns), ny = spans(d.getMinY(), d.getMaxY(), rows);
        for (std::size_t r = 0; r < ny; ++r)
            for (std::size_t c = 0; c < nx; ++c)
            {
                const auto [x0, x1, cx] = columns[c];
                const auto [y0, y1, cy] = rows[r];
                const Corner quad[] = {{{x0, y0}, cx * cy}, {{x1, y0}, cx * cy}, {{x1, y1}, cx * cy}, {{x0, y1}, cx * cy}};
                emit(source, quad, 4);
            }
    }

    void Painter::fillConvex(const std::vector<Point2D>& polygon, const Source& source)
    {
        std::vector<Point2D> points;
        for (const auto& p : polygon)
            if (points.empty() || points.back().distance(p) > 1e-3)
                points.push_back(p);
        while (points.size() > 1 && points.back().distance(points.front()) <= 1e-3)
            points.pop_back();
        const std::size_t n = points.size();
        if (n < 3)
            return;
        const double area = signedArea(points);
        if (area < 0)
            std::ranges::reverse(points);
        double perimeter = 0;
        std::vector<Point2D> normals(n);
        for (std::size_t i = 0; i < n; ++i)
        {
            const Point2D e = points[(i + 1) % n] - points[i];
            perimeter += e.magnitude();
            const Point2D unit = e.normalize();
            normals[i] = {unit.getY(), -unit.getX()}; // outwards
        }
        const double thickness = 2 * std::abs(area) / perimeter;
        const double inset = std::min(0.5, thickness / 2), full = peakCoverage(thickness);
        std::vector<Corner> inner(n), outer(n);
        for (std::size_t i = 0; i < n; ++i)
        {
            const Point2D a = normals[(i + n - 1) % n], b = normals[i], sum = a + b;
            const double square = sum.dotProduct(sum);
            const Point2D miter = square < 0.25 ? b : sum * (2 / square); // very sharp corners are cut off
            inner[i] = {points[i] - miter * inset, full};
            outer[i] = {points[i] + miter * 0.5, 0.0};
        }
        emit(source, inner.data(), n);
        for (std::size_t i = 0; i < n; ++i)
        {
            const std::size_t j = (i + 1) % n;
            const Corner quad[] = {outer[i], outer[j], inner[j], inner[i]};
            emit(source, quad, 4);
        }
    }

    void Painter::fillRect(const Bounds& rect, const Paint& paint, const Bounds& paintBounds)
    {
        if (rect.isEmpty() || rect.getWidth() == 0 || rect.getHeight() == 0 || !paint.isVisible() || isHidden(rect))
            return;
        const Source source = sourceFor(paint, paintBounds);
        const auto& m = state_.transform;
        if (m.isAxisAligned())
            return fillDeviceRect(onDevice(m, rect), source);
        fillConvex({m.transform({rect.getMinX(), rect.getMinY()}), m.transform({rect.getMaxX(), rect.getMinY()}), m.transform({rect.getMaxX(), rect.getMaxY()}),
                    m.transform({rect.getMinX(), rect.getMaxY()})},
                   source);
    }

    namespace
    {
        /// A rounded rectangle as a closed line whose point count depends only on @p steps.
        std::vector<Point2D> roundRectLoop(const Bounds& b, const Corners& corners, const std::array<int, 4>& steps)
        {
            std::vector<Point2D> points;
            const double centersX[] = {b.getMinX() + corners.rx[0], b.getMaxX() - corners.rx[1], b.getMaxX() - corners.rx[2], b.getMinX() + corners.rx[3]};
            const double centersY[] = {b.getMinY() + corners.ry[0], b.getMinY() + corners.ry[1], b.getMaxY() - corners.ry[2], b.getMaxY() - corners.ry[3]};
            for (std::size_t c = 0; c < 4; ++c)
                for (int i = 0; i <= steps[c]; ++i)
                {
                    const double angle = (180.0 + 90.0 * static_cast<double>(c) + (steps[c] == 0 ? 45.0 : 90.0 * i / steps[c])) * std::numbers::pi / 180;
                    points.emplace_back(centersX[c] + corners.rx[c] * std::cos(angle), centersY[c] + corners.ry[c] * std::sin(angle));
                }
            return points;
        }

        std::array<int, 4> cornerSteps(const Corners& corners, double scale)
        {
            std::array<int, 4> steps{};
            for (std::size_t i = 0; i < 4; ++i)
                if (const double r = std::max(corners.rx[i], corners.ry[i]) * scale; r > 0 && corners.rx[i] > 0 && corners.ry[i] > 0)
                    steps[i] = std::clamp(static_cast<int>(std::ceil(std::numbers::pi / 2 / std::acos(1 - std::min(0.5, 0.08 / std::max(r, 0.5))) / 2)) + 1, 2, 32);
            return steps;
        }

        Bounds grow(const Bounds& b, double by) { return b.expanded(by); }
    }

    void Painter::fillRoundRect(const Bounds& rect, const Corners& requested, const Paint& paint)
    {
        if (requested.isSquare())
            return fillRect(rect, paint);
        if (rect.isEmpty() || rect.getWidth() == 0 || rect.getHeight() == 0 || !paint.isVisible() || isHidden(rect))
            return;
        const Corners corners = requested.fitted(rect.getWidth(), rect.getHeight());
        const double scale = deviceScale();
        if (scale <= 0)
            return;
        const Source source = sourceFor(paint, rect);
        const double thickness = std::min(rect.getWidth(), rect.getHeight()) * scale;
        const double soft = 0.5 / scale, inset = std::min(soft, thickness / 2 / scale), full = peakCoverage(thickness);
        const auto steps = cornerSteps(corners, scale);
        const auto outer = roundRectLoop(grow(rect, soft), corners.grown(soft, soft, soft, soft), steps);
        const auto inner = roundRectLoop(grow(rect, -inset), corners.grown(-inset, -inset, -inset, -inset), steps);
        std::vector<Corner> body;
        for (const auto& p : inner)
            body.push_back({state_.transform.transform(p), full});
        emit(source, body.data(), body.size());
        for (std::size_t i = 0, n = body.size(); i < n; ++i)
        {
            const std::size_t j = (i + 1) % n;
            const Corner quad[] = {{state_.transform.transform(outer[i]), 0}, {state_.transform.transform(outer[j]), 0}, body[j], body[i]};
            emit(source, quad, 4);
        }
    }

    void Painter::fillFrame(const Bounds& outer, const Corners& requested, const geometry::Insets& widths, const Paint& paint)
    {
        if (outer.isEmpty() || !paint.isVisible() || isHidden(outer))
            return;
        const double top = widths.getTop(), right = widths.getRight(), bottom = widths.getBottom(), left = widths.getLeft();
        if (top + bottom >= outer.getHeight() || left + right >= outer.getWidth())
            return fillRoundRect(outer, requested, paint);
        const Bounds inner = Bounds::ofCorners(outer.getMinX() + left, outer.getMinY() + top, outer.getMaxX() - right, outer.getMaxY() - bottom);
        if (requested.isSquare())
        {
            const auto side = [&](double x0, double y0, double x1, double y1) {
                if (x1 > x0 && y1 > y0)
                    fillRect(Bounds::ofCorners(x0, y0, x1, y1), paint, outer);
            };
            side(outer.getMinX(), outer.getMinY(), outer.getMaxX(), inner.getMinY());
            side(outer.getMinX(), inner.getMaxY(), outer.getMaxX(), outer.getMaxY());
            side(outer.getMinX(), inner.getMinY(), inner.getMinX(), inner.getMaxY());
            side(inner.getMaxX(), inner.getMinY(), outer.getMaxX(), inner.getMaxY());
            return;
        }
        const double scale = deviceScale();
        if (scale <= 0)
            return;
        const Corners corners = requested.fitted(outer.getWidth(), outer.getHeight());
        const Source source = sourceFor(paint, outer);
        const double soft = 0.5 / scale;
        const auto steps = cornerSteps(corners, scale);
        const Corners innerCorners = corners.grown(-top, -right, -bottom, -left);
        // Four loops from outside to inside: transparent, solid, solid, transparent.
        const auto loop0 = roundRectLoop(grow(outer, soft), corners.grown(soft, soft, soft, soft), steps);
        const auto loop1 = roundRectLoop(grow(outer, -soft), corners.grown(-soft, -soft, -soft, -soft), steps);
        const auto loop2 = roundRectLoop(grow(inner, soft), innerCorners.grown(soft, soft, soft, soft), steps);
        const auto loop3 = roundRectLoop(grow(inner, -soft), innerCorners.grown(-soft, -soft, -soft, -soft), steps);
        const auto edge0 = roundRectLoop(outer, corners, steps), edge3 = roundRectLoop(inner, innerCorners, steps);
        const std::size_t n = loop0.size();
        std::vector<std::array<Corner, 4>> rings(n);
        for (std::size_t i = 0; i < n; ++i)
        {
            const double thickness = edge0[i].distance(edge3[i]) * scale;
            Point2D a = loop1[i], b = loop2[i];
            double coverage = 1;
            if (thickness < 1) // the two solid loops would cross: meet in the middle, fainter
            {
                a = b = edge0[i].midpoint(edge3[i]);
                coverage = peakCoverage(thickness);
            }
            rings[i] = {Corner{state_.transform.transform(loop0[i]), 0}, Corner{state_.transform.transform(a), coverage}, Corner{state_.transform.transform(b), coverage},
                        Corner{state_.transform.transform(loop3[i]), 0}};
        }
        for (std::size_t i = 0; i < n; ++i)
            for (std::size_t k = 0; k < 3; ++k)
            {
                const auto& p = rings[i];
                const auto& q = rings[(i + 1) % n];
                if (k == 1 && p[1].position == p[2].position && q[1].position == q[2].position)
                    continue;
                const Corner quad[] = {p[k], q[k], q[k + 1], p[k + 1]};
                emit(source, quad, 4);
            }
    }

    void Painter::fill(const Path2D& path, const Paint& paint, FillRule rule, const Bounds* paintBounds)
    {
        if (path.empty() || !paint.isVisible())
            return;
        const Bounds bounds = path.bounds();
        if (bounds.isEmpty() || isHidden(bounds))
            return;
        auto lines = path.flatten(state_.transform);
        std::erase_if(lines, [](const auto& line) { return line.points.size() < 3; });
        if (lines.empty())
            return;
        const Bounds& reference = paintBounds != nullptr ? *paintBounds : bounds;
        if (lines.size() == 1 && isConvex(lines.front().points))
            return fillConvex(lines.front().points, sourceFor(paint, reference));
        drawMask(lines, rule, nullptr, 1, paint, reference);
    }

    void Painter::stroke(const Path2D& path, const StrokeStyle& style, const Paint& paint, const Bounds& shapeBounds)
    {
        if (path.empty() || !paint.isVisible() || style.width <= 0)
            return;
        const double reach = style.width * (style.join == scene::shape::StrokeLineJoin::MITER ? std::max(1.0, style.miterLimit) : 1.0);
        if (isHidden(path.bounds().expanded(reach)))
            return;
        const auto lines = path.flatten(state_.transform);
        // Straight lines are the common case and exact as polygons.
        if (lines.size() == 1 && lines.front().points.size() == 2 && !lines.front().closed && style.type == StrokeType::CENTERED &&
            style.cap != scene::shape::StrokeLineCap::ROUND)
        {
            const double scale = deviceScale(), half = style.width * scale / 2;
            const Source source = sourceFor(paint, shapeBounds);
            std::vector<double> dashes = style.dashes;
            for (double& dash : dashes)
                dash *= scale;
            for (const auto& line : applyDashes(lines, dashes, style.dashOffset * scale))
            {
                Point2D a = line.points[0], b = line.points[1];
                const Point2D along = (b - a).normalize() * half, across(-along.getY(), along.getX());
                if (style.cap == scene::shape::StrokeLineCap::SQUARE)
                {
                    a = a - along;
                    b = b + along;
                }
                if (across.getX() != 0 && across.getY() != 0)
                {
                    fillConvex({a + across, b + across, b - across, a - across}, source);
                    continue;
                }
                const double w = std::abs(across.getX()), h = std::abs(across.getY());
                fillDeviceRect(Bounds::ofCorners(std::min(a.getX(), b.getX()) - w, std::min(a.getY(), b.getY()) - h, std::max(a.getX(), b.getX()) + w,
                                                 std::max(a.getY(), b.getY()) + h),
                               source);
            }
            return;
        }
        drawMask(lines, FillRule::NON_ZERO, &style, deviceScale(), paint, shapeBounds);
    }

    void Painter::drawMask(const std::vector<Path2D::Polyline>& lines, FillRule rule, const StrokeStyle* stroke, double strokeScale, const Paint& paint,
                           const Bounds& paintBounds)
    {
        Bounds box;
        for (const auto& line : lines)
            for (const auto& p : line.points)
                box = box.united({p.getX(), p.getY(), 0, 0});
        if (stroke != nullptr)
            box = box.expanded(stroke->width * strokeScale * (stroke->join == scene::shape::StrokeLineJoin::MITER ? std::max(1.0, std::min(stroke->miterLimit, 4.0)) : 1.0) + 1);
        // Only the visible part is rasterized; the margin lets a mask survive small movements.
        const Bounds visible = box.intersected(state_.clipBounds.expanded(64));
        if (visible.isEmpty())
            return;
        const int left = static_cast<int>(std::floor(visible.getMinX())), top = static_cast<int>(std::floor(visible.getMinY()));
        const int width = static_cast<int>(std::ceil(visible.getMaxX())) - left, height = static_cast<int>(std::ceil(visible.getMaxY())) - top;
        if (width <= 0 || height <= 0)
            return;

        const bool plain = paint.asColor() != nullptr;
        Hash hash;
        hash.add(3).add(width).add(height).add(static_cast<int>(rule));
        for (const auto& line : lines)
        {
            hash.add(line.closed ? 1 : 0).add(static_cast<int>(line.points.size()));
            for (const auto& p : line.points)
                hash.add(static_cast<int>(std::lround((p.getX() - left) * 64))).add(static_cast<int>(std::lround((p.getY() - top) * 64)));
        }
        if (stroke != nullptr)
        {
            hash.add(stroke->width * strokeScale).add(static_cast<int>(stroke->type)).add(static_cast<int>(stroke->cap)).add(static_cast<int>(stroke->join));
            hash.add(stroke->miterLimit).add(stroke->dashOffset * strokeScale);
            for (const double dash : stroke->dashes)
                hash.add(dash * strokeScale);
        }
        const auto* linear = paint.asLinearGradient();
        const auto* radial = paint.asRadialGradient();
        const auto* pattern = paint.asImagePattern();
        const Matrix toUnits = plain ? Matrix() : unitSpace(linear ? linear->isProportional() : radial != nullptr && radial->isProportional(), paintBounds) * state_.transform.createInverse();
        if (!plain)
        {
            hash.add(toUnits.getMxx()).add(toUnits.getMxy()).add(toUnits.getTx() + left * toUnits.getMxx() + top * toUnits.getMxy());
            hash.add(toUnits.getMyx()).add(toUnits.getMyy()).add(toUnits.getTy() + left * toUnits.getMyx() + top * toUnits.getMyy());
            if (linear)
                hash.add(linear->getStartX()).add(linear->getStartY()).add(linear->getEndX()).add(linear->getEndY()).add(static_cast<int>(linear->getCycleMethod())).add(linear->getStops());
            if (radial)
                hash.add(radial->getCenterX()).add(radial->getCenterY()).add(radial->getRadius()).add(radial->getFocusAngle()).add(radial->getFocusDistance()).add(static_cast<int>(radial->getCycleMethod())).add(radial->getStops());
            if (pattern)
                hash.add(std::bit_cast<std::uint64_t>(static_cast<double>(reinterpret_cast<std::uintptr_t>(pattern->getImage().get()))));
        }

        const TextureRegion region = RenderCache::instance().cached(hash.value(), [&] {
            std::vector<std::uint8_t> coverage;
            if (stroke == nullptr)
                coverage = rasterizeFill(lines, rule, left, top, width, height);
            else if (stroke->type == StrokeType::CENTERED)
                coverage = rasterizeStroke(lines, *stroke, strokeScale, left, top, width, height);
            else
            {
                // Twice as wide, then only the half inside or outside of the shape.
                coverage = rasterizeStroke(lines, *stroke, strokeScale * 2, left, top, width, height);
                const auto inside = rasterizeFill(lines, rule, left, top, width, height);
                for (std::size_t i = 0; i < coverage.size(); ++i)
                    coverage[i] = static_cast<std::uint8_t>(coverage[i] * (stroke->type == StrokeType::INSIDE ? inside[i] : 255 - inside[i]) / 255);
            }
            std::vector<Pixel> pixels(coverage.size());
            const Source source = pattern ? sourceFor(paint, paintBounds) : Source();
            for (int y = 0; y < height; ++y)
                for (int x = 0; x < width; ++x)
                {
                    const std::size_t i = static_cast<std::size_t>(y) * static_cast<std::size_t>(width) + static_cast<std::size_t>(x);
                    const std::uint32_t c = coverage[i];
                    if (c == 0)
                        continue;
                    const Point2D device(left + x + 0.5, top + y + 0.5);
                    if (plain)
                        pixels[i] = packPixel(c, c, c, c);
                    else if (linear)
                        pixels[i] = premultiply(colorAt(linear->getStops(), cycled(parameterAt(*linear, toUnits.transform(device)), linear->getCycleMethod())), c / 255.0);
                    else if (radial)
                        pixels[i] = premultiply(colorAt(radial->getStops(), cycled(parameterAt(*radial, toUnits.transform(device)), radial->getCycleMethod())), c / 255.0);
                    else if (source.tiled)
                    {
                        const Point2D uv = source.toTexture.transform(device);
                        const int tx = std::min(source.texture->width() - 1, static_cast<int>((uv.getX() - std::floor(uv.getX())) * source.texture->width()));
                        const int ty = std::min(source.texture->height() - 1, static_cast<int>((uv.getY() - std::floor(uv.getY())) * source.texture->height()));
                        const Pixel p = source.texture->pixels()[static_cast<std::size_t>(ty) * static_cast<std::size_t>(source.texture->width()) + static_cast<std::size_t>(tx)];
                        const auto scaled = [&](unsigned shift) { return ((p >> shift) & 255) * c / 255; };
                        pixels[i] = packPixel(scaled(0), scaled(8), scaled(16), scaled(24));
                    }
                }
            return RenderCache::instance().store(width, height, pixels);
        });
        if (!region.texture)
            return;
        const Pixel color = premultiply(plain ? *paint.asColor() : Color::WHITE, state_.opacity);
        const auto x0 = static_cast<float>(left), y0 = static_cast<float>(top), x1 = x0 + static_cast<float>(width), y1 = y0 + static_cast<float>(height);
        const Vertex quad[] = {{x0, y0, region.u0, region.v0, color}, {x1, y0, region.u1, region.v0, color}, {x1, y1, region.u1, region.v1, color}, {x0, y1, region.u0, region.v1, color}};
        emit(region.texture, quad, 4);
    }

    namespace
    {
        /// What a list has in space, for the hash of a picture made of it.
        void addSpace(Hash& hash, const DrawList& list)
        {
            for (const auto& v : list.vertices3D)
                hash.add(static_cast<std::uint64_t>(std::bit_cast<std::uint32_t>(v.x)) << 32 | std::bit_cast<std::uint32_t>(v.y)).add(static_cast<std::uint64_t>(std::bit_cast<std::uint32_t>(v.z)))
                    .add(static_cast<std::uint64_t>(std::bit_cast<std::uint32_t>(v.u)) << 32 | std::bit_cast<std::uint32_t>(v.v)).add(static_cast<std::uint64_t>(v.color));
            for (const auto& batch : list.batches)
                hash.add(batch.mode.view).add(static_cast<int>(batch.mode.depthTest)).add(static_cast<int>(batch.mode.lines));
            for (const auto& view : list.views)
            {
                for (const double e : view.toDevice.m)
                    hash.add(e);
                hash.add(view.scissor.getMinX()).add(view.scissor.getMinY()).add(view.scissor.getWidth()).add(view.scissor.getHeight());
            }
        }
    }

    int Painter::addView(const Matrix4& toLocal, const Bounds& area, bool smooth)
    {
        const Matrix& m = state_.transform;
        // The plane of the device: x and y as the painter places them, z and w as they are.
        const Matrix4 toDevice{{m.getMxx(), m.getMxy(), 0, m.getTx(), m.getMyx(), m.getMyy(), 0, m.getTy(), 0, 0, 1, 0, 0, 0, 0, 1}};
        Bounds scissor = onDevice(m, area).intersected(state_.clipBounds);
        if (scissor.isEmpty())
            scissor = Bounds(0, 0, 0, 0);
        target_.views.push_back({toDevice * toLocal, scissor, smooth});
        return static_cast<int>(target_.views.size()) - 1;
    }

    int Painter::addFlatView(double halfDepth)
    {
        const Matrix& m = state_.transform;
        const double scale = halfDepth > 0 ? 1 / (2 * halfDepth) : 0;
        const Matrix4 toDevice{{m.getMxx(), m.getMxy(), m.getMxz(), m.getTx(), m.getMyx(), m.getMyy(), m.getMyz(), m.getTy(), m.getMzx() * scale, m.getMzy() * scale,
                                m.getMzz() * scale, m.getTz() * scale + 0.5, 0, 0, 0, 1}};
        target_.views.push_back({toDevice, state_.clipBounds});
        return static_cast<int>(target_.views.size()) - 1;
    }

    namespace
    {
        Pixel faded(Pixel color, double opacity)
        {
            const auto part = [&](int shift) { return static_cast<std::uint32_t>(std::lround(((color >> shift) & 255) * opacity)); };
            return packPixel(part(0), part(8), part(16), part(24));
        }
    }

    void Painter::drawPolygon3D(const TexturePtr& texture, const Vertex3D* corners, std::size_t count, int view, bool depthTest, bool smooth, BlendMode blend)
    {
        if (!texture || state_.opacity <= 0 || count < 3 || count > 16)
            return;
        std::array<Vertex3D, 16> tinted{};
        std::copy(corners, corners + count, tinted.begin());
        if (state_.opacity < 1)
            for (std::size_t i = 0; i < count; ++i)
                tinted[i].color = faded(tinted[i].color, state_.opacity);
        DrawMode mode;
        mode.blend = blend;
        mode.smooth = smooth;
        mode.view = view;
        mode.depthTest = depthTest;
        target_.addPolygon(texture, tinted.data(), count, mode);
    }

    void Painter::drawMesh(MeshDraw draw, int view, bool depthTest)
    {
        if (state_.opacity <= 0 || !draw.mesh || draw.mesh->triangles.empty())
            return;
        draw.opacity *= static_cast<float>(state_.opacity);
        DrawBatch batch;
        batch.mode.view = view;
        batch.mode.depthTest = depthTest;
        batch.mode.mesh = static_cast<std::int32_t>(target_.meshes.size());
        target_.meshes.push_back(std::move(draw));
        target_.batches.push_back(std::move(batch));
    }

    void Painter::drawLine3D(const TexturePtr& texture, const Vertex3D& from, const Vertex3D& to, int view, bool depthTest)
    {
        if (!texture || state_.opacity <= 0)
            return;
        Vertex3D a = from, b = to;
        if (state_.opacity < 1)
        {
            a.color = faded(a.color, state_.opacity);
            b.color = faded(b.color, state_.opacity);
        }
        DrawMode mode;
        mode.view = view;
        mode.depthTest = depthTest;
        target_.addLine(texture, a, b, mode);
    }

    TexturePtr Painter::paintImage(int width, int height, const Matrix& toImage, const std::function<void(Painter&)>& paint) const
    {
        if (width <= 0 || height <= 0)
            return nullptr;
        DrawList list;
        {
            Painter painter(list, Bounds(0, 0, width, height), outputScale_);
            painter.state_.transform = toImage;
            paint(painter);
        }
        if (list.batches.empty())
            return nullptr;
        Hash hash;
        hash.add(6).add(width).add(height);
        const auto rounded = [](float v) { return static_cast<int>(std::lround(v * 256)); };
        for (const auto& batch : list.batches)
            hash.add(static_cast<std::uint64_t>(std::bit_cast<std::uintptr_t>(batch.texture.get()))).add(batch.texture->appendOnly() ? std::uint64_t(0) : batch.texture->revision()).add(static_cast<int>(batch.indexCount)).add(static_cast<int>(batch.mode.blend)).add(static_cast<int>(batch.mode.smooth));
        for (const auto& v : list.vertices)
            hash.add(rounded(v.x)).add(rounded(v.y)).add(static_cast<std::uint64_t>(std::bit_cast<std::uint32_t>(v.u)) << 32 | std::bit_cast<std::uint32_t>(v.v)).add(static_cast<std::uint64_t>(v.color));
        addSpace(hash, list);
        const TextureRegion region = RenderCache::instance().cached(hash.value(), [&] {
            Raster image(0, 0, width, height);
            drawSoftware(list, image.pixels, width, height);
            TextureRegion result;
            result.width = width;
            result.height = height;
            result.u1 = result.v1 = 1;
            result.texture = std::make_shared<TextureSource>(width, height, std::move(image.pixels));
            return result;
        });
        return region.texture;
    }

    void Painter::drawLayer(const Layer& layer, const std::function<void(Painter&)>& paint)
    {
        const auto& m = state_.transform;
        if (layer.content.isEmpty() || state_.clipBounds.isEmpty() || state_.opacity <= 0 || m.determinant() == 0)
            return;
        // Without an effect the layer has the pixels of the target. An effect works in the directions of
        // the node; if those are not the same, the finished layer is turned.
        const double scale = deviceScale();
        const bool direct = layer.effect == nullptr || (m.getMxy() == 0 && m.getMyx() == 0 && m.getMxx() > 0 && std::abs(m.getMxx() - m.getMyy()) < 1e-9);
        const Matrix toLayer = direct ? m : Matrix::scaling(scale, scale), toTarget = direct ? Matrix() : m * Matrix::scaling(1 / scale, 1 / scale);

        Bounds area = onDevice(toLayer, layer.content).expanded(1);
        const double reach = layer.effect != nullptr ? layer.effect->reach() * scale : 0;
        if (std::isfinite(reach))
            area = area.intersected((direct ? state_.clipBounds : onDevice(toTarget.createInverse(), state_.clipBounds)).expanded(reach + 2));
        constexpr double limit = 4096;
        const int left = static_cast<int>(std::floor(area.getMinX())), top = static_cast<int>(std::floor(area.getMinY()));
        const int width = static_cast<int>(std::ceil(std::min(area.getMaxX(), left + limit))) - left, height = static_cast<int>(std::ceil(std::min(area.getMaxY(), top + limit))) - top;
        if (area.isEmpty() || width <= 0 || height <= 0)
            return;

        // Relative to the layer, so that a layer that only moves stays the same.
        Hash hash;
        hash.add(5).add(width).add(height).add(layer.effectStamp);
        const auto record = [&](DrawList& list, const std::function<void(Painter&)>& content) {
            {
                Painter painter(list, Bounds(0, 0, width, height), outputScale_);
                painter.state_.transform = Matrix::translation(-left, -top) * toLayer;
                content(painter);
            }
            const auto rounded = [](float v) { return static_cast<int>(std::lround(v * 256)); };
            hash.add(static_cast<int>(list.batches.size()));
            for (const auto& batch : list.batches)
                hash.add(static_cast<std::uint64_t>(std::bit_cast<std::uintptr_t>(batch.texture.get()))).add(batch.texture->appendOnly() ? std::uint64_t(0) : batch.texture->revision()).add(static_cast<int>(batch.indexCount)).add(static_cast<int>(batch.mode.blend)).add(static_cast<int>(batch.mode.smooth));
            for (const auto& v : list.vertices)
                hash.add(rounded(v.x)).add(rounded(v.y)).add(static_cast<std::uint64_t>(std::bit_cast<std::uint32_t>(v.u)) << 32 | std::bit_cast<std::uint32_t>(v.v)).add(static_cast<std::uint64_t>(v.color));
            addSpace(hash, list);
        };
        DrawList content, mask;
        record(content, paint);
        if (layer.mask)
            record(mask, layer.mask);
        if (layer.effect != nullptr) // which may depend on the place within a pixel
            hash.add(scale).add(static_cast<int>(std::lround((toLayer.getTx() - left) * 256))).add(static_cast<int>(std::lround((toLayer.getTy() - top) * 256)))
                .add(layer.content.getMinX()).add(layer.content.getMinY()).add(layer.content.getWidth()).add(layer.content.getHeight());

        const TextureRegion region = RenderCache::instance().cached(hash.value(), [&] {
            Raster image(0, 0, width, height);
            drawSoftware(content, image.pixels, width, height);
            if (layer.effect != nullptr)
                image = layer.effect->apply({Matrix::translation(-left, -top) * toLayer, scale, layer.content}, image);
            if (layer.mask)
            {
                Raster visible(0, 0, width, height);
                drawSoftware(mask, visible.pixels, width, height);
                image = image.cropped(0, 0, width, height);
                for (std::size_t i = 0; i < image.pixels.size(); ++i)
                {
                    const std::uint32_t a = visible.pixels[i] >> 24, p = image.pixels[i];
                    const auto part = [&](int shift) { return (((p >> shift) & 255) * a + 127) / 255; };
                    image.pixels[i] = packPixel(part(0), part(8), part(16), part(24));
                }
            }
            TextureRegion result;
            result.offsetX = image.x;
            result.offsetY = image.y;
            result.width = image.width;
            result.height = image.height;
            result.u1 = result.v1 = 1;
            if (!image.empty())
                result.texture = std::make_shared<TextureSource>(image.width, image.height, std::move(image.pixels));
            return result;
        });
        if (!region.texture)
            return;
        const Pixel color = premultiply(Color::WHITE, state_.opacity);
        const double x0 = left + region.offsetX, y0 = top + region.offsetY, x1 = x0 + region.width, y1 = y0 + region.height;
        const auto corner = [&](double x, double y, float u, float v) {
            const Point2D p = toTarget.transform({x, y});
            return Vertex{static_cast<float>(p.getX()), static_cast<float>(p.getY()), u, v, color};
        };
        const Vertex quad[] = {corner(x0, y0, 0, 0), corner(x1, y0, 1, 0), corner(x1, y1, 1, 1), corner(x0, y1, 0, 1)};
        emit(region.texture, quad, 4);
    }

    void Painter::drawImage(const TexturePtr& texture, const Bounds& source, const Bounds& target, bool smooth)
    {
        if (!texture || target.isEmpty() || isHidden(target))
            return;
        const auto u0 = static_cast<float>(source.getMinX() / texture->width()), u1 = static_cast<float>(source.getMaxX() / texture->width());
        const auto v0 = static_cast<float>(source.getMinY() / texture->height()), v1 = static_cast<float>(source.getMaxY() / texture->height());
        const Pixel color = premultiply(Color::WHITE, state_.opacity);
        const auto corner = [&](double x, double y, float u, float v) {
            const Point2D p = state_.transform.transform({x, y});
            return Vertex{static_cast<float>(p.getX()), static_cast<float>(p.getY()), u, v, color};
        };
        const Vertex quad[] = {corner(target.getMinX(), target.getMinY(), u0, v0), corner(target.getMaxX(), target.getMinY(), u1, v0),
                               corner(target.getMaxX(), target.getMaxY(), u1, v1), corner(target.getMinX(), target.getMaxY(), u0, v1)};
        const bool before = std::exchange(state_.mode.smooth, smooth);
        emit(texture, quad, 4);
        state_.mode.smooth = before;
    }

    void Painter::drawPicture(std::shared_ptr<DevicePicture> picture, const Bounds& target)
    {
        if (!picture || target.isEmpty() || isHidden(target))
            return;
        static const auto placeholder = std::make_shared<TextureSource>(1, 1, std::vector<Pixel>{packPixel(192, 192, 192, 255)});
        const DrawMode before = state_.mode;
        state_.mode.picture = static_cast<std::int32_t>(target_.pictures.size());
        target_.pictures.push_back(std::move(picture));
        drawImage(placeholder, Bounds(0, 0, 1, 1), target);
        state_.mode = before;
    }

    void Painter::drawGlyph(const std::shared_ptr<FontFace>& face, std::uint32_t glyph, double size, double x, double baseline, const Paint& paint, const Bounds& paintBounds)
    {
        const double scale = deviceScale(), pixelSize = size * scale;
        if (pixelSize < 0.5 || !paint.isVisible())
            return;
        const auto* solid = paint.asColor();
        if (solid == nullptr || pixelSize > 160)
        {
            Path2D outline;
            outline.append(face->outline(glyph, size), Matrix::translation(x, baseline));
            return fill(outline, paint, FillRule::NON_ZERO, &paintBounds);
        }
        const Pixel color = premultiply(*solid, state_.opacity);
        const Point2D pen = state_.transform.transform({x, baseline});
        const auto& m = state_.transform;
        if (m.isAxisAligned() && std::abs(m.getMxx() - m.getMyy()) < 1e-6)
        {
            const double quarters = std::floor(pen.getX() * 4 + 0.5);
            const double whole = std::floor(quarters / 4);
            const TextureRegion region = RenderCache::instance().glyph(face, glyph, pixelSize, static_cast<int>(quarters - whole * 4));
            if (!region.texture)
                return;
            const auto x0 = static_cast<float>(whole + region.offsetX), y0 = static_cast<float>(std::round(pen.getY()) + region.offsetY);
            const float x1 = x0 + static_cast<float>(region.width), y1 = y0 + static_cast<float>(region.height);
            const Vertex quad[] = {{x0, y0, region.u0, region.v0, color}, {x1, y0, region.u1, region.v0, color}, {x1, y1, region.u1, region.v1, color}, {x0, y1, region.u0, region.v1, color}};
            return emit(region.texture, quad, 4);
        }
        const TextureRegion region = RenderCache::instance().glyph(face, glyph, pixelSize, 0);
        if (!region.texture)
            return;
        const double x0 = x + region.offsetX / scale, y0 = baseline + region.offsetY / scale, x1 = x0 + region.width / scale, y1 = y0 + region.height / scale;
        const auto corner = [&](double px, double py, float u, float v) {
            const Point2D p = m.transform({px, py});
            return Vertex{static_cast<float>(p.getX()), static_cast<float>(p.getY()), u, v, color};
        };
        const Vertex quad[] = {corner(x0, y0, region.u0, region.v0), corner(x1, y0, region.u1, region.v0), corner(x1, y1, region.u1, region.v1), corner(x0, y1, region.u0, region.v1)};
        emit(region.texture, quad, 4);
    }

    void Painter::drawBoxShadow(const Bounds& rect, double cornerRadius, double radius, const Color& color)
    {
        if (rect.isEmpty() || color.getOpacity() <= 0 || isHidden(rect.expanded(radius)))
            return;
        const double scale = deviceScale();
        const int blur = std::clamp(static_cast<int>(std::ceil(radius * scale)), 0, 120);
        const double corner = std::min({cornerRadius, rect.getWidth() / 2, rect.getHeight() / 2}) * scale;
        // Beyond this distance from a corner the profile of an edge no longer changes.
        const int reach = blur + static_cast<int>(std::ceil(corner)) + 1;
        const int boxW = std::min(static_cast<int>(std::lround(rect.getWidth() * scale)), 2 * reach + 1), boxH = std::min(static_cast<int>(std::lround(rect.getHeight() * scale)), 2 * reach + 1);
        if (boxW <= 0 || boxH <= 0)
            return;
        const int width = boxW + 2 * blur, height = boxH + 2 * blur;
        const TextureRegion region = RenderCache::instance().cached(Hash().add(4).add(boxW).add(boxH).add(blur).add(corner).value(), [&] {
            Path2D path;
            path.addRoundRect(Bounds(blur, blur, boxW, boxH), corner, corner);
            const auto mask = rasterizeFill(path.flatten({}), FillRule::NON_ZERO, 0, 0, width, height);
            std::vector<double> kernel, now(mask.begin(), mask.end()), next(now.size());
            const double sigma = std::max(blur / 3.0, 0.01);
            double sum = 0;
            for (int i = -blur; i <= blur; ++i)
                sum += kernel.emplace_back(std::exp(-i * i / (2 * sigma * sigma)));
            for (const bool horizontal : {true, false})
            {
                for (int y = 0; y < height; ++y)
                    for (int x = 0; x < width; ++x)
                    {
                        double value = 0;
                        for (int i = -blur; i <= blur; ++i)
                        {
                            const int sx = horizontal ? x + i : x, sy = horizontal ? y : y + i;
                            if (sx >= 0 && sy >= 0 && sx < width && sy < height)
                                value += now[static_cast<std::size_t>(sy * width + sx)] * kernel[static_cast<std::size_t>(i + blur)];
                        }
                        next[static_cast<std::size_t>(y * width + x)] = value / sum;
                    }
                now.swap(next);
            }
            std::vector<Pixel> pixels;
            for (const double value : now)
            {
                const auto c = static_cast<std::uint32_t>(std::lround(std::clamp(value, 0.0, 255.0)));
                pixels.push_back(packPixel(c, c, c, c));
            }
            return RenderCache::instance().store(width, height, pixels);
        });
        const double soft = blur / scale;
        const Bounds outer = rect.expanded(soft);
        // Nine patches: corners keep their size, edges and center stretch the middle texel.
        const double cutX = (width / 2) / scale, cutY = (height / 2) / scale;
        const double xs[] = {outer.getMinX(), outer.getMinX() + cutX, outer.getMaxX() - (width - width / 2 - 1) / scale, outer.getMaxX()};
        const double ys[] = {outer.getMinY(), outer.getMinY() + cutY, outer.getMaxY() - (height - height / 2 - 1) / scale, outer.getMaxY()};
        const double du = (region.u1 - region.u0) / width, dv = (region.v1 - region.v0) / height;
        const double us[] = {region.u0, region.u0 + (width / 2 + 0.5) * du, region.u0 + (width / 2 + 0.5) * du, region.u1};
        const double vs[] = {region.v0, region.v0 + (height / 2 + 0.5) * dv, region.v0 + (height / 2 + 0.5) * dv, region.v1};
        const Pixel tint = premultiply(color, state_.opacity);
        for (std::size_t r = 0; r < 3; ++r)
            for (std::size_t c = 0; c < 3; ++c)
            {
                if (xs[c + 1] <= xs[c] || ys[r + 1] <= ys[r])
                    continue;
                const auto point = [&](std::size_t i, std::size_t j) {
                    const Point2D p = state_.transform.transform({xs[i], ys[j]});
                    return Vertex{static_cast<float>(p.getX()), static_cast<float>(p.getY()), static_cast<float>(us[i]), static_cast<float>(vs[j]), tint};
                };
                const Vertex quad[] = {point(c, r), point(c + 1, r), point(c + 1, r + 1), point(c, r + 1)};
                emit(region.texture, quad, 4);
            }
    }
}
