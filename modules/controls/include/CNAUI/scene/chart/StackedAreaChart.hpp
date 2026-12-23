// SPDX-License-Identifier: MIT
#pragma once

#include <map>

#include "CNAUI/scene/chart/AreaChart.hpp"

namespace cnaui::scene::chart
{
    /// An area chart whose series lie on top of each other. Between its points a series is taken as
    /// straight; before its first and after its last point it is zero.
    template <typename X, typename Y>
    class StackedAreaChart : public AreaChart<X, Y>
    {
        using Core = AreaChart<X, Y>;
        using Place = typename Core::Place;

    public:

        [[nodiscard]] std::string_view getTypeSelector() const override { return "StackedAreaChart"; }
        CNAUI_CHART_CONSTRUCTORS(StackedAreaChart)

    protected:
        [[nodiscard]] std::vector<double> rangeOf(bool ofX) const override
        {
            std::vector<double> result;
            if (!ofX)
                for (const auto& layer : stacked())
                    for (const auto& [x, y] : layer)
                        result.push_back(y);
            return result;
        }
        void layoutPlotChildren() override
        {
            const auto layers = stacked();
            std::map<double, double> below;
            for (std::size_t i = 0; i < layers.size(); ++i)
            {
                std::vector<Place> top, bottom;
                for (const auto& [x, y] : layers[i])
                {
                    const double px = this->xBase().numericPosition(x);
                    top.push_back({px, this->yBase().numericPosition(y)});
                    bottom.push_back({px, this->yBase().numericPosition(i == 0 ? 0 : below[x])});
                }
                for (const auto& p : this->pointsOf(this->shown()[i]))
                    if (const auto& symbol = p.data->getNode())
                        this->center(*symbol, this->xBase().numericPosition(p.x), this->yBase().numericPosition(layers[i].at(p.x)));
                this->show(this->shown()[i], top, bottom);
                below = layers[i];
            }
        }

    private:
        /// For each series the sum of it and those before, at the x values of all series.
        [[nodiscard]] std::vector<std::map<double, double>> stacked() const
        {
            std::map<double, double> sum;
            for (const auto& series : this->shown())
                for (const auto& p : this->pointsOf(series))
                    sum[p.x] = 0;
            std::vector<std::map<double, double>> result;
            for (const auto& series : this->shown())
            {
                const auto points = this->pointsOf(series, SortingPolicy::X_AXIS);
                std::size_t next = 0;
                for (auto& [x, y] : sum)
                {
                    while (next < points.size() && points[next].x < x)
                        ++next;
                    if (next == points.size())
                        break;
                    if (points[next].x == x)
                        y += points[next].y;
                    else if (next > 0)
                    {
                        const auto &a = points[next - 1], &b = points[next];
                        y += a.y + (b.y - a.y) * (x - a.x) / (b.x - a.x);
                    }
                }
                result.push_back(sum);
            }
            return result;
        }
    };
}
