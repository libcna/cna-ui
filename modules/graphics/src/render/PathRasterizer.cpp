// SPDX-License-Identifier: MIT
#include "PathRasterizer.hpp"

#include <algorithm>
#include <cmath>
#include <memory>
#include <numeric>
#include <stdexcept>

#include "../text/FreeTypeLibrary.hpp"
#include FT_OUTLINE_H
#include FT_STROKER_H

namespace cnaui::detail
{
    namespace
    {
        // FreeType counts y upwards; the outline is flipped so that row 0 of the bitmap is the top.
        FT_Vector toFreeType(Point2D p, int left, int top, int height)
        {
            return {static_cast<FT_Pos>(std::lround((p.getX() - left) * 64)), static_cast<FT_Pos>(std::lround((height - (p.getY() - top)) * 64))};
        }

        std::vector<std::uint8_t> render(FT_Outline& outline, int width, int height)
        {
            std::vector<std::uint8_t> coverage(static_cast<std::size_t>(width) * static_cast<std::size_t>(height));
            FT_Bitmap bitmap{};
            bitmap.width = static_cast<unsigned>(width);
            bitmap.rows = static_cast<unsigned>(height);
            bitmap.pitch = width;
            bitmap.buffer = coverage.data();
            bitmap.num_grays = 256;
            bitmap.pixel_mode = FT_PIXEL_MODE_GRAY;
            if (FT_Outline_Get_Bitmap(freeTypeLibrary(), &outline, &bitmap) != 0)
                throw std::runtime_error("CNAUI: a path is too complex to be rasterized");
            return coverage;
        }
    }

    std::vector<std::uint8_t> rasterizeFill(const std::vector<Path2D::Polyline>& lines, scene::shape::FillRule rule, int left, int top, int width, int height)
    {
        std::size_t points = 0;
        for (const auto& line : lines)
            points += line.points.size();
        FT_Outline outline;
        if (points > 32767 || lines.size() > 32767 ||
            FT_Outline_New(freeTypeLibrary(), static_cast<FT_UInt>(points), static_cast<FT_Int>(lines.size()), &outline) != 0)
            throw std::runtime_error("CNAUI: a path is too complex to be rasterized");
        const std::unique_ptr<FT_Outline, void (*)(FT_Outline*)> owner(&outline, [](FT_Outline* o) { FT_Outline_Done(freeTypeLibrary(), o); });
        std::size_t at = 0;
        for (std::size_t i = 0; i < lines.size(); ++i)
        {
            for (const auto& p : lines[i].points)
            {
                outline.points[at] = toFreeType(p, left, top, height);
                outline.tags[at++] = FT_CURVE_TAG_ON;
            }
            outline.contours[i] = static_cast<decltype(+outline.contours[0])>(static_cast<int>(at) - 1);
        }
        outline.flags |= rule == scene::shape::FillRule::EVEN_ODD ? FT_OUTLINE_EVEN_ODD_FILL : 0;
        return render(outline, width, height);
    }

    std::vector<Path2D::Polyline> applyDashes(const std::vector<Path2D::Polyline>& lines, const std::vector<double>& dashes, double offset)
    {
        const double total = std::accumulate(dashes.begin(), dashes.end(), 0.0);
        if (dashes.empty() || !(total > 1e-6) || std::ranges::any_of(dashes, [](double d) { return d < 0; }))
            return lines;
        std::vector<Path2D::Polyline> result;
        for (const auto& line : lines)
        {
            // Find the dash that is active at the start; an odd pattern swaps on and off each round.
            const double period = dashes.size() % 2 != 0 ? 2 * total : total;
            double phase = std::fmod(offset, period);
            if (phase < 0)
                phase += period;
            std::size_t index = 0;
            while (phase >= dashes[index % dashes.size()])
                phase -= dashes[index++ % dashes.size()];
            double left = dashes[index % dashes.size()] - phase;
            const std::size_t count = line.points.size() + (line.closed ? 1 : 0);
            if (index % 2 == 0)
                result.push_back({{line.points.front()}, false});
            for (std::size_t i = 1; i < count; ++i)
            {
                Point2D from = line.points[i - 1];
                const Point2D to = line.points[i % line.points.size()];
                double length = from.distance(to);
                while (length > left)
                {
                    from = from + (to - from) * (left / length);
                    length -= left;
                    if (index % 2 == 0)
                        result.back().points.push_back(from);
                    ++index;
                    left = dashes[index % dashes.size()];
                    if (index % 2 == 0)
                        result.push_back({{from}, false});
                    if (left <= 0 && length <= 0)
                        break;
                }
                left -= length;
                if (index % 2 == 0)
                    result.back().points.push_back(to);
            }
        }
        std::erase_if(result, [](const auto& line) { return line.points.size() < 2; });
        return result;
    }

    namespace
    {
        /// Lets FreeType make the outline. @p scale converts the lengths of @p style to those of the points.
        template <typename Convert, typename Use>
        void withStroke(const std::vector<Path2D::Polyline>& lines, const StrokeStyle& style, double scale, Convert convert, Use use)
        {
            using namespace scene::shape;
            FT_Stroker stroker = nullptr;
            if (FT_Stroker_New(freeTypeLibrary(), &stroker) != 0)
                throw std::runtime_error("CNAUI: out of memory while stroking a path");
            const std::unique_ptr<std::remove_pointer_t<FT_Stroker>, void (*)(FT_Stroker)> strokerOwner(stroker, FT_Stroker_Done);
            const auto cap = style.cap == StrokeLineCap::ROUND ? FT_STROKER_LINECAP_ROUND : style.cap == StrokeLineCap::BUTT ? FT_STROKER_LINECAP_BUTT : FT_STROKER_LINECAP_SQUARE;
            const auto join = style.join == StrokeLineJoin::ROUND ? FT_STROKER_LINEJOIN_ROUND
                              : style.join == StrokeLineJoin::BEVEL ? FT_STROKER_LINEJOIN_BEVEL
                                                                    : FT_STROKER_LINEJOIN_MITER_FIXED;
            FT_Stroker_Set(stroker, std::max<FT_Fixed>(1, std::lround(style.width * scale * 32)), cap, join, std::lround(std::max(1.0, style.miterLimit) * 65536));

            std::vector<double> dashes = style.dashes;
            for (double& dash : dashes)
                dash *= scale;
            for (const auto& line : applyDashes(lines, dashes, style.dashOffset * scale))
            {
                // Without points that are the same: FreeType writes out of bounds when an open line has no length.
                std::vector<FT_Vector> points;
                for (const auto& point : line.points)
                    if (const FT_Vector p = convert(point); points.empty() || p.x != points.back().x || p.y != points.back().y)
                        points.push_back(p);
                if (points.empty() || (points.size() == 1 && cap == FT_STROKER_LINECAP_BUTT))
                    continue;
                const bool dot = points.size() == 1;
                if (dot)
                    points.push_back({points.front().x + 1, points.front().y});
                FT_Stroker_BeginSubPath(stroker, points.data(), dot || !line.closed);
                for (std::size_t i = 1; i < points.size(); ++i)
                    FT_Stroker_LineTo(stroker, &points[i]);
                FT_Stroker_EndSubPath(stroker);
            }
            FT_UInt points = 0, contours = 0;
            FT_Stroker_GetCounts(stroker, &points, &contours);
            FT_Outline outline;
            if (points > 32767 || contours > 32767 || FT_Outline_New(freeTypeLibrary(), points, static_cast<FT_Int>(contours), &outline) != 0)
                throw std::runtime_error("CNAUI: a path is too complex to be stroked");
            const std::unique_ptr<FT_Outline, void (*)(FT_Outline*)> owner(&outline, [](FT_Outline* o) { FT_Outline_Done(freeTypeLibrary(), o); });
            outline.n_points = 0;
            outline.n_contours = 0;
            FT_Stroker_Export(stroker, &outline);
            use(outline);
        }
    }

    std::vector<std::uint8_t> rasterizeStroke(const std::vector<Path2D::Polyline>& lines, const StrokeStyle& style, double scale, int left, int top, int width,
                                              int height)
    {
        std::vector<std::uint8_t> coverage;
        withStroke(lines, style, scale, [&](Point2D p) { return toFreeType(p, left, top, height); }, [&](FT_Outline& outline) { coverage = render(outline, width, height); });
        return coverage;
    }

    std::vector<Path2D::Polyline> strokeOutline(const std::vector<Path2D::Polyline>& lines, const StrokeStyle& style)
    {
        constexpr double scale = 64; // finer than the pixels that FreeType expects
        struct Sink
        {
            Path2D path;
            static Point2D point(const FT_Vector* v) { return {static_cast<double>(v->x) / (64 * scale), static_cast<double>(v->y) / (64 * scale)}; }
        } sink;
        std::vector<Path2D::Polyline> scaled = lines;
        for (auto& line : scaled)
            for (auto& p : line.points)
                p = p * scale;
        withStroke(scaled, style, scale, [](Point2D p) { return FT_Vector{static_cast<FT_Pos>(std::lround(p.getX() * 64)), static_cast<FT_Pos>(std::lround(p.getY() * 64))}; },
                   [&](FT_Outline& outline) {
                       FT_Outline_Funcs calls{};
                       calls.move_to = [](const FT_Vector* to, void* user) {
                           auto& path = static_cast<Sink*>(user)->path;
                           if (!path.empty())
                               path.close();
                           const Point2D p = Sink::point(to);
                           path.moveTo(p.getX(), p.getY());
                           return 0;
                       };
                       calls.line_to = [](const FT_Vector* to, void* user) {
                           const Point2D p = Sink::point(to);
                           static_cast<Sink*>(user)->path.lineTo(p.getX(), p.getY());
                           return 0;
                       };
                       calls.conic_to = [](const FT_Vector* control, const FT_Vector* to, void* user) {
                           const Point2D c = Sink::point(control), p = Sink::point(to);
                           static_cast<Sink*>(user)->path.quadTo(c.getX(), c.getY(), p.getX(), p.getY());
                           return 0;
                       };
                       calls.cubic_to = [](const FT_Vector* control1, const FT_Vector* control2, const FT_Vector* to, void* user) {
                           const Point2D c1 = Sink::point(control1), c2 = Sink::point(control2), p = Sink::point(to);
                           static_cast<Sink*>(user)->path.cubicTo(c1.getX(), c1.getY(), c2.getX(), c2.getY(), p.getX(), p.getY());
                           return 0;
                       };
                       FT_Outline_Decompose(&outline, &calls, &sink);
                   });
        if (!sink.path.empty())
            sink.path.close();
        return sink.path.flatten(Matrix(), 0.02);
    }
}
