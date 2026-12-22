// SPDX-License-Identifier: MIT
// The charts. Their axes decide about the types of the values: a CategoryAxis has texts, a NumberAxis numbers.
#include "Types.hpp"

#include "CNAUI/reflect/TypeRegistry.hpp"
#include "CNAUI/scene/chart/AreaChart.hpp"
#include "CNAUI/scene/chart/BarChart.hpp"
#include "CNAUI/scene/chart/BubbleChart.hpp"
#include "CNAUI/scene/chart/CategoryAxis.hpp"
#include "CNAUI/scene/chart/LineChart.hpp"
#include "CNAUI/scene/chart/NumberAxis.hpp"
#include "CNAUI/scene/chart/PieChart.hpp"
#include "CNAUI/scene/chart/ScatterChart.hpp"
#include "CNAUI/scene/chart/StackedAreaChart.hpp"
#include "CNAUI/scene/chart/StackedBarChart.hpp"

#define P(name) .property(#name, [](auto& o) -> auto& { return o.name##Property(); })
#define L(name, Name) .list(#name, [](auto& o) -> auto& { return o.get##Name(); })

namespace cnaui::fxml
{
    using namespace scene::chart;
    using reflect::Arguments;
    using reflect::TypeBuilder;
    using reflect::TypeRegistry;
    using reflect::Value;

    namespace
    {
        const std::string PACKAGE = "javafx.scene.chart.";

        template <typename X, typename Y>
        void describeValues()
        {
            using Core = XYChart<X, Y>;
            using Data = typename Core::Data;
            using Series = typename Core::Series;
            auto data = TypeRegistry::add<Data>(PACKAGE + "XYChart.Data");
            for (const char* name : {"XValue", "xValue"})
                data.property(name, [](Data& o) -> auto& { return o.XValueProperty(); });
            for (const char* name : {"YValue", "yValue"})
                data.property(name, [](Data& o) -> auto& { return o.YValueProperty(); });
            data.property("node", [](Data& o) -> auto& { return o.nodeProperty(); });
            TypeRegistry::add<Series>(PACKAGE + "XYChart.Series") P(name) L(data, Data).template nested<Data>("XYChart.Data");
            TypeRegistry::add<Core>(PACKAGE + "XYChart").template base<XYChartCore>() L(data, Data).template nested<Series>("XYChart.Series").template nested<Data>("XYChart.Data");
        }

        /// A bar chart needs exactly one axis with categories, the others can also have two axes with numbers.
        template <template <typename, typename> class C>
        constexpr bool NEEDS_CATEGORIES = false;
        template <>
        constexpr bool NEEDS_CATEGORIES<BarChart> = true;
        template <>
        constexpr bool NEEDS_CATEGORIES<StackedBarChart> = true;

        /// The chart for the types of the axes, or nothing if C cannot have these.
        template <template <typename, typename> class C, typename X, typename Y>
        bool tryMake(const Arguments& a, Value& result)
        {
            const auto axis = []<typename T>(const Value& value, std::shared_ptr<Axis<T>>& target) {
                const auto* object = std::any_cast<reflect::Object>(&value);
                target = object != nullptr ? object->as<Axis<T>>() : nullptr;
                return target != nullptr;
            };
            std::shared_ptr<Axis<X>> x;
            std::shared_ptr<Axis<Y>> y;
            if (!axis(a.values.at("xAxis"), x) || !axis(a.values.at("yAxis"), y))
                return false;
            result = reflect::makeObject(std::make_shared<C<X, Y>>(std::move(x), std::move(y)));
            return true;
        }

        template <template <typename, typename> class C, typename X, typename Y, typename B, typename F>
        void describeOne(const std::string& name, const F& more)
        {
            auto builder = TypeRegistry::add<C<X, Y>>(PACKAGE + name);
            builder.template base<B>();
            more(builder);
            builder.constructor({"xAxis", "yAxis"}, [name](const Arguments& a) {
                Value result;
                if (!a.has("xAxis") || !a.has("yAxis"))
                    throw std::invalid_argument("A " + name + " needs an xAxis and a yAxis");
                bool made = tryMake<C, std::string, double>(a, result) || tryMake<C, double, std::string>(a, result);
                if constexpr (!NEEDS_CATEGORIES<C>)
                    made = made || tryMake<C, double, double>(a, result);
                if (!made)
                    throw std::invalid_argument("A " + name + " cannot have these axes");
                return result;
            });
        }
        /// @param more describes the properties that XYChart does not have.
        template <template <typename, typename> class C, template <typename, typename> class B = XYChart, typename F>
        void describe(const std::string& name, const F& more)
        {
            describeOne<C, double, std::string, B<double, std::string>>(name, more);
            if constexpr (!NEEDS_CATEGORIES<C>)
                describeOne<C, double, double, B<double, double>>(name, more);
            describeOne<C, std::string, double, B<std::string, double>>(name, more);
        }
        constexpr auto NOTHING = [](auto&) {};
    }

    void describeChartTypes()
    {
        TypeRegistry::add<AxisBase>(PACKAGE + "Axis").base<scene::layout::Region>() P(side) P(label) P(tickMarkVisible) P(tickLabelsVisible) P(tickLength) P(autoRanging) P(tickLabelFont)
            P(tickLabelFill) P(tickLabelGap) P(tickLabelRotation) P(animated);
        TypeRegistry::add<Axis<double>>(PACKAGE + "Axis").base<AxisBase>();
        TypeRegistry::add<Axis<std::string>>(PACKAGE + "Axis").base<AxisBase>();
        TypeRegistry::add<ValueAxis<double>>(PACKAGE + "ValueAxis").base<Axis<double>>() P(lowerBound) P(upperBound) P(minorTickCount) P(minorTickLength) P(minorTickVisible);
        TypeRegistry::add<NumberAxis>(PACKAGE + "NumberAxis").base<ValueAxis<double>>() P(forceZeroInRange) P(tickUnit);
        TypeRegistry::add<CategoryAxis>(PACKAGE + "CategoryAxis").base<Axis<std::string>>() P(startMargin) P(endMargin) P(gapStartAndEnd) L(categories, Categories);

        TypeRegistry::add<Chart>(PACKAGE + "Chart").base<scene::layout::Region>() P(title) P(titleSide) P(legendSide) P(legendVisible) P(animated);
        TypeRegistry::add<PieChart::Data>(PACKAGE + "PieChart.Data").constructor({"name", "pieValue"}, [](const Arguments& a) {
            return reflect::makeObject(std::make_shared<PieChart::Data>(a.get<std::string>("name"), a.get<double>("pieValue")));
        });
        TypeRegistry::add<PieChart>(PACKAGE + "PieChart").base<Chart>() L(data, Data) P(startAngle) P(clockwise) P(labelsVisible) P(labelLineLength).nested<PieChart::Data>("PieChart.Data");

        TypeRegistry::add<XYChartCore>(PACKAGE + "XYChart").base<Chart>() P(alternativeColumnFillVisible) P(alternativeRowFillVisible) P(verticalZeroLineVisible) P(horizontalZeroLineVisible)
            P(verticalGridLinesVisible) P(horizontalGridLinesVisible);
        describeValues<double, std::string>();
        describeValues<double, double>();
        describeValues<std::string, double>();
        describe<LineChart>("LineChart", [](auto& b) { b P(createSymbols) P(axisSortingPolicy); });
        describe<AreaChart>("AreaChart", [](auto& b) { b P(createSymbols); });
        describe<StackedAreaChart, AreaChart>("StackedAreaChart", NOTHING);
        describe<BarChart>("BarChart", [](auto& b) { b P(barGap) P(categoryGap); });
        describe<StackedBarChart, BarChart>("StackedBarChart", NOTHING);
        describe<ScatterChart>("ScatterChart", NOTHING);
        describe<BubbleChart>("BubbleChart", NOTHING);
    }
}
