// SPDX-License-Identifier: MIT
// All kinds of charts, one on each tab. The button changes the data of the line chart.
#include <cmath>

#include <CNAUI/application/Application.hpp>
#include <CNAUI/scene/chart/AreaChart.hpp>
#include <CNAUI/scene/chart/BubbleChart.hpp>
#include <CNAUI/scene/chart/LineChart.hpp>
#include <CNAUI/scene/chart/NumberAxis.hpp>
#include <CNAUI/scene/chart/PieChart.hpp>
#include <CNAUI/scene/chart/ScatterChart.hpp>
#include <CNAUI/scene/chart/StackedAreaChart.hpp>
#include <CNAUI/scene/chart/StackedBarChart.hpp>
#include <CNAUI/scene/control/Button.hpp>
#include <CNAUI/scene/control/TabPane.hpp>
#include <CNAUI/scene/control/Tooltip.hpp>
#include <CNAUI/scene/layout/BorderPane.hpp>

using namespace cnaui;
using namespace cnaui::scene::chart;
using namespace cnaui::scene::control;

using Numbers = XYChart<double, double>;
using Names = XYChart<std::string, double>;

class Charts : public application::Application
{
    static std::shared_ptr<NumberAxis> axis(const std::string& label = "")
    {
        auto result = std::make_shared<NumberAxis>();
        result->setLabel(label);
        return result;
    }
    static std::shared_ptr<Numbers::Series> wave(const std::string& name, double shift, int step = 1)
    {
        auto series = std::make_shared<Numbers::Series>(name);
        for (int x = 0; x <= 12; x += step)
            series->getData().add(std::make_shared<Numbers::Data>(x, 5 + 3 * std::sin(x * 0.7 + shift)));
        return series;
    }
    static std::shared_ptr<Names::Series> sales(const std::string& name, std::initializer_list<double> values)
    {
        static const std::vector<std::string> regions{"North", "East", "South", "West"};
        auto series = std::make_shared<Names::Series>(name);
        for (std::size_t i = 0; const double value : values)
            series->getData().add(std::make_shared<Names::Data>(regions[i++], value));
        return series;
    }

public:
    void start(stage::Stage& stage) override
    {
        auto tabs = std::make_shared<TabPane>();
        tabs->setTabClosingPolicy(TabPane::TabClosingPolicy::UNAVAILABLE);
        const auto add = [&](const std::string& name, const scene::NodePtr& chart) { tabs->getTabs().add(std::make_shared<Tab>(name, chart)); };

        auto line = std::make_shared<LineChart<double, double>>(axis("Month"), axis("Temperature"));
        line->setTitle("Weather");
        line->getData().addAll({wave("Inside", 0), wave("Outside", 1.5)});
        auto change = std::make_shared<Button>("New data");
        change->setOnAction([series = line->getData().get(0), shift = 0.0](auto&) mutable {
            shift += 0.8;
            for (const auto& point : series->getData())
                point->setYValue(5 + 4 * std::sin(point->getXValue() * 0.7 + shift));
        });
        auto withButton = std::make_shared<scene::layout::BorderPane>(line);
        withButton->setBottom(change);
        add("Line", withButton);

        auto area = std::make_shared<AreaChart<double, double>>(axis(), axis());
        area->getData().addAll({wave("One", 0), wave("Two", 2)});
        add("Area", area);
        auto stackedArea = std::make_shared<StackedAreaChart<double, double>>(axis(), axis());
        stackedArea->getData().addAll({wave("One", 0), wave("Two", 2, 2), wave("Three", 4, 3)});
        add("Stacked area", stackedArea);

        auto bars = std::make_shared<BarChart<std::string, double>>(std::make_shared<CategoryAxis>(), axis("Profit"));
        bars->getData().addAll({sales("2024", {25, 40, -12, 31}), sales("2025", {30, 35, 8, 44})});
        add("Bar", bars);
        auto stackedBars = std::make_shared<StackedBarChart<std::string, double>>(std::make_shared<CategoryAxis>(), axis());
        stackedBars->getData().addAll({sales("Books", {25, 40, 12, 31}), sales("Films", {30, 35, 8, 44}), sales("Games", {10, 12, 30, 5})});
        add("Stacked bar", stackedBars);

        auto scatter = std::make_shared<ScatterChart<double, double>>(axis(), axis());
        scatter->getData().addAll({wave("One", 0), wave("Two", 2)});
        add("Scatter", scatter);
        auto bubbles = std::make_shared<BubbleChart<double, double>>(axis(), axis());
        auto sizes = std::make_shared<Numbers::Series>("Sizes");
        for (const auto& [x, y, size] : {std::tuple(10.0, 20.0, 4.0), std::tuple(25.0, 30.0, 8.0), std::tuple(40.0, 12.0, 6.0)})
            sizes->getData().add(std::make_shared<Numbers::Data>(x, y, size));
        bubbles->getData().add(sizes);
        add("Bubble", bubbles);

        auto pie = std::make_shared<PieChart>();
        pie->setTitle("Fruit");
        for (const auto& [name, value] : {std::pair("Apples", 30.0), std::pair("Oranges", 25.0), std::pair("Pears", 22.0), std::pair("Plums", 10.0), std::pair("Grapes", 13.0)})
        {
            pie->getData().add(std::make_shared<PieChart::Data>(name, value));
            Tooltip::install(*pie->getData().get(pie->getData().size() - 1)->getNode(), std::make_shared<Tooltip>(std::string(name)));
        }
        add("Pie", pie);

        stage.setScene(std::make_shared<scene::Scene>(tabs, 700, 480));
        stage.setTitle("Charts");
        stage.show();
    }
};

int main(int argc, char** argv) { return application::Application::launch<Charts>(argc, argv); }
