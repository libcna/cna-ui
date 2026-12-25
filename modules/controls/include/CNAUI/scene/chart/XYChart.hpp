// SPDX-License-Identifier: MIT
#pragma once

#include <any>

#include "CNAUI/collections/FXCollections.hpp"
#include "CNAUI/scene/chart/Axis.hpp"
#include "CNAUI/scene/chart/Chart.hpp"
#include "CNAUI/scene/shape/Line.hpp"

namespace cnaui::scene::chart
{
    /// In which order the points of a line are connected.
    enum class SortingPolicy { NONE, X_AXIS, Y_AXIS };

    /// @internal The parts of XYChart that do not depend on the types of the values.
    class XYChartCore : public Chart
    {
    public:
        /// One point.
        class DataCore
        {
        public:
            virtual ~DataCore() = default;
            DataCore(const DataCore&) = delete;
            DataCore& operator=(const DataCore&) = delete;
            /// What shows the point: made by the chart, or set by the application before.
            [[nodiscard]] const NodePtr& getNode() const { return prepared().node_.get(); }
            void setNode(NodePtr node) { node_.set(std::move(node)); }
            [[nodiscard]] beans::property::Property<NodePtr>& nodeProperty() { return const_cast<DataCore&>(prepared()).node_; } // NOLINT(cppcoreguidelines-pro-type-const-cast)
            /// A number for the size of a bubble; of any use to the application elsewhere.
            CNAUI_PROPERTY(std::any, ExtraValue, extraValue)

        protected:
            DataCore() = default;
            void changed()
            {
                if (chart_ != nullptr)
                    chart_->itemChanged(*this);
            }

        private:
            friend class XYChartCore;
            [[nodiscard]] const DataCore& prepared() const
            {
                if (chart_ != nullptr)
                    chart_->synchronize();
                return *this;
            }
            [[nodiscard]] virtual double numeric(const AxisBase& axis, bool ofX) const = 0;
            css::OwnedProperty<NodePtr> node_{this, "node", nullptr, [this] {
                                                  if (chart_ != nullptr)
                                                      chart_->dataChanged();
                                              }};
            css::OwnedProperty<std::any> extraValue_{this, "extraValue", std::any(), [this] { changed(); }};
            XYChartCore* chart_ = nullptr;
            NodePtr made_;                     ///< the node, if the chart has made it
            std::vector<std::string> classes_; ///< those that the chart has given to the node
        };
        /// Points that belong together.
        class SeriesCore
        {
        public:
            virtual ~SeriesCore() = default;
            SeriesCore(const SeriesCore&) = delete;
            SeriesCore& operator=(const SeriesCore&) = delete;
            /// Shown in the legend.
            CNAUI_PROPERTY(std::string, Name, name)
            /// The line or area, or nullptr in charts that have none.
            [[nodiscard]] const NodePtr& getNode() const
            {
                if (chart_ != nullptr)
                    chart_->synchronize();
                return node_.get();
            }
            void setNode(NodePtr node) { node_.set(std::move(node)); }
            [[nodiscard]] beans::property::Property<NodePtr>& nodeProperty() { return node_; }

        protected:
            SeriesCore() = default;
            virtual void chartChanged() {}
            [[nodiscard]] XYChartCore* chart() const { return chart_; }
            void changed()
            {
                if (chart_ != nullptr)
                    chart_->dataChanged();
            }

        private:
            friend class XYChartCore;
            [[nodiscard]] virtual std::vector<std::shared_ptr<DataCore>> points() const = 0;
            void assignChart(XYChartCore* chart)
            {
                if (std::exchange(chart_, chart) != chart)
                    chartChanged();
            }
            css::OwnedProperty<std::string> name_{this, "name", "", [this] { changed(); }};
            css::OwnedProperty<NodePtr> node_{this, "node", nullptr, [this] { changed(); }};
            XYChartCore* chart_ = nullptr;
            NodePtr made_; ///< the node, if the chart has made it
        };

        CNAUI_BOOL_PROPERTY(AlternativeColumnFillVisible, alternativeColumnFillVisible)
        CNAUI_BOOL_PROPERTY(AlternativeRowFillVisible, alternativeRowFillVisible)
        CNAUI_BOOL_PROPERTY(VerticalZeroLineVisible, verticalZeroLineVisible)
        CNAUI_BOOL_PROPERTY(HorizontalZeroLineVisible, horizontalZeroLineVisible)
        [[nodiscard]] beans::property::Property<bool>& verticalGridLinesVisibleProperty() { return verticalGridLinesVisible_; }
        [[nodiscard]] bool getVerticalGridLinesVisible() const { return verticalGridLinesVisible_.get(); }
        [[nodiscard]] bool isVerticalGridLinesVisible() const { return verticalGridLinesVisible_.get(); }
        void setVerticalGridLinesVisible(bool visible) { verticalGridLinesVisible_.set(visible); }
        CNAUI_BOOL_PROPERTY(HorizontalGridLinesVisible, horizontalGridLinesVisible)

    protected:
        XYChartCore(std::shared_ptr<AxisBase> xAxis, std::shared_ptr<AxisBase> yAxis);
        ~XYChartCore() override;

        struct Point
        {
            double x, y; ///< numbers on the axes
            DataCore* data;
        };
        struct Shown
        {
            std::shared_ptr<SeriesCore> series;
            std::vector<std::shared_ptr<DataCore>> data;
        };
        [[nodiscard]] virtual std::vector<std::shared_ptr<SeriesCore>> allSeries() const = 0;
        /// What a chart of its own learns when it next lays out or is asked for a node: as JavaFX's seriesAdded() and the
        /// others, which the typed chart below offers.
        virtual void announceSeriesAdded(SeriesCore& series, int index) = 0;
        virtual void announceSeriesRemoved(SeriesCore& series) = 0;
        virtual void announceDataItemAdded(SeriesCore& series, int index, DataCore& item) = 0;
        virtual void announceDataItemRemoved(DataCore& item, SeriesCore& series) = 0;
        virtual void announceDataItemChanged(DataCore& item) = 0;
        /// Gives the values of the data to an axis.
        virtual void rangeFromData(bool ofX) = 0;
        /// Numbers for the range of an axis instead of the values themselves; empty: those.
        [[nodiscard]] virtual std::vector<double> rangeOf(bool ofX) const { return (void)ofX, std::vector<double>(); }
        /// The nodes for a series and its points; nullptr for none.
        [[nodiscard]] virtual NodePtr makeSeriesNode() const { return nullptr; }
        [[nodiscard]] virtual NodePtr makeSymbol() const;
        /// Whether the chart makes and styles the nodes of its data; a chart of its own makes them itself, as in JavaFX.
        [[nodiscard]] virtual bool hasSymbols() const { return false; }
        [[nodiscard]] virtual std::string symbolClass() const { return "chart-symbol"; }
        /// The style classes of the symbol of a series in the legend, before those of the series. A chart of its own has a bare
        /// symbol, without those of the series either, as in JavaFX (tools/javafx-probes/CustomLegendLab).
        [[nodiscard]] virtual std::vector<std::string> legendClasses() const { return {}; }
        /// Places the nodes of the data; the axes are ready.
        virtual void layoutPlotChildren() = 0;
        /// Gives the axes that find their ranges themselves the values of the data, before they are laid out.
        virtual void updateAxisRange();
        [[nodiscard]] collections::ObservableList<NodePtr>& getPlotChildren() { return plot_->getChildren(); }

        void dataChanged();
        void synchronize();
        void adopt(SeriesCore& series, bool mine);
        [[nodiscard]] const std::vector<Shown>& shown() const { return shown_; }
        [[nodiscard]] std::vector<Point> pointsOf(const Shown& series, SortingPolicy policy = SortingPolicy::NONE) const;
        [[nodiscard]] AxisBase& xBase() const { return *xAxis_; }
        [[nodiscard]] AxisBase& yBase() const { return *yAxis_; }
        /// Centers a node of its preferred size.
        static void center(Node& node, double x, double y);
        void layoutChartChildren(double top, double left, double width, double height) override;

    private:
        css::StyleableProperty<bool> alternativeColumnFillVisible_, alternativeRowFillVisible_, verticalZeroLineVisible_, horizontalZeroLineVisible_, verticalGridLinesVisible_,
            horizontalGridLinesVisible_;
        std::shared_ptr<AxisBase> xAxis_, yAxis_;
        std::shared_ptr<Region> background_;
        std::shared_ptr<shape::Path> columnFill_, rowFill_, verticalLines_, horizontalLines_;
        std::shared_ptr<shape::Line> verticalZero_, horizontalZero_;
        std::shared_ptr<Area> plot_;
        std::vector<Shown> shown_;
        std::vector<NodePtr> arranged_; ///< the plot's children as the chart last left them
        std::vector<NodePtr> managed_;  ///< the nodes of the series and data among them
        bool stale_ = true, synchronizing_ = false;
        void itemChanged(DataCore& item);
    };

    /// Base class of charts with two axes. For JavaFX's `Number` use double.
    ///
    ///     auto series = std::make_shared<XYChart<double, double>::Series>("Sales");
    ///     series->getData().add(std::make_shared<XYChart<double, double>::Data>(1, 23));
    template <typename X, typename Y>
    class XYChart : public XYChartCore
    {
    public:
        class Data : public DataCore
        {
        public:
            Data() = default;
            Data(X xValue, Y yValue, std::any extraValue = {})
            {
                setXValue(std::move(xValue));
                setYValue(std::move(yValue));
                this->setExtraValue(std::move(extraValue));
            }
            [[nodiscard]] beans::property::Property<X>& XValueProperty() { return xValue_; }
            [[nodiscard]] beans::property::Property<Y>& YValueProperty() { return yValue_; }
            [[nodiscard]] const X& getXValue() const { return xValue_.get(); }
            [[nodiscard]] const Y& getYValue() const { return yValue_.get(); }
            void setXValue(X value) { xValue_.set(std::move(value)); }
            void setYValue(Y value) { yValue_.set(std::move(value)); }

        private:
            [[nodiscard]] double numeric(const AxisBase& axis, bool ofX) const override
            {
                return ofX ? static_cast<const Axis<X>&>(axis).toNumericValue(getXValue()) : static_cast<const Axis<Y>&>(axis).toNumericValue(getYValue());
            }
            css::OwnedProperty<X> xValue_{this, "XValue", X(), [this] { this->changed(); }};
            css::OwnedProperty<Y> yValue_{this, "YValue", Y(), [this] { this->changed(); }};
        };
        using DataPtr = std::shared_ptr<Data>;
        using DataList = collections::ObservableList<DataPtr>;

        class Series : public SeriesCore
        {
        public:
            Series() : Series(std::make_shared<DataList>()) {}
            explicit Series(const std::string& name) : Series() { this->setName(name); }
            explicit Series(std::shared_ptr<DataList> data) { setData(std::move(data)); }
            Series(const std::string& name, std::shared_ptr<DataList> data) : Series(std::move(data)) { this->setName(name); }
            [[nodiscard]] beans::property::Property<std::shared_ptr<DataList>>& dataProperty() { return data_; }
            [[nodiscard]] DataList& getData() const { return *data_.get(); }
            void setData(std::shared_ptr<DataList> data) { data_.set(std::move(data)); }
            /// The chart that shows the series, or nullptr.
            [[nodiscard]] XYChart* getChart() const { return static_cast<XYChart*>(this->chart()); }
            [[nodiscard]] beans::property::ReadOnlyProperty<XYChart*>& chartProperty() { return chartProperty_; }

        private:
            [[nodiscard]] std::vector<std::shared_ptr<DataCore>> points() const override
            {
                const auto& data = data_.get();
                return data ? std::vector<std::shared_ptr<DataCore>>(data->begin(), data->end()) : std::vector<std::shared_ptr<DataCore>>();
            }
            void chartChanged() override { chartProperty_.store(getChart()); }
            css::StoredProperty<XYChart*> chartProperty_{this, "chart", nullptr};
            util::ScopedSubscription watch_;
            css::OwnedProperty<std::shared_ptr<DataList>> data_{this, "data", nullptr, [this] {
                                                                    watch_ = data_.get() ? util::ScopedSubscription(data_.get()->subscribe([this] { this->changed(); })) : util::ScopedSubscription();
                                                                    this->changed();
                                                                }};
        };
        using SeriesPtr = std::shared_ptr<Series>;
        using SeriesList = collections::ObservableList<SeriesPtr>;

        [[nodiscard]] const std::shared_ptr<Axis<X>>& getXAxis() const { return x_; }
        [[nodiscard]] const std::shared_ptr<Axis<Y>>& getYAxis() const { return y_; }
        [[nodiscard]] beans::property::Property<std::shared_ptr<SeriesList>>& dataProperty() { return data_; }
        [[nodiscard]] SeriesList& getData() const { return *data_.get(); }
        void setData(std::shared_ptr<SeriesList> data) { data_.set(std::move(data)); }

    protected:
        XYChart(std::shared_ptr<Axis<X>> xAxis, std::shared_ptr<Axis<Y>> yAxis, std::shared_ptr<SeriesList> data = nullptr) : XYChartCore(xAxis, yAxis), x_(std::move(xAxis)), y_(std::move(yAxis))
        {
            setData(data ? std::move(data) : std::make_shared<SeriesList>());
        }
        ~XYChart() override
        {
            for (const auto& series : list())
                this->adopt(*series, false);
        }

        /// A chart of its own makes the nodes of a series that was added to it, as in JavaFX. Called when the chart next
        /// lays out or is asked for a node; the data of the series come with it, dataItemAdded() is for those added later.
        virtual void seriesAdded(Series& series, int seriesIndex) { (void)series, (void)seriesIndex; }
        /// Takes away the nodes of a series that was removed. They leave the plot when this returns.
        virtual void seriesRemoved(Series& series) { (void)series; }
        /// Makes the node of an item added to a series that the chart shows.
        virtual void dataItemAdded(Series& series, int itemIndex, Data& item) { (void)series, (void)itemIndex, (void)item; }
        /// Takes away the node of an item that was removed. It leaves the plot when this returns.
        virtual void dataItemRemoved(Data& item, Series& series) { (void)item, (void)series; }
        /// Learns that the values of an item changed; the chart lays out again afterwards.
        virtual void dataItemChanged(Data& item) { (void)item; }

        /// The series the chart shows, in their order (JavaFX's iterator over them).
        [[nodiscard]] std::vector<SeriesPtr> getDisplayedSeriesIterator() const
        {
            std::vector<SeriesPtr> result;
            for (const auto& shown : this->shown())
                result.push_back(std::static_pointer_cast<Series>(shown.series));
            return result;
        }
        /// The items of a series that the chart shows, in their order (JavaFX's iterator over them).
        [[nodiscard]] std::vector<DataPtr> getDisplayedDataIterator(const Series& series) const
        {
            std::vector<DataPtr> result;
            for (const auto& shown : this->shown())
                if (shown.series.get() == &series)
                    for (const auto& point : shown.data)
                        result.push_back(std::static_pointer_cast<Data>(point));
            return result;
        }
        /// The values at which an item is drawn: its values, as CNAUI's charts do not move items over time.
        [[nodiscard]] X getCurrentDisplayedXValue(const Data& item) const { return item.getXValue(); }
        [[nodiscard]] Y getCurrentDisplayedYValue(const Data& item) const { return item.getYValue(); }
        [[nodiscard]] std::any getCurrentDisplayedExtraValue(const Data& item) const { return item.getExtraValue(); }

    private:
        void announceSeriesAdded(SeriesCore& series, int index) final { seriesAdded(static_cast<Series&>(series), index); }
        void announceSeriesRemoved(SeriesCore& series) final { seriesRemoved(static_cast<Series&>(series)); }
        void announceDataItemAdded(SeriesCore& series, int index, DataCore& item) final { dataItemAdded(static_cast<Series&>(series), index, static_cast<Data&>(item)); }
        void announceDataItemRemoved(DataCore& item, SeriesCore& series) final { dataItemRemoved(static_cast<Data&>(item), static_cast<Series&>(series)); }
        void announceDataItemChanged(DataCore& item) final { dataItemChanged(static_cast<Data&>(item)); }
        [[nodiscard]] std::vector<SeriesPtr> list() const { return data_.get() ? data_.get()->asVector() : std::vector<SeriesPtr>(); }
        [[nodiscard]] std::vector<std::shared_ptr<SeriesCore>> allSeries() const override
        {
            const auto all = list();
            return {all.begin(), all.end()};
        }
        void rangeFromData(bool ofX) override
        {
            std::vector<X> xs;
            std::vector<Y> ys;
            for (const auto& series : list())
                for (const auto& point : series->dataProperty().getValue() ? series->getData().asVector() : std::vector<DataPtr>())
                    ofX ? xs.push_back(point->getXValue()) : ys.push_back(point->getYValue());
            ofX ? x_->invalidateRange(xs) : y_->invalidateRange(ys);
        }
        std::shared_ptr<Axis<X>> x_;
        std::shared_ptr<Axis<Y>> y_;
        util::ScopedSubscription watch_;
        css::OwnedProperty<std::shared_ptr<SeriesList>> data_{this, "data", nullptr, [this] {
                                                                  watch_ = data_.get() ? util::ScopedSubscription(data_.get()->subscribe([this] { this->dataChanged(); })) : util::ScopedSubscription();
                                                                  this->dataChanged();
                                                              }};
    };

/// @internal The constructors that every chart has.
#define CNAUI_CHART_CONSTRUCTORS(Name)                                                                                                                                      \
    Name(std::shared_ptr<Axis<X>> xAxis, std::shared_ptr<Axis<Y>> yAxis, std::shared_ptr<typename XYChart<X, Y>::SeriesList> data = nullptr)                             \
        : Core(std::move(xAxis), std::move(yAxis), std::move(data))                                                                                                      \
    {                                                                                                                                                                     \
    }
}
