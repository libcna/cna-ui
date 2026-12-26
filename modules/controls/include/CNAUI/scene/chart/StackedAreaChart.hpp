// SPDX-License-Identifier: MIT
#pragma once

#include <algorithm>
#include <cmath>
#include <optional>

#include "CNAUI/scene/chart/AreaChart.hpp"

namespace cnaui::scene::chart
{
    /// An area chart whose series lie on top of each other. Between its points a series is taken as
    /// straight; before its first and after its last point it is zero.
    template <typename X, typename Y>
    class StackedAreaChart : public AreaChart<X, Y>
    {
        using Core = AreaChart<X, Y>;

    public:

        [[nodiscard]] std::string_view getTypeSelector() const override { return "StackedAreaChart"; }
        CNAUI_CHART_CONSTRUCTORS(StackedAreaChart)

    protected:
        [[nodiscard]] std::vector<double> rangeOf(bool ofX) const override
        {
            std::vector<double> result;
            if (!ofX)
                for (const auto& layer : layers(0))
                    for (int i = layer.first; i >= 0 && i <= layer.last; ++i)
                        result.push_back(layer.top[static_cast<std::size_t>(i)].y);
            return result;
        }
        // As in JavaFX 21 (tools/javafx-probes/StackedAreaPathLab): the fill of a series goes along its top, with an edge
        // up from the top of those below at its first point and one down at its last, and back along the top of those
        // below; its line draws only between its own points and moves everywhere else.
        void layoutPlotChildren() override
        {
            const auto all = layers(baseline());
            const auto place = [this](const Point& p) { return std::pair{this->xBase().numericPosition(p.x), this->yBase().numericPosition(p.y)}; };
            const std::vector<Point> none;
            for (std::size_t i = 0; i < all.size(); ++i)
            {
                const auto& layer = all[i];
                const auto& below = i == 0 ? none : all[i - 1].top;
                std::vector<std::shared_ptr<shape::PathElement>> fill, line;
                if (layer.first >= 0)
                {
                    const auto [x0, y0] = place(layer.top.front());
                    fill.push_back(std::make_shared<shape::MoveTo>(x0, y0));
                    line.push_back(std::make_shared<shape::MoveTo>(x0, y0));
                    for (std::size_t k = 0; k < layer.top.size(); ++k)
                    {
                        const auto [x, y] = place(layer.top[k]);
                        fill.push_back(std::make_shared<shape::LineTo>(x, y));
                        if (static_cast<int>(k) > layer.first && static_cast<int>(k) <= layer.last)
                            line.push_back(std::make_shared<shape::LineTo>(x, y));
                        else
                            line.push_back(std::make_shared<shape::MoveTo>(x, y));
                    }
                    for (std::size_t k = below.size(); k-- > 1;)
                    {
                        const auto [x, y] = place(below[k]);
                        fill.push_back(std::make_shared<shape::LineTo>(x, y));
                    }
                    fill.push_back(std::make_shared<shape::ClosePath>());
                }
                const auto& series = this->shown()[i];
                for (const auto& p : this->pointsOf(series))
                    if (const auto& symbol = p.data->getNode())
                    {
                        const auto [x, y] = place({p.x, p.y + under(below, p.x, baseline()).value_or(0)});
                        this->center(*symbol, x, y);
                    }
                const auto* group = dynamic_cast<const Group*>(series.series->getNode().get());
                if (group == nullptr || group->getChildrenUnmodifiable().size() < 2)
                    continue;
                std::static_pointer_cast<shape::Path>(group->getChildrenUnmodifiable().get(0))->getElements().setAll(fill);
                std::static_pointer_cast<shape::Path>(group->getChildrenUnmodifiable().get(1))->getElements().setAll(line);
            }
        }

    private:
        struct Point
        {
            double x, y;
        };
        /// The top of a series with its edges, and where its own first and last points are in it (-1 without points).
        struct Layer
        {
            std::vector<Point> top;
            int first = -1, last = -1;
        };
        /// Where the series stand on: zero, or the bound of the axis nearest to it (StackedAreaPathLab).
        [[nodiscard]] double baseline() const
        {
            const auto* axis = dynamic_cast<const ValueAxis<Y>*>(&this->yBase());
            return axis == nullptr ? 0 : std::clamp(0.0, std::min(axis->getLowerBound(), axis->getUpperBound()), std::max(axis->getLowerBound(), axis->getUpperBound()));
        }
        /// The top of the series below at @p x: of the point farthest from the base where some are at @p x, else straight
        /// between the points beside it; none beyond them, where the edges of a series stand on the base and nothing is
        /// added to its values.
        [[nodiscard]] static std::optional<double> under(const std::vector<Point>& below, double x, double base)
        {
            const Point* left = nullptr;
            const Point* right = nullptr;
            const Point* at = nullptr;
            for (const auto& p : below)
            {
                if (p.x < x)
                    left = &p;
                else if (p.x == x)
                    at = at == nullptr || std::abs(p.y - base) > std::abs(at->y - base) ? &p : at;
                else if (right == nullptr)
                    right = &p;
            }
            if (at != nullptr)
                return at->y;
            if (left == nullptr || right == nullptr)
                return std::nullopt;
            return left->y + (right->y - left->y) * (x - left->x) / (right->x - left->x);
        }
        /// The tops of the series, each on those before it.
        [[nodiscard]] std::vector<Layer> layers(double base) const
        {
            std::vector<Layer> result;
            std::vector<Point> below;
            for (const auto& series : this->shown())
            {
                Layer layer;
                const auto own = this->pointsOf(series, SortingPolicy::X_AXIS);
                if (own.empty())
                {
                    layer.top = below;
                    result.push_back(std::move(layer));
                    continue;
                }
                const double first = own.front().x, last = own.back().x;
                const auto ownAt = [&own](double x) {
                    const auto next = std::ranges::find_if(own, [x](const auto& p) { return p.x >= x; });
                    if (next == own.end())
                        return own.back().y;
                    if (next == own.begin() || next->x == x)
                        return next->y;
                    const auto& a = *std::prev(next);
                    return a.y + (next->y - a.y) * (x - a.x) / (next->x - a.x);
                };
                auto& top = layer.top;
                std::size_t k = 0;
                for (; k < below.size() && below[k].x < first; ++k)
                    top.push_back(below[k]);
                bool atFirst = false;
                for (; k < below.size() && below[k].x == first; ++k, atFirst = true)
                    top.push_back(below[k]);
                if (!atFirst)
                    top.push_back({first, under(below, first, base).value_or(base)});
                layer.first = static_cast<int>(top.size());
                for (std::size_t o = 0; o < own.size();)
                {
                    if (k < below.size() && below[k].x < own[o].x)
                    {
                        // a point below where this series has none: one for its x, on the top there
                        const double x = below[k].x;
                        while (k < below.size() && below[k].x == x)
                            ++k;
                        top.push_back({x, under(below, x, base).value_or(0) + ownAt(x)});
                        continue;
                    }
                    const double x = own[o].x;
                    while (x < last && k < below.size() && below[k].x == x)
                        ++k;
                    top.push_back({x, own[o].y + under(below, x, base).value_or(0)});
                    ++o;
                }
                layer.last = static_cast<int>(top.size()) - 1;
                while (k < below.size() && below[k].x == last)
                    ++k;
                top.push_back({last, under(below, last, base).value_or(base)});
                for (; k < below.size(); ++k)
                    top.push_back(below[k]);
                below = top;
                result.push_back(std::move(layer));
            }
            return result;
        }
    };
}
