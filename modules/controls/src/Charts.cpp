// SPDX-License-Identifier: MIT
#include <algorithm>
#include <cmath>
#include <numbers>

#include "CNAUI/scene/Scene.hpp"
#include "CNAUI/scene/chart/PieChart.hpp"
#include "CNAUI/scene/chart/XYChart.hpp"
#include "CNAUI/scene/layout/StackPane.hpp"
#include "CNAUI/scene/shape/Arc.hpp"
#include "CNAUI/scene/shape/Rectangle.hpp"
#include "CNAUI/stage/Window.hpp"
#include "Styles.hpp"

namespace cnaui::scene::chart
{
    using geometry::Side;

    // ---- Chart --------------------------------------------------------------------------------

    Chart::Chart()
        : title_(this, "title", "", [this] { titleLabel_->setText(getTitle()); requestLayout(); }), titleSide_(this, this, "titleSide", "-fx-title-side", Side::TOP, [this] { requestLayout(); }),
          legendSide_(this, this, "legendSide", "-fx-legend-side", Side::BOTTOM, [this] { requestLayout(); }),
          legendVisible_(this, this, "legendVisible", "-fx-legend-visible", true, [this] { requestLayout(); }), animated_(this, "animated", true),
          legend_(this, "legend", nullptr, [this] { requestLayout(); }), titleLabel_(std::make_shared<control::Label>()), items_(std::make_shared<layout::TilePane>(5, 5)), content_(std::make_shared<Area>())
    {
        control::installStyles();
        getStyleClass().setAll("chart");
        titleLabel_->getStyleClass().add("chart-title");
        items_->getStyleClass().add("chart-legend");
        items_->setTileAlignment(geometry::Pos::CENTER_LEFT);
        content_->getStyleClass().add("chart-content");
        getChildren().setAll(titleLabel_, content_);
        setLegend(items_);
    }

    bool Chart::shouldAnimate() const
    {
        if (!getAnimated())
            return false;
        const auto* scene = getScene();
        if (scene == nullptr || scene->getWindow() == nullptr || !scene->getWindow()->isShowing())
            return false;
        for (const Node* node = this; node != nullptr; node = node->getParent())
            if (!node->isVisible())
                return false;
        return true;
    }

    void Chart::setLegendItems(std::vector<LegendItem> items)
    {
        std::vector<NodePtr> labels;
        for (auto& [text, classes] : items)
        {
            auto symbol = std::make_shared<Region>();
            classes.insert(classes.begin(), "chart-legend-item-symbol"); // first, as in JavaFX
            symbol->getStyleClass().setAll(classes);
            auto label = std::make_shared<control::Label>(text, symbol);
            label->getStyleClass().add("chart-legend-item");
            labels.push_back(label);
        }
        items_->getChildren().setAll(labels);
    }

    void Chart::layoutChildren()
    {
        double left = snappedLeftInset(), top = snappedTopInset(), right = getWidth() - snappedRightInset(), bottom = getHeight() - snappedBottomInset();
        // Takes a strip at one side away from the space that is left.
        const auto dock = [&](Node& node, Side side) {
            const double width = right - left, height = bottom - top;
            if (width <= 0 || height <= 0)
                return;
            if (side == Side::TOP || side == Side::BOTTOM)
            {
                const double w = std::min(width, std::ceil(node.prefWidth(-1))), h = std::min(height, std::ceil(node.prefHeight(width)));
                node.resizeRelocate(std::round(left + (width - w) / 2), side == Side::TOP ? top : bottom - h, w, h);
                (side == Side::TOP ? top : bottom) += side == Side::TOP ? h : -h;
            }
            else
            {
                const double w = std::min(width, std::ceil(node.prefWidth(-1))), h = std::min(height, std::ceil(node.prefHeight(w)));
                node.resizeRelocate(side == Side::LEFT ? left : right - w, std::round(top + (height - h) / 2), w, h);
                (side == Side::LEFT ? left : right) += side == Side::LEFT ? w : -w;
            }
        };
        // JavaFX 21 (tools/javafx-probes/ChartLayoutLab, ChartLayout2Lab): a title at the top or the bottom is as wide as
        // the chart, one at a side as high.
        titleLabel_->setVisible(!getTitle().empty());
        if (titleLabel_->isVisible() && right > left && bottom > top)
        {
            const Side side = getTitleSide();
            if (side == Side::TOP || side == Side::BOTTOM)
            {
                const double h = std::min(bottom - top, std::ceil(titleLabel_->prefHeight(right - left)));
                titleLabel_->resizeRelocate(left, side == Side::TOP ? top : bottom - h, right - left, h);
                (side == Side::TOP ? top : bottom) += side == Side::TOP ? h : -h;
            }
            else
            {
                const double w = std::min(right - left, std::ceil(titleLabel_->prefWidth(-1)));
                titleLabel_->resizeRelocate(side == Side::LEFT ? left : right - w, top, w, bottom - top);
                (side == Side::LEFT ? left : right) += side == Side::LEFT ? w : -w;
            }
        }
        if (shownLegend_ != getLegend())
        {
            if (shownLegend_)
                getChildren().remove(shownLegend_);
            shownLegend_ = getLegend();
            if (shownLegend_)
                getChildren().add(shownLegend_);
        }
        const bool legend = isLegendVisible() && shownLegend_ && (shownLegend_ != items_ || !items_->getChildren().isEmpty());
        if (shownLegend_)
            shownLegend_->setVisible(legend);
        if (legend && shownLegend_ == items_ && right > left && bottom > top)
        {
            // JavaFX 21 (ChartLayout2Lab): the legend is a tile pane whose tiles are as large as the largest item, 5
            // apart, with as many in a row (in a column at a side) as fit, in the middle of its side, not on pixels.
            const Side side = getLegendSide();
            const bool vertical = side == Side::LEFT || side == Side::RIGHT;
            items_->setOrientation(vertical ? geometry::Orientation::VERTICAL : geometry::Orientation::HORIZONTAL);
            double tileWidth = 0, tileHeight = 0;
            // An item is as large as it prefers, bounded by its least and largest size as a pane bounds its children: a
            // label without text keeps a line (CustomLegendLab, EmptyLabel2Lab).
            for (const auto& item : items_->getChildren())
            {
                tileWidth = std::max(tileWidth, std::ceil(std::max(item->minWidth(-1), std::min(item->prefWidth(-1), item->maxWidth(-1)))));
                tileHeight = std::max(tileHeight, std::ceil(std::max(item->minHeight(-1), std::min(item->prefHeight(-1), item->maxHeight(-1)))));
            }
            const int count = items_->getChildren().size();
            const double insetsWidth = items_->snappedLeftInset() + items_->snappedRightInset(), insetsHeight = items_->snappedTopInset() + items_->snappedBottomInset();
            const double hgap = items_->getHgap(), vgap = items_->getVgap();
            const double room = vertical ? bottom - top - insetsHeight + vgap : right - left - insetsWidth + hgap, step = vertical ? tileHeight + vgap : tileWidth + hgap;
            const int along = std::clamp(step > 0 ? static_cast<int>(std::floor(room / step)) : count, 1, count), across = (count + along - 1) / along;
            const int columns = vertical ? across : along, rows = vertical ? along : across;
            const double w = std::min(right - left, insetsWidth + columns * tileWidth + (columns - 1) * hgap), h = std::min(bottom - top, insetsHeight + rows * tileHeight + (rows - 1) * vgap);
            if (vertical)
            {
                items_->resizeRelocate(side == Side::LEFT ? left : right - w, top + (bottom - top - h) / 2, w, h);
                (side == Side::LEFT ? left : right) += side == Side::LEFT ? w : -w;
            }
            else
            {
                items_->resizeRelocate(left + (right - left - w) / 2, side == Side::TOP ? top : bottom - h, w, h);
                (side == Side::TOP ? top : bottom) += side == Side::TOP ? h : -h;
            }
        }
        else if (legend)
            dock(*shownLegend_, getLegendSide());
        content_->resizeRelocate(left, top, std::max(0.0, right - left), std::max(0.0, bottom - top));
        const double x = content_->snappedLeftInset(), y = content_->snappedTopInset();
        layoutChartChildren(y, x, std::max(0.0, content_->getWidth() - x - content_->snappedRightInset()), std::max(0.0, content_->getHeight() - y - content_->snappedBottomInset()));
    }

    // ---- XYChart ------------------------------------------------------------------------------

    XYChartCore::XYChartCore(std::shared_ptr<AxisBase> xAxis, std::shared_ptr<AxisBase> yAxis)
        : alternativeColumnFillVisible_(this, this, "alternativeColumnFillVisible", "-fx-alternative-column-fill-visible", false, [this] { requestChartLayout(); }),
          alternativeRowFillVisible_(this, this, "alternativeRowFillVisible", "-fx-alternative-row-fill-visible", true, [this] { requestChartLayout(); }),
          verticalZeroLineVisible_(this, this, "verticalZeroLineVisible", "-fx-vertical-zero-line-visible", true, [this] { requestChartLayout(); }),
          horizontalZeroLineVisible_(this, this, "horizontalZeroLineVisible", "-fx-horizontal-zero-line-visible", true, [this] { requestChartLayout(); }),
          verticalGridLinesVisible_(this, this, "verticalGridLinesVisible", "-fx-vertical-grid-lines-visible", true, [this] { requestChartLayout(); }),
          horizontalGridLinesVisible_(this, this, "horizontalGridLinesVisible", "-fx-horizontal-grid-lines-visible", true, [this] { requestChartLayout(); }), xAxis_(std::move(xAxis)),
          yAxis_(std::move(yAxis)), background_(std::make_shared<Region>()), columnFill_(std::make_shared<shape::Path>()), rowFill_(std::make_shared<shape::Path>()),
          verticalLines_(std::make_shared<shape::Path>()), horizontalLines_(std::make_shared<shape::Path>()), verticalZero_(std::make_shared<shape::Line>()), horizontalZero_(std::make_shared<shape::Line>()),
          plot_(std::make_shared<Area>())
    {
        if (!xAxis_ || !yAxis_)
            throw std::invalid_argument("A chart needs two axes");
        if (!xAxis_->sideProperty().isBound() && xAxis_->isVertical())
            xAxis_->setSide(Side::BOTTOM);
        if (!yAxis_->sideProperty().isBound() && !yAxis_->isVertical())
            yAxis_->setSide(Side::LEFT);
        for (const auto& axis : {xAxis_, yAxis_})
            axis->setChanged([this] { requestChartLayout(); });
        background_->getStyleClass().setAll("chart-plot-background");
        for (const auto& [node, name] : {std::pair<Node*, const char*>(columnFill_.get(), "chart-alternative-column-fill"), {rowFill_.get(), "chart-alternative-row-fill"}, {verticalLines_.get(), "chart-vertical-grid-lines"},
                                         {horizontalLines_.get(), "chart-horizontal-grid-lines"}, {verticalZero_.get(), "chart-vertical-zero-line"}, {horizontalZero_.get(), "chart-horizontal-zero-line"},
                                         {plot_.get(), "plot-content"}})
        {
            node->getStyleClass().add(name);
            if (node != plot_.get())
                node->setMouseTransparent(true);
        }
        plot_->setPickOnBounds(false);
        plot_->setClip(std::make_shared<shape::Rectangle>());
        getChartChildren().setAll(background_, columnFill_, rowFill_, verticalLines_, horizontalLines_, verticalZero_, horizontalZero_, plot_, xAxis_, yAxis_);
    }

    XYChartCore::~XYChartCore()
    {
        for (const auto& axis : {xAxis_, yAxis_})
            axis->setChanged({});
        for (const auto& [series, data] : shown_)
        {
            series->assignChart(nullptr);
            for (const auto& point : data)
                point->chart_ = nullptr;
        }
    }

    NodePtr XYChartCore::makeSymbol() const { return std::make_shared<layout::StackPane>(); }

    void XYChartCore::adopt(SeriesCore& series, bool mine)
    {
        auto* chart = mine ? this : nullptr;
        if (!mine && series.chart_ != this)
            return;
        series.assignChart(chart);
        for (const auto& point : series.points())
            point->chart_ = chart;
    }

    void XYChartCore::dataChanged()
    {
        if (synchronizing_)
            return;
        stale_ = true;
        for (const auto& series : allSeries()) // so that they can ask for their nodes
            adopt(*series, true);
        requestChartLayout();
    }

    void XYChartCore::itemChanged(DataCore& item)
    {
        if (!synchronizing_)
            announceDataItemChanged(item);
        requestChartLayout();
    }

    void XYChartCore::updateAxisRange()
    {
        for (const bool ofX : {true, false})
        {
            auto& axis = ofX ? *xAxis_ : *yAxis_;
            rangeFromData(ofX); // also for the names of categories, which rangeOf() refers to
            if (const auto numbers = rangeOf(ofX); axis.isAutoRanging() && !numbers.empty())
                axis.invalidateNumericRange(numbers);
        }
    }

    void XYChartCore::synchronize()
    {
        if (!stale_ || synchronizing_)
            return;
        synchronizing_ = true;
        stale_ = false;
        std::vector<Shown> now;
        for (const auto& series : allSeries())
            now.push_back({series, series->points()});
        const auto before = std::exchange(shown_, now);
        for (const auto& [series, data] : before)
        {
            series->assignChart(nullptr);
            for (const auto& point : data)
                point->chart_ = nullptr;
        }
        for (const auto& [series, data] : shown_)
            adopt(*series, true);
        // What changed since the chart last looked, for a chart of its own (JavaFX's seriesRemoved(), dataItemRemoved(),
        // dataItemAdded() and seriesAdded()).
        const auto find = [](const std::vector<Shown>& list, const SeriesCore* series) {
            return std::ranges::find_if(list, [series](const Shown& shown) { return shown.series.get() == series; });
        };
        for (const auto& old : before)
            if (find(shown_, old.series.get()) == shown_.end())
                announceSeriesRemoved(*old.series);
        for (std::size_t i = 0; i < shown_.size(); ++i)
        {
            const auto& [series, data] = shown_[i];
            const auto old = find(before, series.get());
            if (old == before.end())
            {
                announceSeriesAdded(*series, static_cast<int>(i));
                continue;
            }
            for (const auto& point : old->data)
                if (std::ranges::find(data, point) == data.end())
                    announceDataItemRemoved(*point, *series);
            for (std::size_t j = 0; j < data.size(); ++j)
                if (std::ranges::find(old->data, data[j]) == old->data.end())
                    announceDataItemAdded(*series, static_cast<int>(j), *data[j]);
        }
        std::vector<NodePtr> nodes;
        std::vector<LegendItem> legend;
        for (std::size_t i = 0; i < shown_.size(); ++i)
        {
            const auto& [series, data] = shown_[i];
            adopt(*series, true);
            const std::vector<std::string> common{"series" + std::to_string(i), "default-color" + std::to_string(i % 8)};
            const auto style = [](Node& node, std::vector<std::string>& given, std::vector<std::string> classes) {
                if (given == classes)
                    return;
                for (const auto& name : given)
                    node.getStyleClass().remove(name);
                node.getStyleClass().addAll(classes);
                given = std::move(classes);
            };
            if (!series->node_.get())
                series->node_.set(series->made_ = makeSeriesNode());
            if (const auto& node = series->node_.get())
            {
                std::vector<Node*> parts{node.get()};
                for (const auto& child : node->childNodes()) // an area and its line
                    parts.push_back(child.get());
                for (auto* part : parts)
                {
                    for (int n = part->getStyleClass().size(); n-- > 0;)
                        if (const auto& name = part->getStyleClass().get(n); name.starts_with("series") || name.starts_with("default-color"))
                            part->getStyleClass().removeAt(n);
                    part->getStyleClass().addAll(common);
                }
                nodes.push_back(node);
            }
            for (std::size_t j = 0; j < data.size(); ++j)
            {
                auto& point = *data[j];
                if (point.node_.get() && point.node_.get() == point.made_ && !hasSymbols())
                    point.node_.set(nullptr);
                if (!point.node_.get())
                {
                    point.classes_.clear();
                    point.node_.set(point.made_ = hasSymbols() ? makeSymbol() : nullptr);
                }
                if (const auto& node = point.node_.get())
                {
                    if (hasSymbols()) // a chart of its own styles its nodes itself
                        style(*node, point.classes_, {symbolClass(), common[0], "data" + std::to_string(j), common[1]});
                    nodes.push_back(node);
                }
            }
            auto classes = legendClasses();
            if (!classes.empty())
                classes.insert(classes.end(), common.begin(), common.end());
            legend.push_back({series->getName(), std::move(classes)});
        }
        // The nodes of the series and data become the plot's children in their order, unless someone else has changed the
        // children since the chart last arranged them, as a chart of its own does: then its order and its own nodes stay,
        // nodes of new series and data come after them and those of the removed ones go.
        const auto current = getPlotChildren().asVector();
        if (current == arranged_)
        {
            if (nodes != current)
                getPlotChildren().setAll(nodes);
        }
        else
        {
            std::vector<NodePtr> merged;
            for (const auto& node : current)
                if (std::ranges::find(nodes, node) != nodes.end() || std::ranges::find(managed_, node) == managed_.end())
                    merged.push_back(node);
            for (const auto& node : nodes)
                if (std::ranges::find(merged, node) == merged.end())
                    merged.push_back(node);
            if (merged != current)
                getPlotChildren().setAll(merged);
        }
        arranged_ = getPlotChildren().asVector();
        managed_ = std::move(nodes);
        setLegendItems(std::move(legend));
        synchronizing_ = false;
    }

    std::vector<XYChartCore::Point> XYChartCore::pointsOf(const Shown& series, SortingPolicy policy) const
    {
        std::vector<Point> result;
        for (const auto& point : series.data)
            result.push_back({point->numeric(*xAxis_, true), point->numeric(*yAxis_, false), point.get()});
        if (policy != SortingPolicy::NONE)
            std::ranges::stable_sort(result, {}, policy == SortingPolicy::X_AXIS ? &Point::x : &Point::y);
        return result;
    }

    void XYChartCore::center(Node& node, double x, double y)
    {
        const double w = node.prefWidth(-1), h = node.prefHeight(-1);
        node.resizeRelocate(x - w / 2, y - h / 2, w, h);
    }

    void XYChartCore::layoutChartChildren(double top, double left, double width, double height)
    {
        synchronize();
        updateAxisRange();
        // The size of one axis depends on the length of the other.
        double xHeight = 0, yWidth = 0;
        for (int i = 0; i < 2; ++i)
        {
            yWidth = std::min(width, std::ceil(yAxis_->prefWidth(std::max(1.0, height - xHeight))));
            xHeight = std::min(height, std::ceil(xAxis_->prefHeight(std::max(1.0, width - yWidth))));
            for (const auto& axis : {xAxis_, yAxis_})
                axis->requestLayout(); // the preferred sizes are kept otherwise
        }
        // As in JavaFX 21 (tools/javafx-probes/ChartLayoutLab, ChartLayout2Lab): the axes have their sizes rounded up, the
        // plot is a unit larger than what they leave, and an axis at the left or the top covers its first unit.
        const double w = std::max(0.0, width - yWidth + 1), h = std::max(0.0, height - xHeight + 1);
        const double x = yAxis_->getSide() == Side::LEFT ? left + yWidth : left, y = xAxis_->getSide() == Side::BOTTOM ? top : top + xHeight;
        yAxis_->arrange(yAxis_->getSide() == Side::LEFT ? x - yWidth + 1 : x + w, y, yWidth, h);
        xAxis_->arrange(x, xAxis_->getSide() == Side::BOTTOM ? y + h : y - xHeight + 1, w, xHeight);

        background_->resizeRelocate(x, y, w, h);
        for (Node* node : std::initializer_list<Node*>{columnFill_.get(), rowFill_.get(), verticalLines_.get(), horizontalLines_.get(), verticalZero_.get(), horizontalZero_.get()})
        {
            node->setLayoutX(x);
            node->setLayoutY(y);
        }
        plot_->resizeRelocate(x, y, w, h);
        auto& clip = static_cast<shape::Rectangle&>(*plot_->getClip());
        // As in JavaFX 21 (tools/javafx-probes/PlotClipLab): what the plot draws ends at the plot background, a unit larger
        // to the right and below; symbols at the edges are cut.
        clip.setX(0);
        clip.setY(0);
        clip.setWidth(w + 1);
        clip.setHeight(h + 1);

        using Elements = std::vector<std::shared_ptr<shape::PathElement>>;
        const auto xs = xAxis_->tickPositions(), ys = yAxis_->tickPositions();
        const auto lines = [&](shape::Path& path, const std::vector<double>& ticks, bool vertical, bool visible) {
            Elements elements;
            const double length = vertical ? w : h;
            if (visible)
                for (const double tick : ticks)
                    if (tick > 0.5 && tick < length - 0.5)
                    {
                        const double at = std::floor(tick) + 0.5;
                        elements.push_back(vertical ? std::make_shared<shape::MoveTo>(at, 0) : std::make_shared<shape::MoveTo>(0, at));
                        elements.push_back(vertical ? std::make_shared<shape::LineTo>(at, h) : std::make_shared<shape::LineTo>(w, at));
                    }
            path.getElements().setAll(elements);
        };
        const auto stripes = [&](shape::Path& path, std::vector<double> ticks, bool vertical, bool visible) {
            Elements elements;
            std::ranges::sort(ticks);
            if (visible)
                for (std::size_t i = 1; i + 1 < ticks.size(); i += 2)
                {
                    const double a = ticks[i], b = ticks[i + 1];
                    const auto corner = [&](double along, double across) { return vertical ? geometry::Point2D(along, across) : geometry::Point2D(across, along); };
                    const double end = vertical ? h : w;
                    elements.push_back(std::make_shared<shape::MoveTo>(corner(a, 0).getX(), corner(a, 0).getY()));
                    for (const auto& p : {corner(b, 0), corner(b, end), corner(a, end)})
                        elements.push_back(std::make_shared<shape::LineTo>(p.getX(), p.getY()));
                    elements.push_back(std::make_shared<shape::ClosePath>());
                }
            path.getElements().setAll(elements);
        };
        lines(*verticalLines_, xs, true, getVerticalGridLinesVisible());
        lines(*horizontalLines_, ys, false, isHorizontalGridLinesVisible());
        stripes(*columnFill_, xs, true, isAlternativeColumnFillVisible());
        stripes(*rowFill_, ys, false, isAlternativeRowFillVisible());
        const auto zero = [&](shape::Line& line, const AxisBase& axis, bool vertical, bool visible) {
            const double at = std::floor(axis.getZeroPosition()) + 0.5;
            line.setVisible(visible && std::isfinite(at) && dynamic_cast<const Axis<std::string>*>(&axis) == nullptr);
            if (!line.isVisible())
                return;
            line.setStartX(vertical ? at : 0);
            line.setEndX(vertical ? at : w);
            line.setStartY(vertical ? 0 : at);
            line.setEndY(vertical ? h : at);
        };
        zero(*verticalZero_, *xAxis_, true, isVerticalZeroLineVisible());
        zero(*horizontalZero_, *yAxis_, false, isHorizontalZeroLineVisible());
        if (w > 0 && h > 0)
            layoutPlotChildren();
    }

    // ---- PieChart -----------------------------------------------------------------------------

    namespace
    {
        /// A region in the form of a slice, which the mouse hits only there.
        class Slice final : public layout::Region
        {
        public:
            Slice() : arc_(std::make_shared<shape::Arc>())
            {
                arc_->setType(shape::ArcType::ROUND);
                setScaleShape(false);
                setCenterShape(false);
                setShape(arc_);
                setPickOnBounds(false);
            }
            using Region::contains;
            [[nodiscard]] bool contains(double x, double y) const override { return arc_->contains(x, y); }
            void place(double x, double y, double radius, double start, double extent)
            {
                resizeRelocate(x - radius, y - radius, 2 * radius, 2 * radius);
                arc_->setCenterX(radius);
                arc_->setCenterY(radius);
                arc_->setRadiusX(radius);
                arc_->setRadiusY(radius);
                arc_->setStartAngle(start);
                arc_->setLength(extent);
            }

        private:
            std::shared_ptr<shape::Arc> arc_;
        };
    }

    PieChart::PieChart(std::shared_ptr<DataList> data)
        : data_(this, "data", nullptr,
                [this] {
                    watch_ = data_.get() ? util::ScopedSubscription(data_.get()->subscribe([this] { dataChanged(); })) : util::ScopedSubscription();
                    dataChanged();
                }),
          startAngle_(this, this, "startAngle", "-fx-start-angle", 0.0, [this] { requestChartLayout(); }), clockwise_(this, this, "clockwise", "-fx-clockwise", true, [this] { requestChartLayout(); }),
          labelsVisible_(this, this, "labelsVisible", "-fx-pie-label-visible", true, [this] { requestChartLayout(); }),
          labelLineLength_(this, this, "labelLineLength", "-fx-label-line-length", 20.0, [this] { requestChartLayout(); }), lines_(std::make_shared<shape::Path>())
    {
        lines_->getStyleClass().add("chart-pie-label-line");
        lines_->setMouseTransparent(true);
        setData(std::move(data));
    }
    PieChart::~PieChart()
    {
        for (const auto& item : shown_)
            item->chart_.store(nullptr);
        for (const auto& item : list())
            if (item->getChart() == this)
                item->chart_.store(nullptr);
    }
    void PieChart::dataChanged()
    {
        stale_ = true;
        for (const auto& item : list())
            item->chart_.store(this);
        requestChartLayout();
    }
    void PieChart::synchronize()
    {
        if (!std::exchange(stale_, false))
            return;
        for (const auto& item : shown_)
            item->chart_.store(nullptr);
        shown_ = list();
        std::vector<NodePtr> nodes{lines_};
        std::vector<LegendItem> legend;
        for (std::size_t i = 0; i < shown_.size(); ++i)
        {
            auto& item = *shown_[i];
            item.chart_.store(this);
            if (!item.node_.get())
            {
                item.node_.store(std::make_shared<Slice>());
                item.label_ = std::make_shared<text::Text>();
                item.label_->getStyleClass().add("chart-pie-label");
                item.label_->setTextOrigin(geometry::VPos::BASELINE); // as in JavaFX 21 (tools/javafx-probes/PieLayoutLab)
                item.label_->setMouseTransparent(true);
            }
            const std::vector<std::string> classes{"chart-pie", "data" + std::to_string(i), "default-color" + std::to_string(i % 8)};
            auto& styles = item.node_.get()->getStyleClass();
            std::vector<std::string> wanted = classes;
            for (const auto& name : styles)
                if (name != "chart-pie" && !name.starts_with("data") && !name.starts_with("default-color"))
                    wanted.push_back(name); // from the application
            if (styles.asVector() != wanted)
                styles.setAll(wanted);
            item.label_->setText(item.getName());
            nodes.push_back(item.node_.get());
            nodes.push_back(item.label_);
            auto symbol = classes;
            symbol.emplace_back("pie-legend-symbol");
            legend.push_back({item.getName(), std::move(symbol)});
        }
        if (nodes != getChartChildren().asVector())
            getChartChildren().setAll(nodes);
        setLegendItems(std::move(legend));
    }

    void PieChart::layoutChartChildren(double top, double left, double width, double height)
    {
        synchronize();
        double total = 0, fontSize = 0;
        for (const auto& item : shown_)
        {
            total += std::max(0.0, item->getPieValue());
            fontSize = std::max(fontSize, item->label_->getFont().getSize());
        }
        const auto turn = [&](const auto& item) { return (isClockwise() ? -360 : 360) * (total > 0 ? std::max(0.0, item->getPieValue()) / total : 0); };
        // As in JavaFX 21 (tools/javafx-probes/PieLayoutLab, PieRadiusLab): the pie fills the smaller side of the space,
        // less, for the names, their font size and the upward part of the line of the name that points highest up.
        const double x = left + width / 2, y = top + height / 2, line = getLabelLineLength();
        double highest = 0;
        for (double angle = getStartAngle(); const auto& item : shown_)
        {
            const double extent = turn(item), middle = (angle + extent / 2) * std::numbers::pi / 180;
            angle += extent;
            highest = std::max(highest, std::sin(middle));
        }
        const double bare = std::min(width, height) / 2, labelled = bare - fontSize - line * highest;
        // Without enough space for the names there are none.
        const bool labels = getLabelsVisible() && labelled > 25;
        const double radius = std::max(0.0, labels ? labelled : bare);
        std::vector<std::shared_ptr<shape::PathElement>> lines;
        double angle = getStartAngle();
        double lastY = NAN;
        bool lastRight = false;
        for (const auto& item : shown_)
        {
            const double extent = turn(item);
            static_cast<Slice&>(*item->node_.get()).place(x, y, radius, angle, extent);
            const double degrees = angle + extent / 2, middle = degrees * std::numbers::pi / 180;
            angle += extent;
            const double dx = std::cos(middle), dy = -std::sin(middle);
            const auto box = item->label_->getLayoutBounds();
            // A name is right of its line where the line points to the right; one pointing straight up or down is left.
            const double turned = std::fmod(std::fmod(degrees, 360) + 360, 360);
            const bool right = turned < 90 || turned > 270;
            const double ex = x + dx * (radius + line), ey = y + dy * (radius + line);
            // Names of thin slices would lie on top of each other.
            const bool visible = labels && extent != 0 && (std::isnan(lastY) || right != lastRight || std::abs(ey - lastY) >= box.getHeight() * 0.8);
            item->label_->setVisible(visible);
            if (!visible)
                continue;
            lastY = ey;
            lastRight = right;
            // 6 from the end of its line, on the middle of its height (PieLayoutLab).
            constexpr double gap = 6;
            item->label_->setLayoutX(right ? ex + gap : ex - gap - box.getWidth());
            item->label_->setLayoutY(ey - (box.getMinY() + box.getMaxY()) / 2);
            // The line ends in a ring of 2 (PieLayoutLab).
            using shape::ArcTo;
            constexpr double ring = 2;
            lines.push_back(std::make_shared<shape::MoveTo>(x + dx * radius, y + dy * radius));
            lines.push_back(std::make_shared<shape::LineTo>(ex, ey));
            lines.push_back(std::make_shared<shape::MoveTo>(ex - ring, ey));
            for (const auto& [px, py] : {std::pair(ex, ey - ring), std::pair(ex + ring, ey), std::pair(ex, ey + ring), std::pair(ex - ring, ey)})
                lines.push_back(std::make_shared<ArcTo>(ring, ring, 90, px, py, false, true));
            lines.push_back(std::make_shared<shape::ClosePath>());
        }
        lines_->getElements().setAll(lines);
    }
}
