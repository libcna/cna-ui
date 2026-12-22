// SPDX-License-Identifier: MIT
#pragma once

#include <algorithm>
#include <cmath>
#include <limits>

#include "CNAUI/scene/chart/Axis.hpp"
#include "CNAUI/util/StringConverter.hpp"

namespace cnaui::scene::chart
{
    /// An axis for numbers between a lower and an upper bound.
    template <typename T>
    class ValueAxis : public Axis<T>
    {
    public:
        ValueAxis() { this->requestLayout(); }
        ValueAxis(double lowerBound, double upperBound) : ValueAxis()
        {
            this->setAutoRanging(false);
            setLowerBound(lowerBound);
            setUpperBound(upperBound);
        }
        CNAUI_PROPERTY(double, LowerBound, lowerBound)
        CNAUI_PROPERTY(double, UpperBound, upperBound)
        /// Pixels per unit; negative on vertical axes.
        CNAUI_READ_ONLY_PROPERTY(double, Scale, scale)
        CNAUI_PROPERTY(std::shared_ptr<util::StringConverter<T>>, TickLabelFormatter, tickLabelFormatter)
        /// Into how many parts minor tick marks divide the space between two tick marks.
        CNAUI_PROPERTY(int, MinorTickCount, minorTickCount)
        CNAUI_PROPERTY(double, MinorTickLength, minorTickLength)
        CNAUI_BOOL_PROPERTY(MinorTickVisible, minorTickVisible)

        [[nodiscard]] double getDisplayPosition(const T& value) const override { return numericPosition(static_cast<double>(value)); }
        [[nodiscard]] T getValueForDisplay(double displayPosition) const override { return static_cast<T>(getLowerBound() + (displayPosition - offset()) / getScale()); }
        [[nodiscard]] bool isValueOnAxis(const T& value) const override { return isNumericOnAxis(static_cast<double>(value)); }
        [[nodiscard]] double toNumericValue(const T& value) const override { return static_cast<double>(value); }
        [[nodiscard]] T toRealValue(double value) const override { return static_cast<T>(value); }
        [[nodiscard]] double getZeroPosition() const override { return isNumericOnAxis(0) ? numericPosition(0) : std::numeric_limits<double>::quiet_NaN(); }
        void invalidateRange(const std::vector<T>& data) override
        {
            std::vector<double> values;
            for (const auto& value : data)
                values.push_back(static_cast<double>(value));
            invalidateNumericRange(values);
        }

        [[nodiscard]] double numericPosition(double value) const override { return offset() + (value - getLowerBound()) * getScale(); }
        [[nodiscard]] bool isNumericOnAxis(double value) const override { return value >= getLowerBound() && value <= getUpperBound(); }
        void invalidateNumericRange(const std::vector<double>& values) override
        {
            dataMin_ = 0;
            dataMax_ = values.empty() ? 100 : 0;
            bool first = true;
            for (const double value : values)
                if (std::isfinite(value))
                {
                    dataMin_ = first ? value : std::min(dataMin_, value);
                    dataMax_ = first ? value : std::max(dataMax_, value);
                    first = false;
                }
        }

    protected:
        /// @param labelSize the height of a tick mark label.
        [[nodiscard]] virtual std::any autoRange(double minValue, double maxValue, double length, double labelSize) const = 0;
        [[nodiscard]] std::any autoRange(double length) const override { return autoRange(dataMin_, dataMax_, length, this->labelHeight()); }
        [[nodiscard]] virtual std::vector<T> calculateMinorTickMarks() const = 0;
        /// @return pixels per unit for a range.
        [[nodiscard]] double calculateNewScale(double length, double lowerBound, double upperBound) const
        {
            const double span = upperBound - lowerBound, scale = span == 0 ? length : length / span;
            return this->isVertical() ? -scale : scale;
        }
        void setScale(double scale) { scale_.store(scale); }
        void layoutChildren() override
        {
            if (!this->isAutoRanging())
                setScale(calculateNewScale(this->axisLength(), getLowerBound(), getUpperBound()));
            Axis<T>::layoutChildren();
        }
        [[nodiscard]] std::vector<double> minorTickPositions() const override
        {
            std::vector<double> result;
            if (isMinorTickVisible() && getMinorTickCount() > 1)
                for (const auto& value : calculateMinorTickMarks())
                    result.push_back(getDisplayPosition(value));
            return result;
        }
        [[nodiscard]] double minorLength() const override { return getMinorTickLength(); }

    private:
        [[nodiscard]] double offset() const { return this->isVertical() ? this->getHeight() : 0; }
        void boundChanged() { this->requestAxisLayout(); }
        css::OwnedProperty<double> lowerBound_{this, "lowerBound", 0.0, [this] { boundChanged(); }}, upperBound_{this, "upperBound", 100.0, [this] { boundChanged(); }};
        css::StoredProperty<double> scale_{this, "scale", 1.0};
        css::OwnedProperty<std::shared_ptr<util::StringConverter<T>>> tickLabelFormatter_{this, "tickLabelFormatter", nullptr, [this] { this->requestAxisLayout(); }};
        css::StyleableProperty<int> minorTickCount_{this, this, "minorTickCount", "-fx-minor-tick-count", 5, [this] { this->requestAxisLayout(); }};
        css::StyleableProperty<double> minorTickLength_{this, this, "minorTickLength", "-fx-minor-tick-length", 5.0, [this] { this->requestAxisLayout(); }};
        css::StyleableProperty<bool> minorTickVisible_{this, this, "minorTickVisible", "-fx-minor-tick-visible", true, [this] { this->requestAxisLayout(); }};
        double dataMin_ = 0, dataMax_ = 100;
    };
}
