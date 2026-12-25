// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/scene/Group.hpp"
#include "CNAUI/scene/chart/ValueAxis.hpp"
#include "CNAUI/scene/chart/XYChart.hpp"

namespace cnaui::scene::chart
{
    /// Fills the area between the points of each series and zero.
    template <typename X, typename Y>
    class AreaChart : public XYChart<X, Y>
    {
        using Core = XYChart<X, Y>;

    public:

        [[nodiscard]] std::string_view getTypeSelector() const override { return "AreaChart"; }
        CNAUI_CHART_CONSTRUCTORS(AreaChart)
        /// Whether each point has a symbol.
        [[nodiscard]] beans::property::Property<bool>& createSymbolsProperty() { return createSymbols_; }
        [[nodiscard]] bool getCreateSymbols() const { return createSymbols_.get(); }
        void setCreateSymbols(bool create) { createSymbols_.set(create); }

    protected:
        struct Place
        {
            double x, y;
        };
        /// The node of a series is a group of the area and the line above it.
        [[nodiscard]] NodePtr makeSeriesNode() const override
        {
            auto fill = std::make_shared<shape::Path>(), line = std::make_shared<shape::Path>();
            fill->getStyleClass().add("chart-series-area-fill");
            line->getStyleClass().add("chart-series-area-line");
            fill->setMouseTransparent(true);
            line->setMouseTransparent(true);
            return std::make_shared<Group>(fill, line);
        }
        [[nodiscard]] bool hasSymbols() const override { return getCreateSymbols(); }
        [[nodiscard]] std::string symbolClass() const override { return "chart-area-symbol"; }
        [[nodiscard]] std::vector<std::string> legendClasses() const override { return {"chart-area-symbol", "area-legend-symbol"}; }
        void layoutPlotChildren() override
        {
            const auto& axis = this->yBase();
            const double zero = axis.numericPosition(axis.isNumericOnAxis(0) ? 0 : nearestToZero());
            for (const auto& series : this->shown())
            {
                std::vector<Place> top;
                for (const auto& p : this->pointsOf(series, SortingPolicy::X_AXIS))
                {
                    top.push_back({this->xBase().numericPosition(p.x), axis.numericPosition(p.y)});
                    if (const auto& symbol = p.data->getNode())
                        this->center(*symbol, top.back().x, top.back().y);
                }
                show(series, top, top.empty() ? top : std::vector<Place>{{top.front().x, zero}, {top.back().x, zero}});
            }
        }
        /// Draws a series between two lines from left to right.
        void show(const typename Core::Shown& series, const std::vector<Place>& top, const std::vector<Place>& bottom) const
        {
            const auto* group = dynamic_cast<const Group*>(series.series->getNode().get());
            if (group == nullptr || group->getChildrenUnmodifiable().size() < 2)
                return;
            // As in JavaFX (tools/javafx-probes/AreaPathLab), which a chart of its own may rely on: the fill begins at the
            // bottom below the first point and goes up to it, the line moves to the first point and draws to every point,
            // the first again.
            std::vector<std::shared_ptr<shape::PathElement>> line, area;
            if (!top.empty())
            {
                const Place start = bottom.empty() ? top.front() : bottom.front();
                area.push_back(std::make_shared<shape::MoveTo>(start.x, start.y));
                line.push_back(std::make_shared<shape::MoveTo>(top.front().x, top.front().y));
                for (const auto& p : top)
                    for (auto* path : {&line, &area})
                        path->push_back(std::make_shared<shape::LineTo>(p.x, p.y));
                for (std::size_t i = bottom.size(); i-- > 1;)
                    area.push_back(std::make_shared<shape::LineTo>(bottom[i].x, bottom[i].y));
                area.push_back(std::make_shared<shape::ClosePath>());
            }
            const auto set = [&](int index, const auto& elements) { std::static_pointer_cast<shape::Path>(group->getChildrenUnmodifiable().get(index))->getElements().setAll(elements); };
            set(0, area);
            set(1, line);
        }

    private:
        /// The bound of the axis on the side of zero.
        [[nodiscard]] double nearestToZero() const
        {
            const auto* axis = dynamic_cast<const ValueAxis<Y>*>(&this->yBase());
            return axis == nullptr ? 0 : axis->getLowerBound() > 0 ? axis->getLowerBound() : axis->getUpperBound();
        }
        css::StyleableProperty<bool> createSymbols_{this, this, "createSymbols", "-fx-create-symbols", true, [this] { this->dataChanged(); }};
    };
}
