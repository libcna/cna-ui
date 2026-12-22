// SPDX-License-Identifier: MIT
#pragma once

#include <any>
#include <functional>
#include <string>
#include <vector>

#include "CNAUI/geometry/Side.hpp"
#include "CNAUI/scene/control/Label.hpp"
#include "CNAUI/scene/layout/Region.hpp"
#include "CNAUI/scene/shape/Path.hpp"
#include "CNAUI/scene/text/Text.hpp"

namespace cnaui::scene::chart
{
    /// What all axes have in common, whatever they show; Axis in JavaFX. An axis draws its tick
    /// marks, their labels and its own label at one side of a chart, or alone.
    class AxisBase : public layout::Region
    {
    public:
        /// The side of the chart the axis is at. A chart sets it when it gets the axis.
        CNAUI_PROPERTY(geometry::Side, Side, side)
        CNAUI_PROPERTY(std::string, Label, label)
        CNAUI_BOOL_PROPERTY(TickMarkVisible, tickMarkVisible)
        CNAUI_BOOL_PROPERTY(TickLabelsVisible, tickLabelsVisible)
        CNAUI_PROPERTY(double, TickLength, tickLength)
        /// Whether the axis finds its range from the data.
        CNAUI_BOOL_PROPERTY(AutoRanging, autoRanging)
        CNAUI_PROPERTY(text::Font, TickLabelFont, tickLabelFont)
        CNAUI_PROPERTY(paint::Paint, TickLabelFill, tickLabelFill)
        CNAUI_PROPERTY(double, TickLabelGap, tickLabelGap)
        CNAUI_PROPERTY(double, TickLabelRotation, tickLabelRotation)
        /// Kept for compatibility; a new range is shown at once.
        CNAUI_PROPERTY(bool, Animated, animated)
        [[nodiscard]] bool isVertical() const { return getSide() == geometry::Side::LEFT || getSide() == geometry::Side::RIGHT; }
        /// Where the value zero is, or NaN if it is not on the axis.
        [[nodiscard]] virtual double getZeroPosition() const = 0;
        void requestAxisLayout();

        /// @internal For the charts, which calculate with numbers. @{
        [[nodiscard]] virtual double numericPosition(double value) const = 0;
        [[nodiscard]] virtual bool isNumericOnAxis(double value) const = 0;
        virtual void invalidateNumericRange(const std::vector<double>& values) { (void)values; }
        [[nodiscard]] std::vector<double> tickPositions() const;
        void arrange(double x, double y, double width, double height);
        void setChanged(std::function<void()> changed) { changed_ = std::move(changed); }
        /// @}

    protected:
        struct Tick
        {
            double position;
            std::string label;
        };
        AxisBase();
        /// Finds the range and the tick marks for a length and keeps them.
        virtual std::vector<Tick> updateTicks(double length) = 0;
        /// The labels there would be for a length.
        [[nodiscard]] virtual std::vector<std::string> labelsFor(double length) const = 0;
        [[nodiscard]] virtual std::vector<double> minorTickPositions() const { return {}; }
        [[nodiscard]] virtual double minorLength() const { return 0; }
        /// The rotation of the labels, for a length and their greatest width.
        [[nodiscard]] virtual double rotationFor(double length, double labelWidth) const;
        [[nodiscard]] double labelHeight() const;
        /// Sizes of a rotated label.
        [[nodiscard]] static geometry::Point2D rotatedSize(double width, double height, double degrees);
        [[nodiscard]] double axisLength() const { return isVertical() ? getHeight() : getWidth(); }

        void layoutChildren() override;
        void childLayoutBoundsChanged() override {}
        [[nodiscard]] double computePrefWidth(double height) const override;
        [[nodiscard]] double computePrefHeight(double width) const override;
        [[nodiscard]] double computeMinWidth(double height) const override { return computePrefWidth(height); }
        [[nodiscard]] double computeMinHeight(double width) const override { return computePrefHeight(width); }

    private:
        [[nodiscard]] double breadth(double length) const;
        void sideChanged();
        css::StyleableProperty<geometry::Side> side_;
        css::OwnedProperty<std::string> label_;
        css::StyleableProperty<bool> tickMarkVisible_, tickLabelsVisible_;
        css::StyleableProperty<double> tickLength_;
        css::OwnedProperty<bool> autoRanging_;
        css::StyleableProperty<text::Font> tickLabelFont_;
        css::StyleableProperty<paint::Paint> tickLabelFill_;
        css::StyleableProperty<double> tickLabelGap_;
        css::OwnedProperty<double> tickLabelRotation_;
        css::OwnedProperty<bool> animated_;
        std::shared_ptr<control::Label> labelNode_;
        std::shared_ptr<shape::Path> marks_, minorMarks_;
        std::vector<std::shared_ptr<text::Text>> texts_;
        std::vector<Tick> ticks_;
        std::function<void()> changed_;
    };

    /// An axis for values of a type. Subclasses decide about the range and the tick marks.
    template <typename T>
    class Axis : public AxisBase
    {
    public:
        class TickMark
        {
        public:
            TickMark(T value, std::string label, double position) : value_(std::move(value)), label_(std::move(label)), position_(position) {}
            [[nodiscard]] const T& getValue() const { return value_; }
            [[nodiscard]] const std::string& getLabel() const { return label_; }
            [[nodiscard]] double getPosition() const { return position_; }

        private:
            T value_;
            std::string label_;
            double position_;
        };
        [[nodiscard]] const std::vector<TickMark>& getTickMarks() const { return tickMarks_; }
        /// Where a value is, in the coordinates of the axis; valid after a layout.
        [[nodiscard]] virtual double getDisplayPosition(const T& value) const = 0;
        [[nodiscard]] virtual T getValueForDisplay(double displayPosition) const = 0;
        [[nodiscard]] virtual bool isValueOnAxis(const T& value) const = 0;
        [[nodiscard]] virtual double toNumericValue(const T& value) const = 0;
        [[nodiscard]] virtual T toRealValue(double value) const = 0;
        /// Called with all values of the data.
        virtual void invalidateRange(const std::vector<T>& data) = 0;

    protected:
        /// The best range for a length; its type is a matter of the subclass.
        [[nodiscard]] virtual std::any autoRange(double length) const = 0;
        virtual void setRange(const std::any& range, bool animate) = 0;
        [[nodiscard]] virtual std::any getRange() const = 0;
        [[nodiscard]] virtual std::vector<T> calculateTickValues(double length, const std::any& range) const = 0;
        [[nodiscard]] virtual std::string getTickMarkLabel(const T& value) const = 0;

        std::vector<Tick> updateTicks(double length) override
        {
            if (isAutoRanging())
                setRange(autoRange(length), false);
            tickMarks_.clear();
            std::vector<Tick> result;
            for (const auto& value : calculateTickValues(length, getRange()))
            {
                tickMarks_.emplace_back(value, getTickMarkLabel(value), getDisplayPosition(value));
                result.push_back({tickMarks_.back().getPosition(), tickMarks_.back().getLabel()});
            }
            return result;
        }
        [[nodiscard]] std::vector<std::string> labelsFor(double length) const override
        {
            std::vector<std::string> result;
            for (const auto& value : calculateTickValues(length, isAutoRanging() ? autoRange(length) : getRange()))
                result.push_back(getTickMarkLabel(value));
            return result;
        }

    private:
        std::vector<TickMark> tickMarks_;
    };
}
