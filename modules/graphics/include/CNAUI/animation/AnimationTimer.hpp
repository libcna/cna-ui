// SPDX-License-Identifier: MIT
#pragma once

#include <memory>

#include "CNAUI/util/Subscription.hpp"

namespace cnaui::animation
{
    /// Calls handle() in every frame while it is started. A timer that is made with std::make_shared
    /// stays alive until it is stopped.
    class AnimationTimer : public std::enable_shared_from_this<AnimationTimer>
    {
    public:
        AnimationTimer() = default;
        AnimationTimer(const AnimationTimer&) = delete;
        AnimationTimer& operator=(const AnimationTimer&) = delete;
        virtual ~AnimationTimer() = default;
        /// @p now is the time of the frame in nanoseconds, the same for all timers.
        virtual void handle(long long now) = 0;
        virtual void start();
        virtual void stop();

    private:
        util::ScopedSubscription timer_;
    };
}
