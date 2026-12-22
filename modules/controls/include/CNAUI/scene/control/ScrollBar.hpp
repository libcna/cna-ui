// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/scene/control/Control.hpp"

namespace cnaui::scene::control
{
    /// A bar whose thumb shows and changes a value within a range.
    class ScrollBar : public Control
    {
    public:
        ScrollBar();
        CNAUI_PROPERTY(double, Min, min)
        CNAUI_PROPERTY(double, Max, max)
        CNAUI_PROPERTY(double, Value, value)
        CNAUI_PROPERTY(geometry::Orientation, Orientation, orientation)
        /// The visible part of the range, which gives the length of the thumb.
        CNAUI_PROPERTY(double, VisibleAmount, visibleAmount)
        CNAUI_PROPERTY(double, UnitIncrement, unitIncrement)
        CNAUI_PROPERTY(double, BlockIncrement, blockIncrement)
        void increment() { move(getUnitIncrement()); }
        void decrement() { move(-getUnitIncrement()); }
        /// Moves by at most one block towards a position between 0 and 1.
        void adjustValue(double position);
        [[nodiscard]] std::string_view getTypeSelector() const override { return "ScrollBar"; }

        /// Adds VALUE, MIN_VALUE, MAX_VALUE and ORIENTATION; INCREMENT, DECREMENT, BLOCK_INCREMENT, BLOCK_DECREMENT and SET_VALUE with a number.
        [[nodiscard]] std::any queryAccessibleAttribute(AccessibleAttribute attribute, const std::vector<std::any>& parameters = {}) override;
        void executeAccessibleAction(AccessibleAction action, const std::vector<std::any>& parameters = {}) override;

    protected:
        [[nodiscard]] SkinPtr createDefaultSkin() override;

    private:
        void move(double by);
        css::OwnedProperty<double> min_, max_, value_;
        css::OwnedProperty<geometry::Orientation> orientation_;
        css::OwnedProperty<double> visibleAmount_;
        css::StyleableProperty<double> unitIncrement_, blockIncrement_;
    };
}
