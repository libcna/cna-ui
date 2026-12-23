// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/scene/chart/ValueAxis.hpp"

namespace cnaui::scene::chart
{
    /// An axis for numbers with tick marks at equal distances. `NumberAxis` stands for JavaFX's axis
    /// of `Number`; the values are of type double.
    class NumberAxis : public ValueAxis<double>
    {
    public:
        [[nodiscard]] std::string_view getTypeSelector() const override { return "NumberAxis"; }
        NumberAxis() = default;
        NumberAxis(double lowerBound, double upperBound, double tickUnit) : ValueAxis(lowerBound, upperBound) { setTickUnit(tickUnit); }
        NumberAxis(const std::string& axisLabel, double lowerBound, double upperBound, double tickUnit) : NumberAxis(lowerBound, upperBound, tickUnit) { setLabel(axisLabel); }
        /// Whether an automatic range always contains zero.
        CNAUI_BOOL_PROPERTY(ForceZeroInRange, forceZeroInRange)
        /// Distance of the tick marks; an automatic range sets it.
        CNAUI_PROPERTY(double, TickUnit, tickUnit)

        /// Writes numbers with as many decimal places as the tick unit has, between two texts.
        class DefaultFormatter : public util::StringConverter<double>
        {
        public:
            /// @param axis must outlive the formatter.
            explicit DefaultFormatter(const NumberAxis& axis, std::string prefix = {}, std::string suffix = {}) : axis_(axis), prefix_(std::move(prefix)), suffix_(std::move(suffix)) {}
            [[nodiscard]] std::string toString(const double& value) const override;
            [[nodiscard]] double fromString(const std::string& text) const override;

        private:
            const NumberAxis& axis_;
            std::string prefix_, suffix_;
        };

    protected:
        using ValueAxis::autoRange;
        [[nodiscard]] std::any autoRange(double minValue, double maxValue, double length, double labelSize) const override;
        void setRange(const std::any& range, bool animate) override;
        [[nodiscard]] std::any getRange() const override;
        [[nodiscard]] std::vector<double> calculateTickValues(double length, const std::any& range) const override;
        [[nodiscard]] std::vector<double> calculateMinorTickMarks() const override;
        [[nodiscard]] std::string getTickMarkLabel(const double& value) const override;
        [[nodiscard]] std::vector<std::string> labelsFor(double length) const override;

    private:
        struct Range
        {
            double lower, upper, unit;
        };
        [[nodiscard]] std::string format(double value, double unit) const;
        css::OwnedProperty<bool> forceZeroInRange_{this, "forceZeroInRange", true, [this] { requestAxisLayout(); }};
        css::StyleableProperty<double> tickUnit_{this, this, "tickUnit", "-fx-tick-unit", 5.0, [this] { requestAxisLayout(); }};
    };
}
