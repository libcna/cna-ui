// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/animation/Animation.hpp"
#include "CNAUI/animation/Interpolator.hpp"
#include "CNAUI/scene/Node.hpp"

namespace cnaui::animation
{
    /// Base class of the ready-made animations. For one of your own, call setCycleDuration() in the
    /// constructor and override interpolate().
    class Transition : public Animation
    {
    public:
        CNAUI_PROPERTY(InterpolatorPtr, Interpolator, interpolator)

    protected:
        explicit Transition(double targetFramerate = 0) : Animation(targetFramerate), interpolator_(this, "interpolator", Interpolator::EASE_BOTH) {}
        /// Shows the state at a progress from 0 to 1, to which the interpolator has been applied.
        virtual void interpolate(double fraction) = 0;
        void showTime(double time) override;
        /// The interpolator in use. A change while the transition runs takes effect at once.
        [[nodiscard]] InterpolatorPtr getCachedInterpolator() const { return getInterpolator(); }
        /// The node of the SequentialTransition or ParallelTransition around this one.
        [[nodiscard]] scene::NodePtr getParentTargetNode() const { return parentNode_ ? parentNode_() : nullptr; }

    private:
        friend class ParentAnimation;
        css::OwnedProperty<InterpolatorPtr> interpolator_;
        std::function<scene::NodePtr()> parentNode_;
    };
}
