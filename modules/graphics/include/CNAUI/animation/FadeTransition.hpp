// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/animation/Transition.hpp"

namespace cnaui::animation
{
    /// Changes the opacity of a node.
    class FadeTransition final : public Transition
    {
    public:
        explicit FadeTransition(util::Duration duration = util::Duration(400), scene::NodePtr node = nullptr);
        /// Without one, the node of the transition around this one is used.
        CNAUI_PROPERTY(scene::NodePtr, Node, node)
        CNAUI_PROPERTY(util::Duration, Duration, duration)
        /// Where it starts; NaN stands for the value at the start.
        CNAUI_PROPERTY(double, FromValue, fromValue)
        /// Where it ends; NaN stands for "start value plus the by value".
        CNAUI_PROPERTY(double, ToValue, toValue)
        CNAUI_PROPERTY(double, ByValue, byValue)

    protected:
        void prepare() override;
        void interpolate(double fraction) override;

    private:
        css::OwnedProperty<scene::NodePtr> node_;
        css::OwnedProperty<util::Duration> duration_;
        css::OwnedProperty<double> fromValue_, toValue_, byValue_;
        scene::NodePtr target_;
        double start_ = 0, end_ = 0;
    };
}
