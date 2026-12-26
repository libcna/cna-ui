// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/animation/Transition.hpp"

namespace cnaui::animation
{
    /// Moves a node through translateX and translateY.
    class TranslateTransition final : public Transition
    {
    public:
        explicit TranslateTransition(util::Duration duration = util::Duration(400), scene::NodePtr node = nullptr);
        /// Without one, the node of the transition around this one is used.
        CNAUI_PROPERTY(scene::NodePtr, Node, node)
        CNAUI_PROPERTY(util::Duration, Duration, duration)
        /// Where it starts; NaN stands for the value at the start.
        CNAUI_PROPERTY(double, FromX, fromX)
        CNAUI_PROPERTY(double, FromY, fromY)
        /// Where it ends; NaN stands for "start value plus the by value".
        CNAUI_PROPERTY(double, ToX, toX)
        CNAUI_PROPERTY(double, ToY, toY)
        CNAUI_PROPERTY(double, ByX, byX)
        CNAUI_PROPERTY(double, ByY, byY)
        /** The Z axis, as X and Y: from, to and by; NaN for from and to leaves the current value, as in JavaFX 21 (TransitionZLab). */
        CNAUI_PROPERTY(double, FromZ, fromZ)
        CNAUI_PROPERTY(double, ToZ, toZ)
        CNAUI_PROPERTY(double, ByZ, byZ)

    protected:
        void prepare() override;
        void interpolate(double fraction) override;

    private:
        css::OwnedProperty<scene::NodePtr> node_;
        css::OwnedProperty<util::Duration> duration_;
        css::OwnedProperty<double> fromX_, fromY_, toX_, toY_, byX_, byY_, fromZ_, toZ_, byZ_;
        scene::NodePtr target_;
        double startX_ = 0, startY_ = 0, endX_ = 0, endY_ = 0, startZ_ = 0, endZ_ = 0;
    };
}
