// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/animation/Transition.hpp"

namespace cnaui::animation
{
    /// Does nothing for a while, and then calls onFinished.
    class PauseTransition final : public Transition
    {
    public:
        explicit PauseTransition(util::Duration duration = util::Duration(400));
        CNAUI_PROPERTY(util::Duration, Duration, duration)

    protected:
        void interpolate(double) override {}

    private:
        css::OwnedProperty<util::Duration> duration_;
    };
}
