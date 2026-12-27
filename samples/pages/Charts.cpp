// SPDX-License-Identifier: MIT
// javafx.scene.chart: the charts of points, areas, bars, bubbles and pies, their axes and their legends.
#include <cmath>
#include <format>

#include <CNAUI/scene/chart/AreaChart.hpp>
#include <CNAUI/scene/chart/Axis.hpp>
#include <CNAUI/scene/chart/BarChart.hpp>
#include <CNAUI/scene/chart/BubbleChart.hpp>
#include <CNAUI/scene/chart/CategoryAxis.hpp>
#include <CNAUI/scene/chart/LineChart.hpp>
#include <CNAUI/scene/chart/NumberAxis.hpp>
#include <CNAUI/scene/chart/PieChart.hpp>
#include <CNAUI/scene/chart/ScatterChart.hpp>
#include <CNAUI/scene/chart/StackedAreaChart.hpp>
#include <CNAUI/scene/chart/StackedBarChart.hpp>
#include <CNAUI/scene/chart/ValueAxis.hpp>
#include <CNAUI/scene/control/CheckBox.hpp>
#include <CNAUI/scene/control/Tooltip.hpp>
#include <CNAUI/scene/layout/GridPane.hpp>

#include "Parts.hpp"
#include "Sample.hpp"

using namespace cnaui;
using namespace cnaui::scene;
using namespace cnaui::scene::chart;
using samples::button;
using samples::group;
using samples::row;
using Numbers = XYChart<double, double>;
using Names = XYChart<std::string, double>;

namespace
{
    std::shared_ptr<NumberAxis> axis(const std::string& label = "")
    {
        auto result = std::make_shared<NumberAxis>();
        result->setLabel(label);
        return result;
    }
    std::shared_ptr<Numbers::Series> wave(const std::string& name, double shift, int step = 1)
    {
        auto series = std::make_shared<Numbers::Series>(name);
        for (int x = 0; x <= 12; x += step)
            series->getData().add(std::make_shared<Numbers::Data>(x, 5 + 3 * std::sin(x * 0.7 + shift)));
        return series;
    }
    std::shared_ptr<Names::Series> sales(const std::string& name, std::initializer_list<double> values)
    {
        static const std::vector<std::string> regions{"North", "East", "South", "West"};
        auto series = std::make_shared<Names::Series>(name);
        for (std::size_t i = 0; const double value : values)
            series->getData().add(std::make_shared<Names::Data>(regions[i++], value));
        return series;
    }
    template <typename C>
    std::shared_ptr<C> sized(std::shared_ptr<C> chart, const std::string& title)
    {
        chart->setTitle(title);
        chart->setPrefSize(330, 250);
        chart->setAnimated(false);
        return chart;
    }
}

CNAUI_SAMPLE("javafx.scene.chart", "LineChart",
             "Charts of numbers: lines, areas (also stacked) and scattered points, with their axes, labels, legends and grid lines. The data can "
             "change while the chart is shown.",
             [](samples::Context& context) -> NodePtr {
                 auto line = sized(std::make_shared<LineChart<double, double>>(axis("month"), axis("degrees")), "LineChart");
                 line->getData().addAll({wave("Inside", 0), wave("Outside", 1.5)});
                 auto area = sized(std::make_shared<AreaChart<double, double>>(axis(), axis()), "AreaChart");
                 area->getData().addAll({wave("One", 0), wave("Two", 2)});
                 auto stacked = sized(std::make_shared<StackedAreaChart<double, double>>(axis(), axis()), "StackedAreaChart");
                 stacked->getData().addAll({wave("One", 0), wave("Two", 2, 2), wave("Three", 4, 3)});
                 auto scatter = sized(std::make_shared<ScatterChart<double, double>>(axis(), axis()), "ScatterChart");
                 scatter->getData().addAll({wave("One", 0), wave("Two", 2)});
                 auto grid = std::make_shared<layout::GridPane>();
                 grid->add(line, 0, 0);
                 grid->add(area, 1, 0);
                 grid->add(stacked, 0, 1);
                 grid->add(scatter, 1, 1);
                 auto shifted = std::make_shared<double>(0);
                 auto change = button("new values for Inside", [line, shifted, &context] {
                     *shifted += 0.8;
                     for (const auto& point : line->getData().get(0)->getData())
                         point->setYValue(5 + 3 * std::sin(point->getXValue() * 0.7 + *shifted));
                     context.log("the values of Inside changed");
                 });
                 auto legend = std::make_shared<control::CheckBox>("legends visible");
                 legend->setSelected(true);
                 for (const auto& chart : std::vector<std::shared_ptr<Chart>>{line, area, stacked, scatter})
                     chart->legendVisibleProperty().bind(legend->selectedProperty());
                 auto lines = std::make_shared<control::CheckBox>("grid lines of the line chart");
                 lines->setSelected(true);
                 line->horizontalGridLinesVisibleProperty().bind(lines->selectedProperty());
                 line->verticalGridLinesVisibleProperty().bind(lines->selectedProperty());
                 return std::make_shared<layout::VBox>(8, row({change, legend, lines}), grid);
             })

namespace
{
    // One function for every axis, whatever its values: Axis<T> and its tick marks.
    template <typename T>
    std::string ticks(const Axis<T>& axis)
    {
        std::string text;
        for (const typename Axis<T>::TickMark& mark : axis.getTickMarks())
            text += std::format(" {}@{:.0f}", mark.getLabel(), mark.getPosition());
        return text;
    }
    // And one for every axis of numbers: ValueAxis<double>.
    void zoom(ValueAxis<double>& axis, double factor)
    {
        const double middle = (axis.getLowerBound() + axis.getUpperBound()) / 2, half = (axis.getUpperBound() - axis.getLowerBound()) / 2 * factor;
        axis.setAutoRanging(false);
        axis.setLowerBound(middle - half);
        axis.setUpperBound(middle + half);
    }
}

CNAUI_SAMPLE("javafx.scene.chart", "Axis",
             "The axes of a chart: the tick marks of any Axis, each with its label and position; zooming any ValueAxis by its bounds; and the "
             "NumberAxis.DefaultFormatter with a prefix and a suffix for the labels of a NumberAxis.",
             [](samples::Context& context) -> NodePtr {
                 auto x = std::make_shared<NumberAxis>("month", 0, 12, 2);
                 auto y = std::make_shared<NumberAxis>("degrees", 0, 10, 2);
                 y->setTickLabelFormatter(std::make_shared<NumberAxis::DefaultFormatter>(*y, "", " °C"));
                 auto chart = sized(std::make_shared<LineChart<double, double>>(x, y), "Axis");
                 chart->setPrefSize(520, 260);
                 chart->getData().add(wave("Inside", 0));
                 auto names = std::make_shared<CategoryAxis>();
                 auto bars = sized(std::make_shared<BarChart<std::string, double>>(names, axis()), "CategoryAxis");
                 bars->getData().add(sales("Sales", {4, 7, 2, 5}));
                 auto money = std::make_shared<control::CheckBox>("labels of the degrees as money (prefix $)");
                 money->selectedProperty().addListener([y](const auto&, bool, bool on) {
                     y->setTickLabelFormatter(std::make_shared<NumberAxis::DefaultFormatter>(*y, on ? "$" : "", on ? "" : " °C"));
                 });
                 return std::make_shared<layout::VBox>(
                     8, row({chart, bars}),
                     row({money, button("zoom in", [x, y] { zoom(*x, 0.5); zoom(*y, 0.5); }), button("zoom out", [x, y] { zoom(*x, 2); zoom(*y, 2); }),
                          button("the tick marks", [x, y, names, &context] {
                              context.log("month:" + ticks(*x));
                              context.log("degrees:" + ticks(*y));
                              context.log("regions:" + ticks(*names));
                          })}));
             })

CNAUI_SAMPLE("javafx.scene.chart", "BarChart",
             "Charts of categories: bars side by side or stacked, on a category axis, with gaps between bars and categories; and a bubble chart "
             "whose third value is the size of each bubble.",
             [](samples::Context&) -> NodePtr {
                 auto bars = sized(std::make_shared<BarChart<std::string, double>>(std::make_shared<CategoryAxis>(), axis("profit")), "BarChart");
                 bars->getData().addAll({sales("2024", {25, 40, -12, 31}), sales("2025", {30, 35, 8, 44})});
                 bars->setBarGap(2);
                 bars->setCategoryGap(20);
                 auto stacked = sized(std::make_shared<StackedBarChart<std::string, double>>(std::make_shared<CategoryAxis>(), axis()), "StackedBarChart");
                 stacked->getData().addAll({sales("Books", {25, 40, 12, 31}), sales("Films", {30, 35, 8, 44}), sales("Games", {10, 12, 30, 5})});
                 auto bubbles = sized(std::make_shared<BubbleChart<double, double>>(axis(), axis()), "BubbleChart");
                 auto sizes = std::make_shared<Numbers::Series>("Sizes");
                 for (const auto& [x, y, size] : {std::tuple{2.0, 3.0, 1.0}, std::tuple{4.0, 6.0, 2.0}, std::tuple{6.0, 4.0, 0.6}, std::tuple{8.0, 7.0, 1.5}})
                     sizes->getData().add(std::make_shared<Numbers::Data>(x, y, size));
                 bubbles->getData().add(sizes);
                 auto fixed = sized(std::make_shared<BarChart<std::string, double>>(std::make_shared<CategoryAxis>(), axis()), "fixed range, ticks every 10");
                 fixed->getData().add(sales("Units", {12, 27, 33, 18}));
                 auto range = std::dynamic_pointer_cast<NumberAxis>(fixed->getYAxis());
                 range->setAutoRanging(false);
                 range->setLowerBound(0);
                 range->setUpperBound(50);
                 range->setTickUnit(10);
                 auto grid = std::make_shared<layout::GridPane>();
                 grid->add(bars, 0, 0);
                 grid->add(stacked, 1, 0);
                 grid->add(bubbles, 0, 1);
                 grid->add(fixed, 1, 1);
                 return grid;
             })

CNAUI_SAMPLE("javafx.scene.chart", "PieChart",
             "A pie chart shows shares of a whole, each slice with a label and a line to it, starting at startAngle, clockwise or not; each slice "
             "is a node that can have a tooltip and handle the mouse.",
             [](samples::Context& context) -> NodePtr {
                 auto pie = std::make_shared<PieChart>();
                 pie->setTitle("Fruit");
                 pie->setPrefSize(420, 320);
                 for (const auto& [name, value] : {std::pair("Apples", 30.0), std::pair("Oranges", 25.0), std::pair("Pears", 22.0), std::pair("Plums", 10.0), std::pair("Grapes", 13.0)})
                 {
                     auto slice = std::make_shared<PieChart::Data>(name, value);
                     pie->getData().add(slice);
                     control::Tooltip::install(*slice->getNode(), std::make_shared<control::Tooltip>(std::format("{}: {:.0f}", name, value)));
                     slice->getNode()->setOnMouseClicked([&context, name](auto&) { context.log(std::string(name) + " clicked"); });
                 }
                 auto clockwise = std::make_shared<control::CheckBox>("clockwise");
                 clockwise->setSelected(true);
                 pie->clockwiseProperty().bind(clockwise->selectedProperty());
                 return std::make_shared<layout::VBox>(8, row({clockwise, button("startAngle + 30", [raw = pie.get()] { raw->setStartAngle(raw->getStartAngle() + 30); }),
                                                               button("more Plums", [raw = pie.get()] { raw->getData().get(3)->setPieValue(raw->getData().get(3)->getPieValue() + 10); })}),
                                                       pie);
             })
