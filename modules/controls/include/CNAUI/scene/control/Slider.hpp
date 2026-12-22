// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/scene/control/Control.hpp"
#include "CNAUI/util/StringConverter.hpp"

namespace cnaui::scene::control
{
    /// Lets the user choose a number within a range.
    class Slider : public Control
    {
    public:
        explicit Slider(double min = 0, double max = 100, double value = 0);
        CNAUI_PROPERTY(double, Min, min)
        CNAUI_PROPERTY(double, Max, max)
        /// Always between min and max.
        CNAUI_PROPERTY(double, Value, value)
        /// Whether the user is dragging the thumb.
        CNAUI_BOOL_PROPERTY(ValueChanging, valueChanging)
        CNAUI_PROPERTY(geometry::Orientation, Orientation, orientation)
        CNAUI_BOOL_PROPERTY(ShowTickLabels, showTickLabels)
        CNAUI_BOOL_PROPERTY(ShowTickMarks, showTickMarks)
        CNAUI_PROPERTY(double, MajorTickUnit, majorTickUnit)
        /// Number of marks between two major ones.
        CNAUI_PROPERTY(int, MinorTickCount, minorTickCount)
        /// Whether the user can only choose values with a mark.
        CNAUI_BOOL_PROPERTY(SnapToTicks, snapToTicks)
        CNAUI_PROPERTY(double, BlockIncrement, blockIncrement)
        CNAUI_PROPERTY(std::shared_ptr<util::StringConverter<double>>, LabelFormatter, labelFormatter)
        void increment() { adjustValue(getValue() + getBlockIncrement()); }
        void decrement() { adjustValue(getValue() - getBlockIncrement()); }
        /// Sets the value, or the nearest one with a mark if it snaps to ticks.
        void adjustValue(double newValue);
        [[nodiscard]] std::string_view getTypeSelector() const override { return "Slider"; }

        /// Adds VALUE, MIN_VALUE, MAX_VALUE and ORIENTATION; INCREMENT, DECREMENT and SET_VALUE with a number.
        [[nodiscard]] std::any queryAccessibleAttribute(AccessibleAttribute attribute, const std::vector<std::any>& parameters = {}) override;
        void executeAccessibleAction(AccessibleAction action, const std::vector<std::any>& parameters = {}) override;

    protected:
        [[nodiscard]] SkinPtr createDefaultSkin() override;

    private:
        void limit();
        css::OwnedProperty<double> min_, max_, value_;
        css::OwnedProperty<bool> valueChanging_;
        css::StyleableProperty<geometry::Orientation> orientation_;
        css::StyleableProperty<bool> showTickLabels_, showTickMarks_;
        css::StyleableProperty<double> majorTickUnit_;
        css::StyleableProperty<int> minorTickCount_;
        css::StyleableProperty<bool> snapToTicks_;
        css::StyleableProperty<double> blockIncrement_;
        css::OwnedProperty<std::shared_ptr<util::StringConverter<double>>> labelFormatter_;
    };
}
