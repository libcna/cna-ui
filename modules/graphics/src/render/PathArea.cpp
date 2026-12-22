// SPDX-License-Identifier: MIT
#include "PathArea.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <compare>
#include <cstdint>
#include <map>
#include <numbers>

// All lines of both areas are cut where they meet. Then each piece belongs to the border of the
// result exactly if one of its two sides is inside the result and the other is not.
namespace cnaui::detail
{
    namespace
    {
        constexpr double grid = 65536; ///< steps per unit; points this near are the same

        struct Node
        {
            std::int64_t x = 0, y = 0;
            friend auto operator<=>(const Node&, const Node&) = default;
        };
        struct Segment
        {
            Node a, b;
            int area;
        };
        using Windings = std::array<int, 2>;
        /// A piece from the smaller to the larger node, and how often each area runs along it.
        struct Edge
        {
            Node a, b;
            Windings runs;
        };

        double cross(double ax, double ay, double bx, double by) { return ax * by - ay * bx; }
        double number(std::int64_t value) { return static_cast<double>(value); }

        void add(std::vector<Segment>& segments, const Area& area, int index)
        {
            for (const auto& line : area.lines)
            {
                std::vector<Node> nodes;
                for (const auto& p : line.points)
                    nodes.push_back({std::llround(p.getX() * grid), std::llround(p.getY() * grid)});
                for (std::size_t i = 0; i < nodes.size(); ++i)
                    if (const Node &from = nodes[i], &to = nodes[(i + 1) % nodes.size()]; from != to)
                        segments.push_back({from, to, index});
            }
        }

        /// Whether the node is on the segment, but not at one of its ends.
        bool isBetween(const Segment& s, const Node& p)
        {
            if (p == s.a || p == s.b)
                return false;
            const double dx = number(s.b.x - s.a.x), dy = number(s.b.y - s.a.y), px = number(p.x - s.a.x), py = number(p.y - s.a.y), length = std::hypot(dx, dy);
            const double along = (px * dx + py * dy) / length;
            return along > 0 && along < length && std::abs(cross(dx, dy, px, py)) / length <= 0.75;
        }

        /// Cuts the segments where they meet. Returns whether there was anything to cut.
        bool cut(std::vector<Segment>& segments)
        {
            std::vector<std::vector<Node>> cuts(segments.size());
            std::vector<std::size_t> order(segments.size());
            for (std::size_t i = 0; i < order.size(); ++i)
                order[i] = i;
            const auto left = [&](std::size_t i) { return std::min(segments[i].a.x, segments[i].b.x); };
            const auto right = [&](std::size_t i) { return std::max(segments[i].a.x, segments[i].b.x); };
            std::ranges::sort(order, {}, left);
            for (std::size_t m = 0; m < order.size(); ++m)
                for (std::size_t n = m + 1; n < order.size() && left(order[n]) <= right(order[m]) + 1; ++n)
                {
                    const std::size_t i = order[m], j = order[n];
                    const Segment &s = segments[i], &t = segments[j];
                    if (std::max(s.a.y, s.b.y) + 1 < std::min(t.a.y, t.b.y) || std::max(t.a.y, t.b.y) + 1 < std::min(s.a.y, s.b.y))
                        continue;
                    bool touching = false;
                    for (const Node& p : {t.a, t.b})
                        if (isBetween(s, p))
                            cuts[i].push_back(p), touching = true;
                    for (const Node& p : {s.a, s.b})
                        if (isBetween(t, p))
                            cuts[j].push_back(p), touching = true;
                    if (touching || s.a == t.a || s.a == t.b || s.b == t.a || s.b == t.b)
                        continue;
                    const double dx = number(s.b.x - s.a.x), dy = number(s.b.y - s.a.y), ex = number(t.b.x - t.a.x), ey = number(t.b.y - t.a.y);
                    const double slope = cross(dx, dy, ex, ey);
                    if (slope == 0)
                        continue;
                    const double gx = number(t.a.x - s.a.x), gy = number(t.a.y - s.a.y), u = cross(gx, gy, ex, ey) / slope, v = cross(gx, gy, dx, dy) / slope;
                    if (u <= 0 || u >= 1 || v <= 0 || v >= 1)
                        continue;
                    const Node p{s.a.x + std::llround(u * dx), s.a.y + std::llround(u * dy)};
                    if (p != s.a && p != s.b)
                        cuts[i].push_back(p);
                    if (p != t.a && p != t.b)
                        cuts[j].push_back(p);
                }
            std::vector<Segment> pieces;
            bool any = false;
            for (std::size_t i = 0; i < segments.size(); ++i)
            {
                const Segment s = segments[i];
                auto& points = cuts[i];
                any = any || !points.empty();
                const double dx = number(s.b.x - s.a.x), dy = number(s.b.y - s.a.y);
                std::ranges::sort(points, {}, [&](const Node& p) { return number(p.x - s.a.x) * dx + number(p.y - s.a.y) * dy; });
                points.push_back(s.b);
                Node from = s.a;
                for (const Node& to : points)
                    if (to != from)
                        pieces.push_back({std::exchange(from, to), to, s.area});
            }
            segments = std::move(pieces);
            return any;
        }

        /// Windings on both sides of an edge: at larger x (or y, for flat edges), and at smaller x.
        std::pair<Windings, Windings> sides(const std::vector<Edge>& edges, const Edge& edge)
        {
            const bool steep = std::abs(edge.b.y - edge.a.y) >= std::abs(edge.b.x - edge.a.x);
            const auto along = [&](const Node& p) { return number(steep ? p.x : p.y); };
            const auto across = [&](const Node& p) { return number(steep ? p.y : p.x); };
            const double at = (across(edge.a) + across(edge.b)) / 2, start = (along(edge.a) + along(edge.b)) / 2;
            const auto direction = [&](const Edge& e) { return across(e.a) < across(e.b) ? 1 : -1; };
            Windings far{};
            for (const Edge& other : edges)
            {
                if (&other == &edge || (across(other.a) <= at) == (across(other.b) <= at))
                    continue;
                const double where = along(other.a) + (at - across(other.a)) / (across(other.b) - across(other.a)) * (along(other.b) - along(other.a));
                if (where > start)
                    for (std::size_t i = 0; i < 2; ++i)
                        far[i] += direction(other) * other.runs[i];
            }
            Windings near = far;
            for (std::size_t i = 0; i < 2; ++i)
                near[i] += direction(edge) * edge.runs[i];
            return {far, near};
        }
    }

    Area combine(const Area& a, const Area& b, AreaOperation operation)
    {
        std::vector<Segment> segments;
        add(segments, a, 0);
        add(segments, b, 1);
        for (int round = 0; round < 5 && cut(segments); ++round) // rounding to the grid may make lines meet anew
        {
        }
        std::map<std::pair<Node, Node>, Windings> unique;
        for (const auto& s : segments)
            unique[std::minmax(s.a, s.b)][static_cast<std::size_t>(s.area)] += s.a < s.b ? 1 : -1;
        std::vector<Edge> edges;
        for (const auto& [ends, runs] : unique)
            if (runs != Windings{})
                edges.push_back({ends.first, ends.second, runs});

        const auto inside = [&](const Windings& w) {
            const bool inA = a.evenOdd ? w[0] % 2 != 0 : w[0] != 0, inB = b.evenOdd ? w[1] % 2 != 0 : w[1] != 0;
            switch (operation)
            {
            case AreaOperation::Union: return inA || inB;
            case AreaOperation::Intersection: return inA && inB;
            case AreaOperation::Difference: break;
            }
            return inA && !inB;
        };
        // The border, with the inside always on the same hand.
        std::multimap<Node, Node> border;
        for (const Edge& edge : edges)
        {
            const auto [far, near] = sides(edges, edge);
            if (inside(far) == inside(near))
                continue;
            const bool steep = std::abs(edge.b.y - edge.a.y) >= std::abs(edge.b.x - edge.a.x);
            // Going to larger y, larger x is on the left hand seen with y downwards; going to larger x, larger y is on the right.
            const bool upwards = steep ? edge.a.y < edge.b.y : edge.a.x < edge.b.x;
            const bool farIsLeft = steep == upwards;
            inside(far) == farIsLeft ? border.emplace(edge.a, edge.b) : border.emplace(edge.b, edge.a);
        }

        Area result;
        while (!border.empty())
        {
            const Node start = border.begin()->first;
            Node from = start, at = border.begin()->second;
            border.erase(border.begin());
            std::vector<Node> loop{start};
            while (at != start)
            {
                loop.push_back(at);
                const auto [first, last] = border.equal_range(at);
                if (first == last)
                    break;
                // Where areas touch in a point, stay with the same one.
                auto best = first;
                double smallest = 10;
                const double back = std::atan2(number(from.y - at.y), number(from.x - at.x));
                for (auto it = first; it != last; ++it)
                {
                    double turn = std::atan2(number(it->second.y - at.y), number(it->second.x - at.x)) - back;
                    if (turn <= 1e-12)
                        turn += 2 * std::numbers::pi;
                    if (turn < smallest)
                    {
                        smallest = turn;
                        best = it;
                    }
                }
                from = std::exchange(at, best->second);
                border.erase(best);
            }
            // Drop the points in the middle of straight lines.
            Path2D::Polyline line;
            line.closed = true;
            for (std::size_t i = 0; i < loop.size(); ++i)
            {
                const Node &p = loop[(i + loop.size() - 1) % loop.size()], &q = loop[i], &r = loop[(i + 1) % loop.size()];
                const double ax = number(q.x - p.x), ay = number(q.y - p.y), bx = number(r.x - q.x), by = number(r.y - q.y);
                if (std::abs(cross(ax, ay, bx, by)) > 1.5 * std::max(std::hypot(ax, ay), std::hypot(bx, by)) || ax * bx + ay * by < 0)
                    line.points.emplace_back(number(q.x) / grid, number(q.y) / grid);
            }
            if (line.points.size() >= 3)
                result.lines.push_back(std::move(line));
        }
        return result;
    }
}
