// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/scene/chart/ValueAxis.hpp"
#include "CNAUI/scene/chart/XYChart.hpp"

namespace cnaui::scene::chart
{
    /// Shows points as bubbles. The extra value of a point, a double or an int, is the radius in the
    /// units of the axes; 1 without one.
    template <typename X, typename Y>
    class BubbleChart : public XYChart<X, Y>
    {
        using Core = XYChart<X, Y>;

    public:

        [[nodiscard]] std::string_view getTypeSelector() const override { return "BubbleChart"; }
        CNAUI_CHART_CONSTRUCTORS(BubbleChart)

    protected:
        [[nodiscard]] bool hasSymbols() const override { return true; }
        [[nodiscard]] std::string symbolClass() const override { return "chart-bubble"; }
        [[nodiscard]] std::vector<std::string> legendClasses() const override { return {"chart-bubble", "bubble-legend-symbol"}; }
        [[nodiscard]] std::vector<double> rangeOf(bool ofX) const override
        {
            std::vector<double> result;
            for (const auto& series : this->shown())
                for (const auto& p : this->pointsOf(series))
                    for (const double side : {-1.0, 1.0})
                        result.push_back((ofX ? p.x : p.y) + side * radius(*p.data));
            return result;
        }
        void layoutPlotChildren() override
        {
            const auto length = [](const AxisBase& axis, double value) { return std::abs(axis.numericPosition(value) - axis.numericPosition(0)); };
            for (const auto& series : this->shown())
                for (const auto& p : this->pointsOf(series))
                {
                    const double rx = length(this->xBase(), radius(*p.data)), ry = length(this->yBase(), radius(*p.data));
                    p.data->getNode()->resizeRelocate(this->xBase().numericPosition(p.x) - rx, this->yBase().numericPosition(p.y) - ry, 2 * rx, 2 * ry);
                }
        }

    private:
        [[nodiscard]] static double radius(const typename Core::DataCore& data)
        {
            const auto& value = data.getExtraValue();
            if (const auto* real = std::any_cast<double>(&value))
                return *real;
            if (const auto* whole = std::any_cast<int>(&value))
                return *whole;
            return 1;
        }
    };
}
