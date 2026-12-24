// SPDX-License-Identifier: MIT
#pragma once

#include <optional>

#include "CNAUI/geometry/Point3D.hpp"

#include "CNAUI/animation/Transition.hpp"

namespace cnaui::animation
{
    /// Rotates a node. There is no axis: the node turns in the plane.
    class RotateTransition final : public Transition
    {
    public:
        explicit RotateTransition(util::Duration duration = util::Duration(400), scene::NodePtr node = nullptr);
        /// Without one, the node of the transition around this one is used.
        CNAUI_PROPERTY(scene::NodePtr, Node, node)
        CNAUI_PROPERTY(util::Duration, Duration, duration)
        /// Where it starts; NaN stands for the value at the start.
        CNAUI_PROPERTY(double, FromAngle, fromAngle)
        /// Where it ends; NaN stands for "start value plus the by value".
        CNAUI_PROPERTY(double, ToAngle, toAngle)
        CNAUI_PROPERTY(double, ByAngle, byAngle)
        /// The axis to turn about, which the node takes as its rotationAxis; none (null in JavaFX): the node's own.
        CNAUI_PROPERTY(std::optional<geometry::Point3D>, Axis, axis)

    protected:
        void prepare() override;
        void interpolate(double fraction) override;

    private:
        css::OwnedProperty<scene::NodePtr> node_;
        css::OwnedProperty<util::Duration> duration_;
        css::OwnedProperty<double> fromAngle_, toAngle_, byAngle_;
        css::OwnedProperty<std::optional<geometry::Point3D>> axis_;
        scene::NodePtr target_;
        double start_ = 0, end_ = 0;
    };
}
