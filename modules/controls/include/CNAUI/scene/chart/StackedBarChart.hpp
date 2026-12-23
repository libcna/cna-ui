// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/scene/chart/BarChart.hpp"

namespace cnaui::scene::chart
{
    /// A bar chart whose series lie on top of each other; negative values below zero.
    template <typename X, typename Y>
    class StackedBarChart : public BarChart<X, Y>
    {
        using Core = BarChart<X, Y>;

    public:

        [[nodiscard]] std::string_view getTypeSelector() const override { return "StackedBarChart"; }
        StackedBarChart(std::shared_ptr<Axis<X>> xAxis, std::shared_ptr<Axis<Y>> yAxis, std::shared_ptr<typename XYChart<X, Y>::SeriesList> data = nullptr)
            : Core(std::move(xAxis), std::move(yAxis), std::move(data))
        {
            this->getStyleClass().removeAll("bar-chart");
            this->getStyleClass().add("stacked-bar-chart");
        }
        StackedBarChart(std::shared_ptr<Axis<X>> xAxis, std::shared_ptr<Axis<Y>> yAxis, std::shared_ptr<typename XYChart<X, Y>::SeriesList> data, double categoryGap) : StackedBarChart(std::move(xAxis), std::move(yAxis), std::move(data)) { this->setCategoryGap(categoryGap); }

    protected:
        [[nodiscard]] std::vector<double> rangeOf(bool ofX) const override
        {
            std::vector<double> result;
            if (ofX != Core::VERTICAL)
                stack([&](const auto&, double, double, double to) { result.push_back(to); });
            return result;
        }
        void layoutPlotChildren() override
        {
            const double thickness = this->spacing() - this->getCategoryGap();
            stack([&](const auto& p, double category, double from, double to) { this->placeBar(*p.data->getNode(), this->categories().numericPosition(category) - thickness / 2, thickness, from, to); });
        }

    private:
        /// Calls @p bar with each point, its category and where its bar begins and ends.
        template <typename F>
        void stack(F bar) const
        {
            std::map<double, double> above, below;
            for (const auto& series : this->shown())
                for (const auto& p : this->pointsOf(series))
                {
                    const double category = Core::VERTICAL ? p.x : p.y, value = Core::VERTICAL ? p.y : p.x;
                    double& sum = (value < 0 ? below : above)[category];
                    bar(p, category, sum, sum + value);
                    sum += value;
                }
        }
    };
}
