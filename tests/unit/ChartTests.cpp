// SPDX-License-Identifier: MIT
// The ranges, places and style classes were measured with JavaFX 21.
#include <array>
#include <cmath>
#include <format>
#include <functional>
#include <map>

#include "CNAUI/detail/JavaFormat.hpp"
#include "CNAUI/scene/Group.hpp"
#include "CNAUI/scene/chart/CategoryAxis.hpp"
#include "CNAUI/scene/control/Label.hpp"
#include "CNAUI/scene/layout/HBox.hpp"
#include "CNAUI/scene/layout/StackPane.hpp"
#include "CNAUI/scene/layout/VBox.hpp"
#include "CNAUI/scene/transform/Translate.hpp"
#include "CNAUI/scene/chart/AreaChart.hpp"
#include "CNAUI/scene/chart/BarChart.hpp"
#include "CNAUI/scene/chart/BubbleChart.hpp"
#include "CNAUI/scene/chart/LineChart.hpp"
#include "CNAUI/scene/chart/NumberAxis.hpp"
#include "CNAUI/scene/chart/PieChart.hpp"
#include "CNAUI/scene/chart/ScatterChart.hpp"
#include "CNAUI/scene/chart/StackedAreaChart.hpp"
#include "CNAUI/scene/chart/StackedBarChart.hpp"
#include "CNAUI/scene/shape/Path.hpp"
#include "CNAUI/scene/shape/Rectangle.hpp"
#include "CNAUI/scene/text/Text.hpp"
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
        a.setTickLabelFont(scene::text::Font(10.8)); // JavaFX's (tools/javafx-probes/AutoRange9Lab, the same ranges)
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

// A horizontal axis chooses its unit as JavaFX 21 does (tools/javafx-probes/AutoRange8Lab, lengths in steps of a pixel):
// at most one interval for each twice the size of the font, and labels centred on their marks with at least half the
// first, 6 and half the largest between two marks. The pairs are the lengths on either side of a change.
TEST_F(ChartTest, AHorizontalAxisChoosesItsUnitLikeJavaFX)
{
    struct Case
    {
        double min, max, length, lower, upper, unit;
    };
    const Case cases[] = {
        {0, 9, 410, 0, 10, 1},
        {0, 9, 450, 0, 9.5, 0.5},
        {0, 180, 410, 0, 200, 25},
        {0, 180, 450, 0, 190, 10},
        {0, 2800, 273, 0, 3000, 500},
        {0, 2800, 274, 0, 3000, 250},
        {0, 2800, 129, 0, 3000, 1000},
        {0, 2800, 130, 0, 3000, 500},
        {0, 37, 372, 0, 40, 5},
        {0, 37, 373, 0, 37.5, 2.5},
        {0, 0.37, 516, 0, 0.4, 0.05},
        {0, 0.37, 517, 0, 0.375, 0.025},
        {-1300, 2700, 653, -1500, 3000, 500},
        {-1300, 2700, 654, -1500, 2750, 250},
        {-0.37, 0.12, 339, -0.4, 0.2, 0.1},
        {-0.37, 0.12, 340, -0.4, 0.15, 0.05},
        {0, 12345, 339, 0, 12500, 2500},
        {0, 12345, 340, 0, 13000, 1000},
        {-7, 3, 237, -7.5, 5, 2.5},
        {-7, 3, 238, -8, 4, 1},
    };
    for (const auto& c : cases)
    {
        SCOPED_TRACE(std::to_string(c.min) + ".." + std::to_string(c.max) + " length " + std::to_string(c.length));
        NumberAxis a;
        a.setSide(Side::BOTTOM);
        a.setTickLabelFont(scene::text::Font(10.8));
        a.invalidateRange({c.min, c.max});
        a.resize(c.length, 40);
        a.layout();
        EXPECT_NEAR(a.getLowerBound(), c.lower, c.unit * 1e-6);
        EXPECT_NEAR(a.getUpperBound(), c.upper, c.unit * 1e-6);
        EXPECT_NEAR(a.getTickUnit(), c.unit, c.unit * 1e-6);
    }
}

// tools/javafx-probes/AxisMinorLab: the marks start at the lower bound, the upper bound is the last.
TEST_F(ChartTest, AFixedRangeHasTicksFromItsLowerBoundAndAtItsEndLikeJavaFX)
{
    NumberAxis a(3, 21, 5);
    EXPECT_FALSE(a.isAutoRanging());
    a.resize(180, 30);
    a.layout();
    std::vector<double> values;
    for (const auto& mark : a.getTickMarks())
        values.push_back(mark.getValue());
    EXPECT_EQ(values, (std::vector<double>{3, 8, 13, 18, 21}));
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

namespace
{
    /// The labels of an axis in order, those left out with a minus, and the number of marks.
    std::string labelsOf(const NumberAxis& a)
    {
        std::string result;
        for (const auto& node : a.getChildrenUnmodifiable())
            if (const auto* text = dynamic_cast<const scene::text::Text*>(node.get()))
                result += (result.empty() ? "" : " ") + std::string(text->isVisible() ? "" : "-") + text->getText();
        for (const auto& node : a.getChildrenUnmodifiable())
            if (auto* path = dynamic_cast<scene::shape::Path*>(node.get()); path && path->getStyleClass().contains("axis-tick-mark"))
                result += " | " + std::to_string(path->getElements().size() / 2);
        return result;
    }
    class Words final : public util::StringConverter<double>
    {
    public:
        explicit Words(std::map<double, std::string> words) : words_(std::move(words)) {}
        [[nodiscard]] std::string toString(const double& value) const override { return words_.contains(value) ? words_.at(value) : "."; }
        [[nodiscard]] double fromString(const std::string&) const override { return 0; }

    private:
        std::map<double, std::string> words_;
    };
}

// tools/javafx-probes/SliderLabelsLab, SliderLabels2Lab and SliderLabels3Lab: the axes of sliders, whose tick labels
// have the font of 10.8 and marks of 5.
TEST_F(ChartTest, TickLabelsAreLeftOutLikeJavaFX)
{
    struct Case
    {
        double min, max, unit, length;
        bool vertical;
        std::map<double, std::string> words;
        std::string expected;
    };
    const std::string w = "WWWWW";
    const Case cases[] = {
        // every second, the last tick not on one of them
        {0, 360, 25, 284, false, {}, "0 -25 50 -75 100 -125 150 -175 200 -225 250 -275 300 -325 350 -360 | 16"},
        // all, but the last but one, which comes near the last
        {0, 360, 25, 384, false, {}, "0 25 50 75 100 125 150 175 200 225 250 275 300 325 -350 360 | 16"},
        // the last tick falls beyond the axis by rounding: no mark and no label, but it hides the one before it
        {0, 360, 25, 484, false, {}, "0 25 50 75 100 125 150 175 200 225 250 275 300 325 -350 -360 | 15"},
        {0, 100, 25, 74, false, {}, "0 25 50 -75 100 | 5"},
        {0, 100, 25, 68, false, {}, "0 -25 50 -75 100 | 5"},
        {0, 100, 25, 70, false, {}, "0 25 50 -75 100 | 5"},
        // every third
        {0, 1000, 50, 284, false, {}, "0 -50 -100 150 -200 -250 300 -350 -400 450 -500 -550 600 -650 -700 750 -800 -850 900 -950 -1,000 | 21"},
        {0, 900, 50, 198, false, {}, "0 -50 -100 150 -200 -250 300 -350 -400 450 -500 -550 600 -650 -700 750 -800 -850 900 | 19"},
        {0, 900, 50, 202, false, {}, "0 -50 100 -150 200 -250 300 -350 400 -450 500 -550 600 -650 700 -750 800 -850 900 | 19"},
        // 2.93 apart is too near, 3.03 is not
        {0, 1000, 100, 287, false, {}, "0 100 200 300 400 500 600 700 800 -900 1,000 | 11"},
        {0, 1000, 100, 288, false, {}, "0 100 200 300 400 500 600 700 800 900 1,000 | 11"},
        {0, 100, 10, 144, true, {}, "0 -10 20 30 40 50 60 70 80 -90 100 | 11"},
        {0, 100, 10, 134, true, {}, "0 -10 20 -30 40 -50 60 -70 80 -90 100 | 11"},
        // only the first and the last pair are compared
        {0, 100, 25, 184, false, {{0.0, w}, {25.0, w}}, "WWWWW -WWWWW . . . | 5"},
        {0, 100, 25, 184, false, {{25.0, w}, {50.0, w}}, ". WWWWW WWWWW . . | 5"},
        {0, 100, 25, 184, false, {{75.0, w}, {100.0, w}}, ". . . -WWWWW WWWWW | 5"},
        {0, 100, 10, 104, false, {{0.0, w}, {10.0, w}}, "WWWWW -WWWWW -. -. -. -. . -. -. -. -. | 11"},
    };
    for (const auto& c : cases)
    {
        SCOPED_TRACE(std::format("{}..{} by {} along {}", c.min, c.max, c.unit, c.length));
        NumberAxis a(c.min, c.max, c.unit);
        a.setSide(c.vertical ? Side::RIGHT : Side::BOTTOM);
        a.setTickLabelFont(scene::text::Font(10.8));
        a.setTickLength(5);
        if (!c.words.empty())
            a.setTickLabelFormatter(std::make_shared<Words>(c.words));
        a.resize(c.vertical ? 29 : c.length, c.vertical ? c.length : 21);
        a.layout();
        EXPECT_EQ(labelsOf(a), c.expected);
    }
}

// tools/javafx-probes/SliderLabelsLab: labels sit on their baseline, in the middle of their tick, not on pixels.
TEST_F(ChartTest, TickLabelsStandOnTheirTicksLikeJavaFX)
{
    NumberAxis a(0, 360, 25), b(0, 100, 25);
    for (auto* axis : {&a, &b})
    {
        axis->setTickLabelFont(scene::text::Font(10.8));
        axis->setTickLength(5);
    }
    b.setSide(Side::RIGHT);
    a.resize(284, 21);
    a.layout();
    b.resize(29, 124);
    b.layout();
    std::vector<std::pair<double, double>> places;
    for (auto* axis : {&a, &b})
        for (const auto& node : axis->getChildrenUnmodifiable())
            if (dynamic_cast<const scene::text::Text*>(node.get()) && node->isVisible() && places.size() < (axis == &a ? 2u : 4u))
                places.emplace_back(node->getLayoutX(), node->getLayoutY());
    ASSERT_EQ(places.size(), 4u);
    EXPECT_NEAR(places[0].first, -3.4356446266174316, 1e-4);
    EXPECT_NEAR(places[1].first, 32.57315519120958, 1e-4);
    EXPECT_NEAR(places[0].second, 18.024805068969727, 1e-4);
    EXPECT_NEAR(places[2].first, 8, 1e-9);
    EXPECT_NEAR(places[2].second, 127.73886728286743, 1e-4);
    EXPECT_NEAR(places[3].second, 96.73886728286743, 1e-4);
}

// tools/javafx-probes/SliderMarksLab: marks are paths half a unit off the pixels, a minor mark starts 1 from the edge,
// and no line runs along the axis in the paths.
TEST_F(ChartTest, MarksArePathsLikeJavaFX)
{
    const auto first = [](scene::shape::Path& path, int i) {
        const auto& element = path.getElements()[i];
        if (const auto* move = dynamic_cast<const scene::shape::MoveTo*>(element.get()))
            return std::format("M{},{}", move->getX(), move->getY());
        const auto* line = dynamic_cast<const scene::shape::LineTo*>(element.get());
        return std::format("L{},{}", line->getX(), line->getY());
    };
    struct Case
    {
        Side side;
        double width, height, tickLength, minorLength;
        int minorCount;
        std::string expected;
    };
    const Case cases[] = {
        {Side::BOTTOM, 284, 21, 5, 3, 4, "0.5,0.5 M0,0 L0,5 M71,0 L71,5 | 0.5,0.5 M17.75,1 L17.75,3 24"},
        {Side::RIGHT, 29, 124, 5, 3, 4, "0.5,0.5 M0,124 L5,124 M0,93 L5,93 | 0.5,0.5 M1,116.25 L3,116.25 24"},
        {Side::LEFT, 32, 147, 8, 5, 5, "-0.5,0.5 M24,147 L32,147 M24,110.25 L32,110.25 | -0.5,0.5 M27,139.65 L31,139.65 32"},
    };
    for (const auto& c : cases)
    {
        NumberAxis a(0, 100, 25);
        a.setSide(c.side);
        a.setTickLength(c.tickLength);
        a.setMinorTickLength(c.minorLength);
        a.setMinorTickCount(c.minorCount);
        a.resize(c.width, c.height);
        a.layout();
        std::string seen;
        for (const auto& node : a.getChildrenUnmodifiable())
            if (auto* path = dynamic_cast<scene::shape::Path*>(node.get()))
            {
                const bool minor = path->getStyleClass().contains("axis-minor-tick-mark");
                seen += std::format("{}{},{} {} {}", seen.empty() ? "" : " | ", path->getLayoutX(), path->getLayoutY(), first(*path, 0), first(*path, 1));
                seen += minor ? std::format(" {}", path->getElements().size()) : std::format(" {} {}", first(*path, 2), first(*path, 3));
            }
        EXPECT_EQ(seen, c.expected);
    }
}

// tools/javafx-probes/AxisFormatLab.
TEST_F(ChartTest, FixedRangesWriteTheirNumbersLikeJavaFX)
{
    const std::pair<std::array<double, 3>, std::string> cases[] = {
        {{-5, 5, 2.5}, "-5 -2.5 0 2.5 5"},
        {{0, 1, 0.25}, "0 0.25 0.5 0.75 1"},
        {{0, 2000, 500}, "0 500 1,000 1,500 2,000"},
        {{0, 10, 3}, "0 3 6 9 10"},
        {{0, 1, 1.0 / 3}, "0 0.333 0.667 1"},
        {{0, 1e7, 2.5e6}, "0 2,500,000 5,000,000 7,500,000 10,000,000"},
        {{-1, 1, 0.125}, "-1 -0.875 -0.75 -0.625 -0.5 -0.375 -0.25 -0.125 0 0.125 0.25 0.375 0.5 0.625 0.75 0.875 1"},
    };
    for (const auto& [range, expected] : cases)
    {
        NumberAxis a(range[0], range[1], range[2]);
        a.resize(400, 30);
        a.layout();
        std::string seen;
        for (const auto& mark : a.getTickMarks())
            seen += (seen.empty() ? "" : " ") + mark.getLabel();
        EXPECT_EQ(seen, expected);
    }
}

namespace
{
    std::string boxOf(const scene::Node& n)
    {
        const auto* r = dynamic_cast<const scene::layout::Region*>(&n);
        return std::format("{},{} {}x{}", n.getLayoutX(), n.getLayoutY(), r ? r->getWidth() : 0.0, r ? r->getHeight() : 0.0);
    }
    std::shared_ptr<Numbers::Series> line(const std::string& name, std::vector<std::pair<double, double>> points) { return numbers(name, points); }
}

// tools/javafx-probes/ChartLayoutLab: a line chart of 500 by 400 with the data of the book's XYChartDataUtil.
TEST_F(ChartTest, PartsOfAChartStandWhereJavaFXPutsThem)
{
    auto x = axis(), y = axis();
    x->setLabel("Year");
    y->setLabel("Population (in millions)");
    auto chart = std::make_shared<LineChart<double, double>>(x, y);
    chart->setTitle("Population by Year and Country");
    chart->getData().addAll(line("China", {{1950, 555}, {2000, 1275}, {2050, 1395}, {2100, 1182}, {2150, 1149}}), line("India", {{1950, 358}, {2000, 1017}, {2050, 1531}, {2100, 1458}, {2150, 1308}}),
                            line("USA", {{1950, 158}, {2000, 285}, {2050, 409}, {2100, 437}, {2150, 453}}));
    show(std::make_shared<scene::layout::StackPane>(chart), 500, 400);
    EXPECT_EQ(boxOf(*chart->lookup(".chart-title")), "5,5 490x24");
    EXPECT_EQ(boxOf(*chart->lookup(".chart-content")), "5,29 490x338");
    EXPECT_EQ(boxOf(*chart->lookup(".chart-plot-background")), "72,10 409x275");
    EXPECT_EQ(boxOf(*x), "72,285 409x44");
    EXPECT_EQ(boxOf(*y), "11,10 62x275");
    const auto legend = chart->lookup(".chart-legend");
    EXPECT_EQ(boxOf(*legend), "161,367 178x28");
    std::string items;
    for (const auto& item : std::dynamic_pointer_cast<scene::Parent>(legend)->getChildrenUnmodifiable())
        items += boxOf(*item) + " | ";
    EXPECT_EQ(items, "6,6 52x16 | 63,6 46x16 | 120,6 41x16 | ");
    // The names of the axes span them at their far edges.
    for (const auto& [a, expected] : {std::pair(x, "0,24 409x20 []"), std::pair(y, "0,0 275x20 [Translate, Rotate]")})
    {
        const auto name = a->lookup(".axis-label");
        std::string transforms;
        for (const auto& t : name->getTransforms())
            transforms += (transforms.empty() ? "" : ", ") + std::string(dynamic_cast<scene::transform::Translate*>(t.get()) ? "Translate" : "Rotate");
        EXPECT_EQ(boxOf(*name) + " [" + transforms + "]", expected);
    }
}

// tools/javafx-probes/ChartLayout2Lab.
TEST_F(ChartTest, AxesTitlesAndLegendsOnOtherSidesLikeJavaFX)
{
    const auto make = [](double w, double h, bool title, bool legend) {
        auto x = axis(), y = axis();
        x->setLabel("X");
        y->setLabel("Y values");
        auto chart = std::make_shared<LineChart<double, double>>(x, y);
        chart->setPrefSize(w, h);
        if (title)
            chart->setTitle("A title");
        chart->setLegendVisible(legend);
        chart->getData().add(line("A series", {{0, 0}, {100, 100}}));
        return chart;
    };
    auto plain = make(400, 300, false, false), sides = make(400, 300, false, false), odd = make(431, 277, true, true), many = make(300, 300, false, true), right = make(400, 300, false, true);
    sides->getXAxis()->setSide(Side::TOP);
    sides->getYAxis()->setSide(Side::RIGHT);
    for (int i = 1; i < 9; ++i)
        many->getData().add(line("Series " + std::to_string(i), {{double(i), double(i)}}));
    right->setLegendSide(Side::RIGHT);
    right->setTitleSide(Side::LEFT);
    right->setTitle("Left");
    auto root = std::make_shared<scene::layout::VBox>();
    for (const auto& c : {plain, sides, odd, many, right})
        root->getChildren().add(std::make_shared<scene::Group>(c));
    show(root, 500, 1600);
    const auto parts = [](const std::shared_ptr<LineChart<double, double>>& c) {
        return boxOf(*c->lookup(".chart-plot-background")) + " | " + boxOf(*c->getXAxis()) + " | " + boxOf(*c->getYAxis());
    };
    EXPECT_EQ(parts(plain), "62,10 319x227 | 62,237 319x44 | 11,10 52x227");
    EXPECT_EQ(parts(sides), "10,54 319x227 | 10,11 319x44 | 329,54 52x227");
    EXPECT_EQ(parts(odd), "62,10 350x152 | 62,162 350x44 | 11,10 52x152");
    EXPECT_EQ(boxOf(*odd->lookup(".chart-legend")), "176.5,244 78x28");
    EXPECT_EQ(boxOf(*many->lookup(".chart-legend")), "38.5,225 223x70");
    EXPECT_EQ(boxOf(*right->lookup(".chart-legend")), "317,136 78x28");
    EXPECT_EQ(boxOf(*right->lookup(".chart-title")), "5,5 35x290");
    EXPECT_EQ(boxOf(*right->lookup(".chart-content")), "40,5 277x290");
    const auto name = sides->getYAxis()->lookup(".axis-label");
    EXPECT_EQ(boxOf(*name), "32,0 227x20");
    EXPECT_EQ(name->getBoundsInParent().getMinX(), 32);
    EXPECT_EQ(name->getBoundsInParent().getWidth(), 20);
    EXPECT_EQ(name->getBoundsInParent().getHeight(), 227);
}

// tools/javafx-probes/LegendSymbolLab: the symbols of legend items have the size of their kind of chart.
TEST_F(ChartTest, LegendSymbolsLikeJavaFX)
{
    const auto symbol = [](const std::shared_ptr<Chart>& chart) {
        const auto item = std::dynamic_pointer_cast<scene::control::Label>(chart->lookup(".chart-legend-item"));
        const auto* g = dynamic_cast<scene::layout::Region*>(item->getGraphic().get());
        return std::format("{}x{} item {}", g->getWidth(), g->getHeight(), item->getWidth());
    };
    auto lines = std::make_shared<LineChart<double, double>>(axis(), axis());
    lines->getData().add(line("China", {{1, 1}}));
    auto areas = std::make_shared<AreaChart<double, double>>(axis(), axis());
    areas->getData().add(line("China", {{1, 1}}));
    auto bubbles = std::make_shared<BubbleChart<double, double>>(axis(), axis());
    bubbles->getData().add(line("China", {{1, 1}}));
    auto bars = std::make_shared<BarChart<std::string, double>>(std::make_shared<CategoryAxis>(), axis());
    bars->getData().add(names("China", {{"a", 1}}));
    auto pie = std::make_shared<PieChart>();
    pie->getData().add(std::make_shared<PieChart::Data>("China", 1));
    auto root = std::make_shared<scene::layout::VBox>();
    for (const auto& c : std::initializer_list<std::shared_ptr<Chart>>{lines, areas, bubbles, bars, pie})
    {
        c->setPrefSize(250, 150);
        root->getChildren().add(c);
    }
    show(root, 300, 800);
    EXPECT_EQ(symbol(lines), "10x10 item 52");
    EXPECT_EQ(symbol(areas), "12x12 item 54");
    EXPECT_EQ(symbol(bubbles), "16x16 item 58");
    EXPECT_EQ(symbol(bars), "16x16 item 58");
    EXPECT_EQ(symbol(pie), "16x16 item 58");
}

// tools/javafx-probes/PieLayoutLab and PieRadiusLab: the radius of a pie, the places of its names and their lines.
TEST_F(ChartTest, PiesLikeJavaFX)
{
    const auto make = [](double start, std::vector<std::pair<std::string, double>> values) {
        auto chart = std::make_shared<PieChart>();
        chart->setLegendVisible(false);
        chart->setPrefSize(500, 400);
        chart->setStartAngle(start);
        for (const auto& [name, value] : values)
            chart->getData().add(std::make_shared<PieChart::Data>(name, value));
        return chart;
    };
    const std::vector<std::pair<std::string, double>> book{{"L0", 1275}, {"L1", 1017}, {"L2", 172}, {"L3", 59}, {"L4", 285}};
    const std::pair<std::shared_ptr<PieChart>, double> cases[] = {{make(0, book), 155.59133143833398}, {make(45, book), 152.06666683473514}, {make(90, book), 153.00812075330873},
                                                                  {make(135, book), 155.97090821264177}, {make(270, book), 158.7878675099862}, {make(90, {{"a", 1}, {"b", 1}}), 172},
                                                                  {make(0, {{"a", 1}, {"b", 1}, {"c", 1}}), 154.67949192431124}};
    auto root = std::make_shared<scene::layout::VBox>();
    for (const auto& c : cases)
        root->getChildren().add(std::make_shared<scene::Group>(c.first));
    show(root, 600, 3000);
    for (const auto& [chart, radius] : cases)
    {
        // The slices are arcs around the middle of the content (245, 195 here); the first name's line starts on the arc.
        const auto lines = std::dynamic_pointer_cast<scene::shape::Path>(chart->lookup(".chart-pie-label-line"));
        ASSERT_NE(lines, nullptr);
        const auto* start = dynamic_cast<const scene::shape::MoveTo*>(lines->getElements()[0].get());
        ASSERT_NE(start, nullptr);
        EXPECT_NEAR(std::hypot(start->getX() - 245, start->getY() - 195), radius, 1e-6) << radius;
        EXPECT_EQ(lines->getElements().size() % 8, 0u); // a line and a ring of four arcs for every name
    }
    // The names of the book's pie at its start angle 0: 6 from their lines, on the middle of their height.
    const auto& first = cases[0].first;
    std::string places;
    for (const auto& node : std::dynamic_pointer_cast<scene::Parent>(first->lookup(".chart-content"))->getChildrenUnmodifiable())
        if (const auto* text = dynamic_cast<const scene::text::Text*>(node.get()))
            places += std::format("{}@{:.2f} ", text->getText(), text->getLayoutX());
    EXPECT_EQ(places, "L0@276.25 L1@107.49 L2@351.39 L3@384.88 L4@417.74 ");
}

// tools/javafx-probes/AxisFromLowerLab, AxisEndLab and AxisMinorLab: the marks start at the lower bound and add the unit.
TEST_F(ChartTest, MarksCountFromTheLowerBoundLikeJavaFX)
{
    const auto values = [](NumberAxis& a) {
        std::vector<double> seen;
        for (const auto& mark : a.getTickMarks())
            seen.push_back(mark.getValue());
        return seen;
    };
    const auto minorMarks = [](NumberAxis& a) {
        for (const auto& node : a.getChildrenUnmodifiable())
            if (auto* path = dynamic_cast<scene::shape::Path*>(node.get()); path && path->getStyleClass().contains("axis-minor-tick-mark"))
                return static_cast<std::size_t>(path->getElements().size()) / 2;
        return std::size_t{0};
    };
    struct Case
    {
        double lower, upper, unit;
        int minorCount;
        std::vector<double> marks;
        std::size_t minors; ///< as many as JavaFX draws (AxisMinorLab, AxisMinor2Lab)
    };
    const Case cases[] = {
        {10, 200, 25, 5, {10, 35, 60, 85, 110, 135, 160, 185, 200}, 30},
        {0.2, 2.0, 0.2, 4, {0.2, 0.4, 0.6000000000000001, 0.8, 1.0, 1.2, 1.4, 1.5999999999999999, 1.7999999999999998, 2.0}, 28},
        {-7, 13, 5, 5, {-7, -2, 3, 8, 13}, 16},
        {0, 100, 30, 3, {0, 30, 60, 90, 100}, 6},
        {0, 1.0, 0.1, 4, {0, 0.1, 0.2, 0.30000000000000004, 0.4, 0.5, 0.6, 0.7, 0.7999999999999999, 0.8999999999999999, 1.0}, 31},
        {0, 1.0, 0.1, 2, {0, 0.1, 0.2, 0.30000000000000004, 0.4, 0.5, 0.6, 0.7, 0.7999999999999999, 0.8999999999999999, 1.0}, 11},
        {0.2, 2.0, 0.2, 2, {0.2, 0.4, 0.6000000000000001, 0.8, 1.0, 1.2, 1.4, 1.5999999999999999, 1.7999999999999998, 2.0}, 10},
        {0.3, 3.0, 0.3, 3, {0.3, 0.6, 0.8999999999999999, 1.2, 1.5, 1.8, 2.1, 2.4, 2.6999999999999997, 3.0}, 18},
        {0.1, 1.1, 0.1, 4, {0.1, 0.2, 0.30000000000000004, 0.4, 0.5, 0.6, 0.7, 0.7999999999999999, 0.8999999999999999, 0.9999999999999999, 1.1}, 999},
        {0.7, 7.0, 0.7, 1, {0.7, 1.4, 2.0999999999999996, 2.8, 3.5, 4.2, 4.9, 5.6000000000000005, 6.300000000000001, 7.0}, 999},
        {1, 2, 0.4, 4, {1, 1.4, 1.7999999999999998, 2}, 7},
        {0, 1 + 1e-12, 0.25, 5, {0, 0.25, 0.5, 0.75, 1.0, 1 + 1e-12}, 999}, // JavaFX 16: it leaves out 0.49999999999999994
    };
    for (const auto& c : cases)
    {
        NumberAxis a(c.lower, c.upper, c.unit);
        a.setMinorTickCount(c.minorCount);
        a.resize(500, 30);
        a.layout();
        EXPECT_EQ(values(a), c.marks) << c.lower << ".." << c.upper;
        if (c.minors != 999) // 999: not counted in JavaFX, or one sum short of a major mark by a rounding error
        {
            EXPECT_EQ(minorMarks(a), c.minors) << c.lower << ".." << c.upper;
        }
    }
}

// Bars and bubbles take their colours from -fx-bar-fill and -fx-bubble-fill, which a style sheet can set for a series, as
// Ensemble8's Bubble Chart does in JavaFX (red and blue at 70 %).
TEST_F(ChartTest, BarsAndBubblesTakeTheFillsAStyleSheetGivesThem)
{
    using Bars = BarChart<std::string, double>;
    using Bubbles = BubbleChart<double, double>;
    auto bars = std::make_shared<Bars>(std::make_shared<CategoryAxis>(), std::make_shared<NumberAxis>());
    auto barSeries = std::make_shared<Bars::Series>();
    barSeries->getData().add(std::make_shared<Bars::Data>("a", 3.0));
    bars->getData().add(barSeries);
    auto bubbles = std::make_shared<Bubbles>(std::make_shared<NumberAxis>(), std::make_shared<NumberAxis>());
    auto bubbleSeries = std::make_shared<Bubbles::Series>();
    bubbleSeries->getData().add(std::make_shared<Bubbles::Data>(1.0, 2.0, std::any(3.0)));
    bubbles->getData().add(bubbleSeries);
    auto box = std::make_shared<scene::layout::HBox>(bars, bubbles);
    box->getStylesheets().add("data:text/css,.default-color0.chart-bar { -fx-bar-fill: #00ff00; } .default-color0.chart-bubble { -fx-bubble-fill: #ff0000b3; }");
    show(box, 800, 400);
    frame();
    const auto fill = [](const scene::NodePtr& node) {
        const auto& background = static_cast<scene::layout::Region&>(*node).getBackground();
        return background.getFills().size() == 2 ? background.getFills()[1].getFill().toString() : std::string("none");
    };
    EXPECT_EQ(fill(barSeries->getData().get(0)->getNode()), "0x00ff00ff");
    EXPECT_EQ(fill(bubbleSeries->getData().get(0)->getNode()), "0xff0000b3");
}

namespace
{
    /// A chart of its own as JavaFX's subclasses of XYChart make them (Ensemble8's Candle Stick Chart): it makes the
    /// nodes of its series and items in the protected hooks, lays them out itself and gives the axes its own ranges.
    class OwnChart final : public XYChart<double, double>
    {
    public:
        OwnChart() : XYChart(std::make_shared<NumberAxis>(), std::make_shared<NumberAxis>()) {}
        std::vector<std::string> calls;
        [[nodiscard]] std::vector<scene::NodePtr> children() { return getPlotChildren().asVector(); }

    protected:
        void seriesAdded(Series& series, int seriesIndex) override
        {
            calls.push_back(std::format("seriesAdded {} {}", series.getName(), seriesIndex));
            for (const auto& item : series.getData())
            {
                item->setNode(std::make_shared<scene::layout::Region>());
                getPlotChildren().add(item->getNode());
            }
            auto line = std::make_shared<scene::shape::Path>();
            series.setNode(line);
            getPlotChildren().add(line);
        }
        void seriesRemoved(Series& series) override
        {
            calls.push_back("seriesRemoved " + series.getName());
            for (const auto& item : series.getData())
                getPlotChildren().remove(item->getNode());
            getPlotChildren().remove(series.getNode());
        }
        void dataItemAdded(Series& series, int itemIndex, Data& item) override
        {
            calls.push_back(std::format("dataItemAdded {} {}", series.getName(), itemIndex));
            item.setNode(std::make_shared<scene::layout::Region>());
            getPlotChildren().add(item.getNode());
            series.getNode()->toFront();
        }
        void dataItemRemoved(Data& item, Series& series) override
        {
            calls.push_back(std::format("dataItemRemoved {} {}", item.getXValue(), series.getName()));
            getPlotChildren().remove(item.getNode());
        }
        void dataItemChanged(Data& item) override { calls.push_back(std::format("dataItemChanged {}", item.getXValue())); }
        void layoutPlotChildren() override
        {
            for (const auto& series : getDisplayedSeriesIterator())
                for (const auto& item : getDisplayedDataIterator(*series))
                    item->getNode()->resizeRelocate(getXAxis()->getDisplayPosition(getCurrentDisplayedXValue(*item)), getYAxis()->getDisplayPosition(getCurrentDisplayedYValue(*item)), 4, 4);
        }
        void updateAxisRange() override
        {
            // the highs of the items, kept in their extra values, belong into the range too
            std::vector<double> xs, ys;
            for (const auto& series : getData())
                for (const auto& item : series->getData())
                {
                    xs.push_back(item->getXValue());
                    ys.push_back(item->getYValue());
                    if (const auto* high = std::any_cast<double>(&item->getExtraValue()))
                        ys.push_back(*high);
                }
            getXAxis()->invalidateRange(xs);
            getYAxis()->invalidateRange(ys);
        }
    };
}

// A subclass of XYChart learns of added and removed series and items, and of changed items, as JavaFX's do through the
// protected seriesAdded(), dataItemAdded() and the others; its nodes and their order are its own; its ranges too.
TEST_F(ChartTest, AChartOfItsOwnMakesItsNodesInTheHooksLikeJavaFX)
{
    auto chart = std::make_shared<OwnChart>();
    auto series = std::make_shared<OwnChart::Series>();
    series->setName("s");
    series->getData().addAll(std::make_shared<OwnChart::Data>(1.0, 2.0, std::any(10.0)), std::make_shared<OwnChart::Data>(2.0, 3.0, std::any(40.0)));
    chart->getData().add(series);
    show(chart, 400, 300);
    frame();
    EXPECT_EQ(chart->calls, (std::vector<std::string>{"seriesAdded s 0"}));
    auto children = chart->children();
    ASSERT_EQ(children.size(), 3U);
    EXPECT_EQ(children[2], series->getNode()); // last, as the subclass added it
    EXPECT_FALSE(children[0]->getStyleClass().contains("chart-symbol")); // the base styles nothing of its own
    EXPECT_GE(static_cast<NumberAxis&>(*chart->getYAxis()).getUpperBound(), 40.0); // its own range, with the extra values
    // its layout: the node of an item where the axes put its values
    const auto& first = series->getData().get(0)->getNode();
    EXPECT_DOUBLE_EQ(first->getLayoutX(), chart->getXAxis()->getDisplayPosition(1.0));

    chart->calls.clear();
    series->getData().add(std::make_shared<OwnChart::Data>(3.0, 1.0));
    frame();
    EXPECT_EQ(chart->calls, (std::vector<std::string>{"dataItemAdded s 2"}));
    children = chart->children();
    ASSERT_EQ(children.size(), 4U);
    EXPECT_EQ(children.back(), series->getNode()); // brought to the front by the subclass

    chart->calls.clear();
    series->getData().get(0)->setYValue(5);
    series->getData().removeAt(1);
    frame();
    EXPECT_EQ(chart->calls, (std::vector<std::string>{"dataItemChanged 1", "dataItemRemoved 2 s"}));
    EXPECT_EQ(chart->children().size(), 3U);

    chart->calls.clear();
    chart->getData().clear();
    frame();
    EXPECT_EQ(chart->calls, (std::vector<std::string>{"seriesRemoved s"}));
    EXPECT_TRUE(chart->children().empty());
}

// The paths of an area chart are made as in JavaFX (tools/javafx-probes/AreaPathLab-fx.txt), which Ensemble8's curve-fitted
// chart relies on: the fill moves to the zero below the first point, draws to every point and down to the zero below the last
// and closes; the line moves to the first point and draws to every point, the first again.
TEST_F(ChartTest, AreaPathsAreMadeLikeJavaFX)
{
    auto chart = std::make_shared<AreaChart<double, double>>(std::make_shared<NumberAxis>(0, 10, 1), std::make_shared<NumberAxis>(0, 100, 10));
    auto series = std::make_shared<AreaChart<double, double>::Series>();
    for (const auto& [x, y] : std::vector<std::pair<double, double>>{{8, 20}, {1, 50}, {4, 80}}) // not sorted
        series->getData().add(std::make_shared<AreaChart<double, double>::Data>(x, y));
    chart->getData().add(series);
    show(chart, 300, 200);
    frame();
    const auto& group = static_cast<scene::Group&>(*series->getNode());
    const auto text = [](const scene::NodePtr& node) {
        std::string result;
        for (const auto& element : static_cast<scene::shape::Path&>(*node).getElements())
            result += element->toString().substr(0, element->toString().find('[')) + " ";
        return result;
    };
    const auto& fill = group.getChildrenUnmodifiable().get(0);
    const auto& line = group.getChildrenUnmodifiable().get(1);
    EXPECT_TRUE(fill->getStyleClass().contains("chart-series-area-fill"));
    EXPECT_TRUE(line->getStyleClass().contains("chart-series-area-line"));
    EXPECT_EQ(text(fill), "MoveTo LineTo LineTo LineTo LineTo ClosePath ");
    EXPECT_EQ(text(line), "MoveTo LineTo LineTo LineTo ");
    const auto& f = static_cast<scene::shape::Path&>(*fill).getElements();
    const auto& l = static_cast<scene::shape::Path&>(*line).getElements();
    const auto& yAxis = *chart->getYAxis();
    const auto& xAxis = *chart->getXAxis();
    const auto& start = static_cast<scene::shape::MoveTo&>(*f.get(0));
    EXPECT_DOUBLE_EQ(start.getX(), xAxis.getDisplayPosition(1));
    EXPECT_DOUBLE_EQ(start.getY(), yAxis.getDisplayPosition(0));
    EXPECT_DOUBLE_EQ(static_cast<scene::shape::LineTo&>(*f.get(1)).getY(), yAxis.getDisplayPosition(50));
    EXPECT_DOUBLE_EQ(static_cast<scene::shape::LineTo&>(*f.get(3)).getX(), xAxis.getDisplayPosition(8)); // sorted by x
    EXPECT_DOUBLE_EQ(static_cast<scene::shape::LineTo&>(*f.get(4)).getX(), xAxis.getDisplayPosition(8));
    EXPECT_DOUBLE_EQ(static_cast<scene::shape::LineTo&>(*f.get(4)).getY(), yAxis.getDisplayPosition(0));
    const auto& first = static_cast<scene::shape::MoveTo&>(*l.get(0));
    const auto& again = static_cast<scene::shape::LineTo&>(*l.get(1));
    EXPECT_DOUBLE_EQ(first.getX(), again.getX());
    EXPECT_DOUBLE_EQ(first.getY(), again.getY());
}

namespace
{
    class AnimatingChart final : public XYChart<double, double>
    {
    public:
        AnimatingChart() : XYChart(std::make_shared<NumberAxis>(), std::make_shared<NumberAxis>()) {}
        using XYChart::shouldAnimate;

    protected:
        void layoutPlotChildren() override {}
    };
}

// shouldAnimate() of JavaFX: animated, and shown in a showing window with all parents visible.
TEST_F(ChartTest, AChartShouldAnimateWhenAnimatedAndShown)
{
    auto chart = std::make_shared<AnimatingChart>();
    EXPECT_TRUE(chart->getAnimated());
    EXPECT_FALSE(chart->shouldAnimate()); // in no scene
    auto box = std::make_shared<scene::layout::VBox>(chart);
    show(box, 300, 200);
    EXPECT_TRUE(chart->shouldAnimate());
    box->setVisible(false);
    EXPECT_FALSE(chart->shouldAnimate());
    box->setVisible(true);
    chart->setAnimated(false);
    EXPECT_FALSE(chart->shouldAnimate());
    chart->setAnimated(true);
    stage.hide();
    EXPECT_FALSE(chart->shouldAnimate());
}

// What the plot draws ends at the plot background, a unit larger to the right and below, as in JavaFX
// (tools/javafx-probes/PlotClipLab-fx.txt): symbols at the edges are cut in half, a curve does not reach beyond.
TEST_F(ChartTest, ThePlotIsCutOffAtItsBackgroundLikeJavaFX)
{
    auto chart = std::make_shared<LineChart<double, double>>(std::make_shared<NumberAxis>(0, 10, 1), std::make_shared<NumberAxis>(0, 100, 10));
    auto series = std::make_shared<LineChart<double, double>::Series>();
    series->getData().addAll(std::make_shared<LineChart<double, double>::Data>(0, 100), std::make_shared<LineChart<double, double>::Data>(10, 0));
    chart->getData().add(series);
    show(chart, 400, 300);
    frame();
    const auto background = chart->lookup(".chart-plot-background");
    const auto content = chart->lookup(".plot-content");
    ASSERT_TRUE(background && content && content->getClip());
    const auto& clip = static_cast<scene::shape::Rectangle&>(*content->getClip());
    EXPECT_DOUBLE_EQ(content->getLayoutX(), background->getLayoutX());
    EXPECT_DOUBLE_EQ(content->getLayoutY(), background->getLayoutY());
    EXPECT_DOUBLE_EQ(clip.getX(), 0);
    EXPECT_DOUBLE_EQ(clip.getY(), 0);
    EXPECT_DOUBLE_EQ(clip.getWidth(), background->getLayoutBounds().getWidth() + 1);
    EXPECT_DOUBLE_EQ(clip.getHeight(), background->getLayoutBounds().getHeight() + 1);
}

// The fill of an area is translucent by its colour and has the opacity 1, as in JavaFX (tools/javafx-probes/AreaFillLab-fx.txt),
// so that a style sheet that gives it a fill of its own gets that fill whole (Ensemble8's curve-fitted chart); its line is 1 wide.
TEST_F(ChartTest, AreaFillsAreTranslucentByTheirColourLikeJavaFX)
{
    const auto make = [] {
        auto chart = std::make_shared<AreaChart<double, double>>(std::make_shared<NumberAxis>(), std::make_shared<NumberAxis>());
        for (int i = 0; i < 2; ++i)
        {
            auto series = std::make_shared<AreaChart<double, double>::Series>();
            series->getData().addAll(std::make_shared<AreaChart<double, double>::Data>(1, 10 + i), std::make_shared<AreaChart<double, double>::Data>(2, 20 + i));
            chart->getData().add(series);
        }
        return chart;
    };
    const auto parts = [](const AreaChart<double, double>& chart, int i) {
        const auto& group = static_cast<scene::Group&>(*chart.getData().get(i)->getNode());
        return std::pair{std::static_pointer_cast<scene::shape::Path>(group.getChildrenUnmodifiable().get(0)),
                         std::static_pointer_cast<scene::shape::Path>(group.getChildrenUnmodifiable().get(1))};
    };
    auto chart = make();
    show(chart, 400, 300);
    frame();
    for (int i = 0; i < 2; ++i)
    {
        const auto [fill, line] = parts(*chart, i);
        EXPECT_EQ(fill->getOpacity(), 1);
        ASSERT_NE(fill->getFill().asColor(), nullptr);
        EXPECT_NEAR(fill->getFill().asColor()->getOpacity(), 0.3, 0.01);
        EXPECT_TRUE(fill->getStroke().isNull());
        EXPECT_EQ(line->getStrokeWidth(), 1);
    }
    auto styled = make();
    styled->getStylesheets().add("data:text/css,.chart-series-area-fill { -fx-fill: white; }");
    show(styled, 400, 300);
    frame();
    const auto [fill, line] = parts(*styled, 0);
    EXPECT_EQ(fill->getOpacity(), 1);
    ASSERT_NE(fill->getFill().asColor(), nullptr);
    EXPECT_EQ(*fill->getFill().asColor(), scene::paint::Color::WHITE);
}

// The symbol of a series in the legend: bare for a chart of its own, with the classes of the series for a line or scatter
// chart, as in JavaFX (tools/javafx-probes/CustomLegendLab-fx.txt).
TEST_F(ChartTest, TheLegendSymbolOfAChartOfItsOwnIsBareLikeJavaFX)
{
    const auto symbolOf = [this](const std::shared_ptr<XYChart<double, double>>& chart) {
        auto series = std::make_shared<XYChart<double, double>::Series>();
        series->getData().add(std::make_shared<XYChart<double, double>::Data>(1, 2));
        chart->getData().add(series);
        show(chart, 400, 300);
        frame();
        const auto item = std::dynamic_pointer_cast<scene::control::Label>(chart->lookup(".chart-legend-item"));
        std::string classes;
        if (item && item->getGraphic())
            for (const auto& name : item->getGraphic()->getStyleClass())
                classes += name + " ";
        return classes;
    };
    EXPECT_EQ(symbolOf(std::make_shared<OwnChart>()), "chart-legend-item-symbol ");
    EXPECT_EQ(symbolOf(std::make_shared<LineChart<double, double>>(std::make_shared<NumberAxis>(), std::make_shared<NumberAxis>())),
              "chart-legend-item-symbol chart-line-symbol series0 default-color0 ");
    EXPECT_EQ(symbolOf(std::make_shared<ScatterChart<double, double>>(std::make_shared<NumberAxis>(), std::make_shared<NumberAxis>())),
              "chart-legend-item-symbol chart-symbol series0 default-color0 ");
}

// The size of the legend with one series, as in JavaFX (tools/javafx-probes/CustomLegendLab-fx.txt): 12 by 28 for a chart of its
// own and a series without a name, 55 by 28 with the name "Prices", 22 by 28 for a line chart.
TEST_F(ChartTest, TheLegendOfOneSeriesHasTheSizeOfJavaFX)
{
    const auto legendOf = [this](const std::shared_ptr<XYChart<double, double>>& chart, const std::string& name) {
        auto series = std::make_shared<XYChart<double, double>::Series>();
        series->setName(name);
        series->getData().add(std::make_shared<XYChart<double, double>::Data>(1, 2));
        chart->getData().add(series);
        show(chart, 500, 400);
        frame();
        const auto legend = chart->lookup(".chart-legend");
        return legend ? std::format("{}x{}", legend->getLayoutBounds().getWidth(), legend->getLayoutBounds().getHeight()) : std::string("none");
    };
    EXPECT_EQ(legendOf(std::make_shared<OwnChart>(), ""), "12x28");
    EXPECT_EQ(legendOf(std::make_shared<OwnChart>(), "Prices"), "55x28");
    EXPECT_EQ(legendOf(std::make_shared<LineChart<double, double>>(std::make_shared<NumberAxis>(), std::make_shared<NumberAxis>()), ""), "22x28");
}

// JavaFX 21, tools/javafx-probes/AreaPathLab-fx.txt: where the range of the axis does not hold zero, the fill still goes down
// (or up) to the place of zero beyond the plot; the clip of the plot cuts it off.
TEST_F(ChartTest, AreaFillGoesToZeroBeyondTheRangeLikeJavaFX)
{
    const auto make = [](double lower, double upper, std::vector<std::pair<double, double>> points) {
        auto chart = std::make_shared<AreaChart<double, double>>(std::make_shared<NumberAxis>(0, 10, 1), std::make_shared<NumberAxis>(lower, upper, 10));
        auto series = std::make_shared<AreaChart<double, double>::Series>();
        for (const auto& [x, y] : points)
            series->getData().add(std::make_shared<AreaChart<double, double>::Data>(x, y));
        chart->getData().add(series);
        chart->setPrefSize(300, 200);
        return std::pair{chart, series};
    };
    const auto above = make(20, 100, {{1, 50}, {4, 80}});
    const auto below = make(-100, -10, {{1, -50}, {4, -80}});
    show(std::make_shared<scene::layout::VBox>(above.first, below.first), 300, 400);
    frame();
    const auto fill = [](const std::shared_ptr<AreaChart<double, double>::Series>& series) {
        std::string result;
        const auto& group = static_cast<scene::Group&>(*series->getNode());
        for (const auto& element : static_cast<scene::shape::Path&>(*group.getChildrenUnmodifiable().get(0)).getElements())
        {
            if (const auto* move = dynamic_cast<const scene::shape::MoveTo*>(element.get()))
                result += std::format("M{:.2f},{:.2f} ", move->getX(), move->getY());
            else if (const auto* line = dynamic_cast<const scene::shape::LineTo*>(element.get()))
                result += std::format("L{:.2f},{:.2f} ", line->getX(), line->getY());
            else
                result += "Z";
        }
        return result;
    };
    EXPECT_EQ(fill(above.second), "M23.90,148.75 L23.90,74.38 L95.60,29.75 L95.60,148.75 Z");
    EXPECT_EQ(fill(below.second), "M23.50,-13.22 L23.50,52.89 L94.00,92.56 L94.00,-13.22 Z");
}

// JavaFX 21, tools/javafx-probes/StackedAreaPathLab-fx.txt: the fill of a stacked series goes along its top, with an edge up
// from the top of those below at its first point and down at its last, and back along the top of those below; its line draws
// only between its own points; where the range does not hold zero the series stand on the bound nearest to it.
TEST_F(ChartTest, StackedAreaPathsAreMadeLikeJavaFX)
{
    using Chart = StackedAreaChart<double, double>;
    const auto make = [](double lower, double upper, std::vector<std::vector<std::pair<double, double>>> data) {
        auto chart = std::make_shared<Chart>(std::make_shared<NumberAxis>(0, 10, 1), std::make_shared<NumberAxis>(lower, upper, 10));
        chart->setAnimated(false);
        chart->setPrefSize(300, 200);
        for (const auto& points : data)
        {
            auto series = std::make_shared<Chart::Series>();
            for (const auto& [x, y] : points)
                series->getData().add(std::make_shared<Chart::Data>(x, y));
            chart->getData().add(series);
        }
        return chart;
    };
    const auto same = make(0, 100, {{{1, 20}, {4, 30}, {8, 10}}, {{1, 10}, {4, 20}, {8, 30}}});
    const auto apart = make(0, 100, {{{1, 20}, {8, 10}}, {{2, 10}, {4, 20}, {6, 30}}});
    const auto above = make(20, 100, {{{1, 50}, {4, 80}}});
    const auto inside = make(0, 100, {{{1, 10}, {3, 20}, {5, 10}, {7, 20}, {9, 10}}, {{2, 10}, {4, 20}, {6, 10}}, {{4, 5}, {8, 15}}});
    const auto negative = make(-100, -10, {{{1, -50}, {4, -80}}});
    show(std::make_shared<scene::layout::VBox>(same, apart, above, inside, negative), 300, 1000);
    frame();
    const auto paths = [](const std::shared_ptr<Chart>& chart, int index) {
        std::string result;
        const auto& group = static_cast<scene::Group&>(*chart->getData().get(index)->getNode());
        for (int child : {0, 1})
        {
            for (const auto& element : static_cast<scene::shape::Path&>(*group.getChildrenUnmodifiable().get(child)).getElements())
            {
                if (const auto* move = dynamic_cast<const scene::shape::MoveTo*>(element.get()))
                    result += std::format("M{:.2f},{:.2f} ", move->getX() + 1e-6, move->getY() + 1e-6);
                else if (const auto* line = dynamic_cast<const scene::shape::LineTo*>(element.get()))
                    result += std::format("L{:.2f},{:.2f} ", line->getX() + 1e-6, line->getY() + 1e-6);
                else
                    result += "Z";
            }
            result += child == 0 ? "| " : "";
        }
        return result;
    };
    EXPECT_EQ(paths(same, 0), "M23.90,119.00 L23.90,119.00 L23.90,95.20 L95.60,83.30 L191.20,107.10 L191.20,119.00 Z| M23.90,119.00 M23.90,119.00 M23.90,95.20 L95.60,83.30 L191.20,107.10 M191.20,119.00 ");
    EXPECT_EQ(paths(same, 1), "M23.90,119.00 L23.90,119.00 L23.90,95.20 L23.90,83.30 L95.60,59.50 L191.20,71.40 L191.20,107.10 L191.20,119.00 L191.20,107.10 L95.60,83.30 L23.90,95.20 Z| M23.90,119.00 M23.90,119.00 M23.90,95.20 M23.90,83.30 L95.60,59.50 L191.20,71.40 M191.20,107.10 ");
    EXPECT_EQ(paths(apart, 0), "M23.90,119.00 L23.90,119.00 L23.90,95.20 L191.20,107.10 L191.20,119.00 Z| M23.90,119.00 M23.90,119.00 M23.90,95.20 L191.20,107.10 M191.20,119.00 ");
    EXPECT_EQ(paths(apart, 1), "M23.90,119.00 L23.90,119.00 L23.90,95.20 L47.80,96.90 L47.80,85.00 L95.60,76.50 L143.40,68.00 L143.40,103.70 L191.20,107.10 L191.20,119.00 L191.20,119.00 L191.20,107.10 L23.90,95.20 Z| M23.90,119.00 M23.90,119.00 M23.90,95.20 M47.80,96.90 M47.80,85.00 L95.60,76.50 L143.40,68.00 M143.40,103.70 M191.20,107.10 M191.20,119.00 ");
    EXPECT_EQ(paths(above, 0), "M23.90,119.00 L23.90,119.00 L23.90,74.38 L95.60,29.75 L95.60,119.00 Z| M23.90,119.00 M23.90,119.00 M23.90,74.38 L95.60,29.75 M95.60,119.00 ");
    EXPECT_EQ(paths(inside, 0), "M23.90,119.00 L23.90,119.00 L23.90,107.10 L71.70,95.20 L119.50,107.10 L167.30,95.20 L215.10,107.10 L215.10,119.00 Z| M23.90,119.00 M23.90,119.00 M23.90,107.10 L71.70,95.20 L119.50,107.10 L167.30,95.20 L215.10,107.10 M215.10,119.00 ");
    EXPECT_EQ(paths(inside, 1), "M23.90,119.00 L23.90,119.00 L23.90,107.10 L47.80,101.15 L47.80,89.25 L71.70,77.35 L95.60,77.35 L119.50,89.25 L143.40,89.25 L143.40,101.15 L167.30,95.20 L215.10,107.10 L215.10,119.00 L215.10,119.00 L215.10,107.10 L167.30,95.20 L119.50,107.10 L71.70,95.20 L23.90,107.10 Z| M23.90,119.00 M23.90,119.00 M23.90,107.10 M47.80,101.15 M47.80,89.25 L71.70,77.35 L95.60,77.35 L119.50,89.25 L143.40,89.25 M143.40,101.15 M167.30,95.20 M215.10,107.10 M215.10,119.00 ");
    EXPECT_EQ(paths(inside, 2), "M23.90,119.00 L23.90,119.00 L23.90,107.10 L47.80,101.15 L47.80,89.25 L71.70,77.35 L95.60,77.35 L95.60,71.40 L119.50,80.33 L143.40,77.35 L167.30,80.33 L191.20,83.30 L191.20,101.15 L215.10,107.10 L215.10,119.00 L215.10,119.00 L215.10,107.10 L167.30,95.20 L143.40,101.15 L143.40,89.25 L119.50,89.25 L95.60,77.35 L71.70,77.35 L47.80,89.25 L47.80,101.15 L23.90,107.10 Z| M23.90,119.00 M23.90,119.00 M23.90,107.10 M47.80,101.15 M47.80,89.25 M71.70,77.35 M95.60,77.35 M95.60,71.40 L119.50,80.33 L143.40,77.35 L167.30,80.33 L191.20,83.30 M191.20,101.15 M215.10,107.10 M215.10,119.00 ");
    EXPECT_EQ(paths(negative, 0), "M23.50,0.00 L23.50,0.00 L23.50,52.89 L94.00,92.56 L94.00,0.00 Z| M23.50,0.00 M23.50,0.00 M23.50,52.89 L94.00,92.56 M94.00,0.00 ");
}

// JavaFX 21, tools/javafx-probes/AxisTicksLab-fx.txt: the marks of a number axis whose bounds are not multiples of its unit, at a length
// of 135: after the lower bound a whole unit goes on from the next whole number, one that is not whole from the lower bound.
TEST_F(ChartTest, TicksOfUnalignedBoundsLikeJavaFX)
{
    const struct
    {
        const char* name;
        double lower, upper, unit;
        Side side;
    } cases[] = {{"left 2.5..7.5 by 2", 2.5, 7.5, 2, Side::LEFT},          {"left 0..10 by 2", 0, 10, 2, Side::LEFT},
                 {"left 1..10 by 3", 1, 10, 3, Side::LEFT},                {"left -3.5..3.5 by 2", -3.5, 3.5, 2, Side::LEFT},
                 {"left 2.5..7.5 by 1", 2.5, 7.5, 1, Side::LEFT},          {"left 0.5..10.5 by 5", 0.5, 10.5, 5, Side::LEFT},
                 {"left 2.25..3.5 by 0.5", 2.25, 3.5, 0.5, Side::LEFT},    {"left 1.5..9 by 2.5", 1.5, 9, 2.5, Side::LEFT},
                 {"bottom 2.5..7.5 by 2", 2.5, 7.5, 2, Side::BOTTOM},      {"bottom 0.3..1.1 by 0.25", 0.3, 1.1, 0.25, Side::BOTTOM}};
    std::string log;
    for (const auto& c : cases)
    {
        NumberAxis a(c.lower, c.upper, c.unit);
        a.setSide(c.side);
        c.side == Side::LEFT ? a.resize(40, 135) : a.resize(135, 30);
        a.layout();
        log += std::string(c.name) + " -> ";
        for (const auto& mark : a.getTickMarks())
            log += std::format(" {}@{:.1f}", cnaui::detail::javaText(mark.getValue()), std::floor(mark.getPosition() * 10 + 0.5) / 10); // %.1f of Java rounds halves up
        log += "\n";
    }
    EXPECT_EQ(log, R"(left 2.5..7.5 by 2 ->  2.5@135.0 3.0@121.5 5.0@67.5 7.0@13.5 7.5@0.0
left 0..10 by 2 ->  0.0@135.0 2.0@108.0 4.0@81.0 6.0@54.0 8.0@27.0 10.0@0.0
left 1..10 by 3 ->  1.0@135.0 4.0@90.0 7.0@45.0 10.0@0.0
left -3.5..3.5 by 2 ->  -3.5@135.0 -3.0@125.4 -1.0@86.8 1.0@48.2 3.0@9.6 3.5@0.0
left 2.5..7.5 by 1 ->  2.5@135.0 3.0@121.5 4.0@94.5 5.0@67.5 6.0@40.5 7.0@13.5 7.5@0.0
left 0.5..10.5 by 5 ->  0.5@135.0 1.0@128.3 6.0@60.8 10.5@0.0
left 2.25..3.5 by 0.5 ->  2.25@135.0 2.75@81.0 3.25@27.0 3.5@0.0
left 1.5..9 by 2.5 ->  1.5@135.0 4.0@90.0 6.5@45.0 9.0@0.0
bottom 2.5..7.5 by 2 ->  2.5@0.0 3.0@13.5 5.0@67.5 7.0@121.5 7.5@135.0
bottom 0.3..1.1 by 0.25 ->  0.3@0.0 0.55@42.2 0.8@84.4 1.05@126.6 1.1@135.0
)");
}
