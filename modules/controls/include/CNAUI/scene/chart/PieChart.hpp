// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/collections/FXCollections.hpp"
#include "CNAUI/scene/chart/Chart.hpp"
#include "CNAUI/scene/shape/Path.hpp"
#include "CNAUI/scene/text/Text.hpp"

namespace cnaui::scene::chart
{
    /// Shows the share of each value in the whole.
    class PieChart : public Chart
    {
    public:
        [[nodiscard]] std::string_view getTypeSelector() const override { return "PieChart"; }
        class Data
        {
        public:
            Data(const std::string& name, double value)
            {
                name_.set(name);
                pieValue_.set(value);
            }
            Data(const Data&) = delete;
            Data& operator=(const Data&) = delete;
            CNAUI_PROPERTY(std::string, Name, name)
            CNAUI_PROPERTY(double, PieValue, pieValue)
            /// The slice; nullptr as long as the data is in no chart.
            [[nodiscard]] const NodePtr& getNode() const
            {
                if (getChart() != nullptr)
                    getChart()->synchronize();
                return node_.get();
            }
            [[nodiscard]] beans::property::ReadOnlyProperty<NodePtr>& nodeProperty() { return node_; }
            [[nodiscard]] PieChart* getChart() const { return chart_.get(); }
            [[nodiscard]] beans::property::ReadOnlyProperty<PieChart*>& chartProperty() { return chart_; }

        private:
            friend class PieChart;
            void changed()
            {
                if (getChart() != nullptr)
                    getChart()->dataChanged();
            }
            css::OwnedProperty<std::string> name_{this, "name", "", [this] { changed(); }};
            css::OwnedProperty<double> pieValue_{this, "pieValue", 0.0, [this] { changed(); }};
            css::StoredProperty<NodePtr> node_{this, "node", nullptr};
            std::shared_ptr<text::Text> label_;
            css::StoredProperty<PieChart*> chart_{this, "chart", nullptr};
        };
        using DataPtr = std::shared_ptr<Data>;
        using DataList = collections::ObservableList<DataPtr>;

        PieChart() : PieChart(std::make_shared<DataList>()) {}
        explicit PieChart(std::shared_ptr<DataList> data);
        ~PieChart() override;
        [[nodiscard]] beans::property::Property<std::shared_ptr<DataList>>& dataProperty() { return data_; }
        [[nodiscard]] DataList& getData() const { return *data_.get(); }
        void setData(std::shared_ptr<DataList> data) { data_.set(std::move(data)); }
        /// Where the first slice begins, in degrees counterclockwise from three o'clock.
        CNAUI_PROPERTY(double, StartAngle, startAngle)
        CNAUI_BOOL_PROPERTY(Clockwise, clockwise)
        /// The names around the pie, and the lines to them.
        [[nodiscard]] beans::property::Property<bool>& labelsVisibleProperty() { return labelsVisible_; }
        [[nodiscard]] bool getLabelsVisible() const { return labelsVisible_.get(); }
        void setLabelsVisible(bool visible) { labelsVisible_.set(visible); }
        CNAUI_PROPERTY(double, LabelLineLength, labelLineLength)

    protected:
        void layoutChartChildren(double top, double left, double width, double height) override;

    private:
        void dataChanged();
        void synchronize();
        [[nodiscard]] std::vector<DataPtr> list() const { return data_.get() ? data_.get()->asVector() : std::vector<DataPtr>(); }
        css::OwnedProperty<std::shared_ptr<DataList>> data_;
        std::vector<DataPtr> shown_;
        util::ScopedSubscription watch_;
        css::StyleableProperty<double> startAngle_;
        css::StyleableProperty<bool> clockwise_, labelsVisible_;
        css::StyleableProperty<double> labelLineLength_;
        std::shared_ptr<shape::Path> lines_;
        bool stale_ = true;
    };
}
