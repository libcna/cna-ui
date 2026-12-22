// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/scene/input/InputEvents.hpp"

namespace cnaui::scene::input
{
    /// Fingers went quickly in one direction and left the screen.
    class SwipeEvent : public GestureEvent
    {
    public:
        static const EventType<SwipeEvent> ANY;
        static const EventType<SwipeEvent> SWIPE_LEFT;
        static const EventType<SwipeEvent> SWIPE_RIGHT;
        static const EventType<SwipeEvent> SWIPE_UP;
        static const EventType<SwipeEvent> SWIPE_DOWN;

        SwipeEvent(const EventType<SwipeEvent>& type, geometry::Point2D scene, geometry::Point2D screen, int touchCount, const Modifiers& modifiers, bool direct = true)
            : GestureEvent(type, modifiers, scene, screen, direct), touchCount_(touchCount)
        {
        }
        [[nodiscard]] int getTouchCount() const { return touchCount_; }

    private:
        int touchCount_;
    };

    inline constexpr EventType<SwipeEvent> SwipeEvent::ANY{GestureEvent::ANY, "ANY_SWIPE"};
    inline constexpr EventType<SwipeEvent> SwipeEvent::SWIPE_LEFT{SwipeEvent::ANY, "SWIPE_LEFT"};
    inline constexpr EventType<SwipeEvent> SwipeEvent::SWIPE_RIGHT{SwipeEvent::ANY, "SWIPE_RIGHT"};
    inline constexpr EventType<SwipeEvent> SwipeEvent::SWIPE_UP{SwipeEvent::ANY, "SWIPE_UP"};
    inline constexpr EventType<SwipeEvent> SwipeEvent::SWIPE_DOWN{SwipeEvent::ANY, "SWIPE_DOWN"};
}
