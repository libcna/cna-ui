// SPDX-License-Identifier: MIT
// The ranges, places and style classes were measured with JavaFX 21.
#include <cmath>
#include <functional>

#include "CNAUI/scene/chart/AreaChart.hpp"
#include "CNAUI/scene/chart/BarChart.hpp"
#include "CNAUI/scene/chart/BubbleChart.hpp"
#include "CNAUI/scene/chart/LineChart.hpp"
#include "CNAUI/scene/chart/NumberAxis.hpp"
#include "CNAUI/scene/chart/PieChart.hpp"
#include "CNAUI/scene/chart/ScatterChart.hpp"
#include "CNAUI/scene/chart/StackedAreaChart.hpp"
#include "CNAUI/scene/chart/StackedBarChart.hpp"
#include "UiFixture.hpp"

using namespace cnaui;
using namespace cnaui::scene::chart;
using geometry::Side;

template class cnaui::scene::chart::LineChart<double, double>;
template class cnaui::scene::chart::ScatterChart<std::string, double>;
template class cnaui::scene::chart::BubbleChart<double, double>;
template class cnaui::scene::chart::StackedAreaChart<double, double>;
template class cnaui::scene::chart::StackedBarChart<double, std::string>;
template class cnaui::scene::chart::BarChart<double, std::string>;

namespace
{
    using Numbers = XYChart<double, double>;
    using Names = XYChart<std::string, double>;

    std::shared_ptr<Numbers::Series> numbers(const std::string& name, const std::vector<std::pair<double, double>>& points)
    {
        auto result = std::make_shared<Numbers::Series>(name);
        for (const auto& [x, y] : points)
            result->getData().add(std::make_shared<Numbers::Data>(x, y));
        return result;
    }
    std::shared_ptr<Names::Series> names(const std::string& name, const std::vector<std::pair<std::string, double>>& points)
    {
        auto result = std::make_shared<Names::Series>(name);
        for (const auto& [x, y] : points)
            result->getData().add(std::make_shared<Names::Data>(x, y));
        return result;
    }
    std::shared_ptr<NumberAxis> axis() { return std::make_shared<NumberAxis>(); }

    class ChartTest : public test::UiTest
    {
    };
}

TEST_F(ChartTest, AutomaticRangesAreThoseOfJavaFX)
{
    struct Case
    {
        double min, max, length;
        bool zero;
        double lower, upper, unit;
    };
    const Case cases[] = {
        {0, 1, 300, true, 0, 1.1, 0.1},         {0, 10, 300, true, 0, 11, 1},          {3, 17, 300, true, 0, 17.5, 2.5},   {3, 17, 300, false, 2.5, 17.5, 2.5},
        {3, 17, 600, false, 2, 18, 1},          {-5, 42, 300, true, -10, 45, 5},       {-5, 42, 600, true, -7.5, 42.5, 2.5}, {0, 97, 300, true, 0, 100, 10},
        {0, 97, 600, true, 0, 100, 5},          {100, 103, 300, false, 99.75, 103.25, 0.25}, {0, 12345, 300, true, 0, 13000, 1000}, {5, 5, 300, true, 0, 5.5, 0.5},
        {-30, -10, 300, false, -32.5, -7.5, 2.5}, {-30, -10, 600, true, -32.5, 0, 2.5}, {1e6, 5e6, 600, false, 750000, 5250000, 250000}, {8, 95, 600, false, 5, 100, 5},
    };
    for (const auto& c : cases)
    {
        SCOPED_TRACE(std::to_string(c.min) + ".." + std::to_string(c.max) + " length " + std::to_string(c.length));
        NumberAxis a;
        a.setSide(Side::LEFT);
        a.setTickLabelFont(scene::text::Font(12.63)); // gives lines of 14.7 pixels, as measured
        a.setForceZeroInRange(c.zero);
        a.invalidateRange({c.min, c.max});
        a.resize(50, c.length);
        a.layout();
        EXPECT_NEAR(a.getLowerBound(), c.lower, c.unit * 1e-6);
        EXPECT_NEAR(a.getUpperBound(), c.upper, c.unit * 1e-6);
        EXPECT_NEAR(a.getTickUnit(), c.unit, c.unit * 1e-6);
        EXPECT_NEAR(a.getScale(), -c.length / (c.upper - c.lower), 1e-6 * c.length / (c.upper - c.lower));
        EXPECT_EQ(static_cast<int>(a.getTickMarks().size()), static_cast<int>(std::lround((c.upper - c.lower) / c.unit)) + 1);
    }
}

TEST_F(ChartTest, AFixedRangeHasTicksAtMultiplesOfTheUnitAndAtItsEnds)
{
    NumberAxis a(3, 21, 5);
    EXPECT_FALSE(a.isAutoRanging());
    a.resize(180, 30);
    a.layout();
    std::vector<double> values;
    for (const auto& mark : a.getTickMarks())
        values.push_back(mark.getValue());
    EXPECT_EQ(values, (std::vector<double>{3, 5, 10, 15, 20, 21}));
    EXPECT_DOUBLE_EQ(a.getDisplayPosition(12), 90);
    EXPECT_DOUBLE_EQ(a.getValueForDisplay(90), 12);
    EXPECT_TRUE(std::isnan(a.getZeroPosition()));
    EXPECT_TRUE(a.isValueOnAxis(21));
    EXPECT_FALSE(a.isValueOnAxis(22));
}

TEST_F(ChartTest, AFormatterWritesTheTickLabels)
{
    NumberAxis a(0, 2000, 500);
    a.resize(400, 30);
    a.layout();
    EXPECT_EQ(a.getTickMarks()[2].getLabel(), "1,000");
    a.setTickLabelFormatter(std::make_shared<NumberAxis::DefaultFormatter>(a, "$", " k"));
    a.layout();
    EXPECT_EQ(a.getTickMarks()[2].getLabel(), "$1000 k");
    EXPECT_DOUBLE_EQ(a.getTickLabelFormatter()->fromString("$1000 k"), 1000);
}

TEST_F(ChartTest, CategoriesComeFromTheDataUntilTheApplicationSetsThem)
{
    CategoryAxis a;
    a.invalidateRange({"p", "q", "p", "r"});
    EXPECT_EQ(a.getCategories().asVector(), (std::vector<std::string>{"p", "q", "r"}));
    a.resize(450, 30);
    a.layout();
    EXPECT_NEAR(a.getCategorySpacing(), 146.667, 0.001);
    EXPECT_NEAR(a.getDisplayPosition("p"), 78.333, 0.001);
    EXPECT_EQ(a.getValueForDisplay(225), "q");
    a.setCategories({"r", "p"});
    a.invalidateRange({"p", "q"});
    EXPECT_EQ(a.getCategories().size(), 2);
    EXPECT_FALSE(a.isValueOnAxis("q"));
}

TEST_F(ChartTest, LineChartMakesALineAndSymbolsForEachSeries)
{
    auto chart = std::make_shared<LineChart<double, double>>(axis(), axis());
    chart->setTitle("Title");
    auto one = numbers("One", {{0, 1}, {10, 4}, {5, 8}});
    chart->getData().addAll({one, numbers("Two", {{0, 3}, {10, 9}})});
    show(chart, 500, 400);
    EXPECT_EQ(chart->getYAxis()->getSide(), Side::LEFT);
    const auto line = std::dynamic_pointer_cast<scene::shape::Path>(one->getNode());
    ASSERT_NE(line, nullptr);
    EXPECT_TRUE(line->getStyleClass().contains("chart-series-line"));
    EXPECT_TRUE(line->getStyleClass().contains("series0"));
    EXPECT_TRUE(line->getStyleClass().contains("default-color0"));
    // Sorted by x, although the data is not.
    ASSERT_EQ(line->getElements().size(), 3);
    const auto middle = std::dynamic_pointer_cast<scene::shape::LineTo>(line->getElements().get(1));
    EXPECT_NEAR(middle->getX(), chart->getXAxis()->getDisplayPosition(5), 0.001);
    const auto symbol = one->getData().get(2)->getNode();
    ASSERT_NE(symbol, nullptr);
    EXPECT_TRUE(symbol->getStyleClass().contains("chart-line-symbol"));
    EXPECT_TRUE(symbol->getStyleClass().contains("data2"));
    EXPECT_NEAR(symbol->getBoundsInParent().getCenterX(), middle->getX(), 0.001);
    EXPECT_NEAR(symbol->getBoundsInParent().getCenterY(), chart->getYAxis()->getDisplayPosition(8), 0.001);
    EXPECT_DOUBLE_EQ(symbol->getBoundsInParent().getWidth(), 10);

    chart->setCreateSymbols(false);
    frame();
    EXPECT_EQ(scene->getRoot()->lookupAll(".chart-line-symbol").size(), 2U); // those of the legend
    EXPECT_EQ(symbol->getParent(), nullptr);
    EXPECT_EQ(one->getData().get(2)->getNode(), nullptr);
}

TEST_F(ChartTest, ChangesOfTheDataMoveTheNodes)
{
    auto chart = std::make_shared<ScatterChart<double, double>>(axis(), axis());
    auto one = numbers("One", {{0, 1}, {5, 8}});
    chart->getData().add(one);
    show(chart, 500, 400);
    const auto point = one->getData().get(1);
    const auto node = point->getNode();
    const double before = node->getLayoutY();
    EXPECT_EQ(one->getChart(), chart.get());
    point->setYValue(4);
    one->getData().add(std::make_shared<Numbers::Data>(3, 9));
    frame();
    EXPECT_EQ(point->getNode(), node);
    EXPECT_GT(node->getLayoutY(), before);
    EXPECT_NE(one->getData().get(2)->getNode(), nullptr);
    chart->setData(std::make_shared<Numbers::SeriesList>());
    frame();
    EXPECT_EQ(one->getChart(), nullptr);
    EXPECT_TRUE(scene->getRoot()->lookupAll(".chart-symbol").empty());
}

TEST_F(ChartTest, SymbolsMayBeNodesOfTheApplication)
{
    auto chart = std::make_shared<ScatterChart<double, double>>(axis(), axis());
    auto one = numbers("One", {{1, 1}});
    auto own = std::make_shared<scene::control::Label>("here");
    one->getData().get(0)->setNode(own);
    chart->getData().add(one);
    show(chart, 500, 400);
    EXPECT_EQ(one->getData().get(0)->getNode(), own);
    EXPECT_EQ(own->getScene(), scene.get());
    EXPECT_TRUE(own->getStyleClass().contains("label"));
}

TEST_F(ChartTest, BarsStandSideBySideOnZero)
{
    auto chart = std::make_shared<BarChart<std::string, double>>(std::make_shared<CategoryAxis>(), axis());
    auto a = names("A", {{"p", 5}, {"q", -3}, {"r", 7}}), b = names("B", {{"p", 2}, {"q", 4}, {"r", 1}});
    chart->getData().addAll({a, b});
    show(chart, 500, 400);
    const double space = std::static_pointer_cast<CategoryAxis>(chart->getXAxis())->getCategorySpacing(), zero = chart->getYAxis()->getZeroPosition();
    const auto first = a->getData().get(0)->getNode()->getBoundsInParent(), second = b->getData().get(0)->getNode()->getBoundsInParent(), negative = a->getData().get(1)->getNode()->getBoundsInParent();
    EXPECT_NEAR(first.getWidth(), (space - 10 - 4) / 2 - 4, 0.001); // JavaFX: 62.3 of 146.7
    EXPECT_NEAR(second.getMinX() - first.getMaxX(), 4, 0.001);
    EXPECT_NEAR(first.getMaxY(), zero, 0.001);
    EXPECT_NEAR(first.getMinY(), chart->getYAxis()->getDisplayPosition(5), 0.001);
    EXPECT_NEAR(negative.getMinY(), zero, 0.001);
    EXPECT_TRUE(a->getData().get(0)->getNode()->getStyleClass().contains("chart-bar"));
}

TEST_F(ChartTest, StackedBarsLieOnEachOther)
{
    auto chart = std::make_shared<StackedBarChart<std::string, double>>(std::make_shared<CategoryAxis>(), axis());
    auto a = names("A", {{"p", 5}, {"q", -3}}), b = names("B", {{"p", 2}, {"q", 4}});
    chart->getData().addAll({a, b});
    show(chart, 500, 400);
    EXPECT_GE(std::static_pointer_cast<NumberAxis>(chart->getYAxis())->getUpperBound(), 7);
    const auto at = [](const auto& s, int i) { return s->getData().get(i)->getNode()->getBoundsInParent(); };
    EXPECT_NEAR(at(b, 0).getMaxY(), at(a, 0).getMinY(), 0.001);
    EXPECT_NEAR(at(b, 0).getMinY(), chart->getYAxis()->getDisplayPosition(7), 0.001);
    EXPECT_NEAR(at(b, 1).getMaxY(), at(a, 1).getMinY(), 0.001); // both at zero
    EXPECT_DOUBLE_EQ(at(a, 0).getMinX(), at(b, 0).getMinX());
}

TEST_F(ChartTest, StackedAreasAddTheValues)
{
    auto chart = std::make_shared<StackedAreaChart<double, double>>(axis(), axis());
    auto a = numbers("A", {{0, 1}, {10, 5}}), b = numbers("B", {{0, 3}, {5, 2}, {10, 9}});
    chart->getData().addAll({a, b});
    show(chart, 500, 400);
    EXPECT_NEAR(b->getData().get(1)->getNode()->getBoundsInParent().getCenterY(), chart->getYAxis()->getDisplayPosition(3 + 2), 0.001);
    EXPECT_NEAR(b->getData().get(2)->getNode()->getBoundsInParent().getCenterY(), chart->getYAxis()->getDisplayPosition(14), 0.001);
}

TEST_F(ChartTest, TheExtraValueIsTheRadiusOfABubble)
{
    auto chart = std::make_shared<BubbleChart<double, double>>(axis(), axis());
    auto a = std::make_shared<Numbers::Series>("U");
    a->getData().add(std::make_shared<Numbers::Data>(5, 5, 2));
    chart->getData().add(a);
    show(chart, 500, 400);
    const auto bounds = a->getData().get(0)->getNode()->getBoundsInParent();
    EXPECT_NEAR(bounds.getMinX(), chart->getXAxis()->getDisplayPosition(3), 0.001);
    EXPECT_NEAR(bounds.getMinY(), chart->getYAxis()->getDisplayPosition(7), 0.001);
}

TEST_F(ChartTest, SlicesOfAPieFollowTheirValues)
{
    auto a = std::make_shared<PieChart::Data>("a", 10), b = std::make_shared<PieChart::Data>("b", 30);
    auto chart = std::make_shared<PieChart>(std::make_shared<PieChart::DataList>(std::vector{a, b}));
    EXPECT_EQ(a->getChart(), chart.get());
    int clicked = 0;
    a->getNode()->addEventHandler(scene::input::MouseEvent::MOUSE_CLICKED, [&](auto&) { ++clicked; });
    show(chart, 500, 400);
    // Clockwise from three o'clock: the first quarter is at the lower right.
    const auto box = a->getNode()->localToScene(a->getNode()->getLayoutBounds());
    const double x = box.getCenterX(), y = box.getCenterY();
    click(geometry::Point2D(x + 20, y + 20));
    EXPECT_EQ(clicked, 1);
    click(geometry::Point2D(x + 20, y - 20));
    EXPECT_EQ(clicked, 1);
    a->setPieValue(90);
    frame();
    click(geometry::Point2D(x - 20, y - 20));
    EXPECT_EQ(clicked, 2);
    EXPECT_TRUE(b->getNode()->getStyleClass().contains("default-color1"));
}

TEST_F(ChartTest, TheLegendNamesTheSeries)
{
    auto chart = std::make_shared<LineChart<double, double>>(axis(), axis());
    auto one = numbers("One", {{0, 1}, {1, 2}});
    chart->getData().add(one);
    show(chart, 500, 400);
    const auto items = scene->getRoot()->lookupAll(".chart-legend-item");
    ASSERT_EQ(items.size(), 1U);
    auto* legend = scene->getRoot()->lookup(".chart-legend").get();
    ASSERT_NE(legend, nullptr);
    const double below = legend->getLayoutY();
    EXPECT_GT(below, 300);
    one->setName("Other");
    chart->setLegendSide(Side::TOP);
    frame();
    EXPECT_LT(legend->getLayoutY(), 50);
    EXPECT_EQ(std::dynamic_pointer_cast<scene::control::Label>(scene->getRoot()->lookup(".chart-legend-item"))->getText(), "Other");
    chart->setLegendVisible(false);
    frame();
    EXPECT_FALSE(legend->isVisible());
}

TEST_F(ChartTest, StyleSheetsSetTheFontOfTheTickLabels)
{
    auto chart = std::make_shared<LineChart<double, double>>(axis(), axis());
    chart->getXAxis()->setStyle("-fx-tick-label-font: bold 20px \"DejaVu Sans\"; -fx-tick-length: 3");
    show(chart, 500, 400);
    EXPECT_DOUBLE_EQ(chart->getXAxis()->getTickLabelFont().getSize(), 20);
    EXPECT_DOUBLE_EQ(chart->getXAxis()->getTickLength(), 3);
    EXPECT_NEAR(chart->getYAxis()->getTickLabelFont().getSize(), scene::text::Font().getSize() * 0.833, 0.05);
}

TEST_F(ChartTest, DataAndAxesMayOutliveTheChart)
{
    auto x = axis(), y = axis();
    auto one = numbers("One", {{0, 1}});
    {
        LineChart<double, double> chart(x, y);
        chart.getData().add(one);
    }
    one->getData().get(0)->setYValue(3);
    one->setName("Later");
    x->setLowerBound(-4);
    EXPECT_DOUBLE_EQ(one->getData().get(0)->getYValue(), 3);
}
