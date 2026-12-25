// SPDX-License-Identifier: MIT
#pragma once

#include <algorithm>
#include <map>

#include "CNAUI/scene/chart/CategoryAxis.hpp"
#include "CNAUI/scene/chart/ValueAxis.hpp"
#include "CNAUI/scene/chart/XYChart.hpp"

namespace cnaui::scene::chart
{
    /// Shows values as bars, side by side for each category. One of the axes is a CategoryAxis; the
    /// bars are horizontal if it is the y axis.
    template <typename X, typename Y>
    class BarChart : public XYChart<X, Y>
    {
        static_assert(std::is_same_v<X, std::string> != std::is_same_v<Y, std::string>, "One of the axes of a bar chart must be a CategoryAxis");
        using Core = XYChart<X, Y>;

    public:

        [[nodiscard]] std::string_view getTypeSelector() const override { return "BarChart"; }
        BarChart(std::shared_ptr<Axis<X>> xAxis, std::shared_ptr<Axis<Y>> yAxis, std::shared_ptr<typename Core::SeriesList> data = nullptr) : Core(std::move(xAxis), std::move(yAxis), std::move(data))
        {
            this->getStyleClass().add("bar-chart");
        }
        BarChart(std::shared_ptr<Axis<X>> xAxis, std::shared_ptr<Axis<Y>> yAxis, std::shared_ptr<typename XYChart<X, Y>::SeriesList> data, double categoryGap) : BarChart(std::move(xAxis), std::move(yAxis), std::move(data)) { this->setCategoryGap(categoryGap); }
        /// Space between the bars of a category.
        CNAUI_PROPERTY(double, BarGap, barGap)
        /// Space between the bars of two categories.
        CNAUI_PROPERTY(double, CategoryGap, categoryGap)

    protected:
        static constexpr bool VERTICAL = std::is_same_v<X, std::string>;
        [[nodiscard]] bool hasSymbols() const override { return true; }
        [[nodiscard]] std::string symbolClass() const override { return "chart-bar"; }
        [[nodiscard]] std::vector<std::string> legendClasses() const override { return {"chart-bar", "bar-legend-symbol"}; }
        [[nodiscard]] AxisBase& categories() const { return VERTICAL ? this->xBase() : this->yBase(); }
        [[nodiscard]] AxisBase& values() const { return VERTICAL ? this->yBase() : this->xBase(); }
        /// The space for a category.
        [[nodiscard]] double spacing() const
        {
            const auto* axis = dynamic_cast<const CategoryAxis*>(&categories());
            return axis != nullptr ? axis->getCategorySpacing() : 0;
        }
        /// Puts a bar at a place of the category axis, between two values.
        void placeBar(Node& bar, double across, double thickness, double from, double to) const
        {
            const auto* axis = dynamic_cast<const ValueAxis<std::conditional_t<VERTICAL, Y, X>>*>(&values());
            const auto position = [&](double value) { return values().numericPosition(axis != nullptr ? std::clamp(value, axis->getLowerBound(), std::max(axis->getLowerBound(), axis->getUpperBound())) : value); };
            const double a = position(from), b = position(to);
            thickness = std::max(1.0, thickness);
            if (VERTICAL)
                bar.resizeRelocate(across, std::min(a, b), thickness, std::abs(a - b));
            else
                bar.resizeRelocate(std::min(a, b), across, std::abs(a - b), thickness);
        }
        void layoutPlotChildren() override
        {
            const auto count = static_cast<double>(this->shown().size());
            const double space = spacing(), thickness = (space - getCategoryGap() - getBarGap()) / count - getBarGap();
            const double all = count * thickness + (count - 1) * getBarGap();
            double offset = -all / 2;
            for (const auto& series : this->shown())
            {
                for (const auto& p : this->pointsOf(series))
                    placeBar(*p.data->getNode(), categories().numericPosition(VERTICAL ? p.x : p.y) + offset, thickness, 0, VERTICAL ? p.y : p.x);
                offset += thickness + getBarGap();
            }
        }

    private:
        css::StyleableProperty<double> barGap_{this, this, "barGap", "-fx-bar-gap", 4.0, [this] { this->requestChartLayout(); }};
        css::StyleableProperty<double> categoryGap_{this, this, "categoryGap", "-fx-category-gap", 10.0, [this] { this->requestChartLayout(); }};
    };
}
