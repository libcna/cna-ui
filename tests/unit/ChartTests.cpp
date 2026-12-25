// SPDX-License-Identifier: MIT
// The ranges, places and style classes were measured with JavaFX 21.
#include <array>
#include <cmath>
#include <format>
#include <functional>
#include <map>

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
