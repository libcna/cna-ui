// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/scene/chart/XYChart.hpp"

namespace cnaui::scene::chart
{
    /// Connects the points of each series with a line.
    template <typename X, typename Y>
    class LineChart : public XYChart<X, Y>
    {
        using Core = XYChart<X, Y>;

    public:

        [[nodiscard]] std::string_view getTypeSelector() const override { return "LineChart"; }
        using SortingPolicy = chart::SortingPolicy;
        CNAUI_CHART_CONSTRUCTORS(LineChart)
        /// Whether each point has a symbol.
        [[nodiscard]] beans::property::Property<bool>& createSymbolsProperty() { return createSymbols_; }
        [[nodiscard]] bool getCreateSymbols() const { return createSymbols_.get(); }
        void setCreateSymbols(bool create) { createSymbols_.set(create); }
        CNAUI_PROPERTY(chart::SortingPolicy, AxisSortingPolicy, axisSortingPolicy)

    protected:
        [[nodiscard]] NodePtr makeSeriesNode() const override
        {
            auto line = std::make_shared<shape::Path>();
            line->getStyleClass().add("chart-series-line");
            line->setMouseTransparent(true);
            return line;
        }
        [[nodiscard]] bool hasSymbols() const override { return getCreateSymbols(); }
        [[nodiscard]] std::string symbolClass() const override { return "chart-line-symbol"; }
        [[nodiscard]] std::vector<std::string> legendClasses() const override { return {"chart-line-symbol"}; }
        void layoutPlotChildren() override
        {
            for (const auto& series : this->shown())
            {
                std::vector<std::shared_ptr<shape::PathElement>> elements;
                for (const auto& p : this->pointsOf(series, getAxisSortingPolicy()))
                {
                    const double x = this->xBase().numericPosition(p.x), y = this->yBase().numericPosition(p.y);
                    if (elements.empty())
                        elements.push_back(std::make_shared<shape::MoveTo>(x, y));
                    else
                        elements.push_back(std::make_shared<shape::LineTo>(x, y));
                    if (const auto& symbol = p.data->getNode())
                        this->center(*symbol, x, y);
                }
                if (auto* path = dynamic_cast<shape::Path*>(series.series->getNode().get()))
                    path->getElements().setAll(elements);
            }
        }

    private:
        css::StyleableProperty<bool> createSymbols_{this, this, "createSymbols", "-fx-create-symbols", true, [this] { this->dataChanged(); }};
        css::OwnedProperty<chart::SortingPolicy> axisSortingPolicy_{this, "axisSortingPolicy", chart::SortingPolicy::X_AXIS, [this] { this->requestChartLayout(); }};
    };
}
