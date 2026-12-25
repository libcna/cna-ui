// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/scene/chart/XYChart.hpp"

namespace cnaui::scene::chart
{
    /// Shows points as symbols.
    template <typename X, typename Y>
    class ScatterChart : public XYChart<X, Y>
    {
        using Core = XYChart<X, Y>;

    public:

        [[nodiscard]] std::string_view getTypeSelector() const override { return "ScatterChart"; }
        CNAUI_CHART_CONSTRUCTORS(ScatterChart)

    protected:
        [[nodiscard]] bool hasSymbols() const override { return true; }
        [[nodiscard]] std::vector<std::string> legendClasses() const override { return {"chart-symbol"}; }
        void layoutPlotChildren() override
        {
            for (const auto& series : this->shown())
                for (const auto& p : this->pointsOf(series))
                    this->center(*p.data->getNode(), this->xBase().numericPosition(p.x), this->yBase().numericPosition(p.y));
        }
    };
}
