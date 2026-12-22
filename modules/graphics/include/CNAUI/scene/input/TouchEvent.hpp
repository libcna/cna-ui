// SPDX-License-Identifier: MIT
#pragma once

#include <vector>

#include "CNAUI/scene/input/InputEvents.hpp"
#include "CNAUI/scene/input/TouchPoint.hpp"

namespace cnaui::scene::input
{
    /// A finger touched the screen, moved or left. When something happens, each finger sends one event to its own
    /// target; these events have the same event set identifier.
    class TouchEvent : public InputEvent
    {
    public:
        static const EventType<TouchEvent> ANY;
        static const EventType<TouchEvent> TOUCH_PRESSED;
        static const EventType<TouchEvent> TOUCH_MOVED;
        static const EventType<TouchEvent> TOUCH_RELEASED;
        /// The finger did not move, but another one did.
        static const EventType<TouchEvent> TOUCH_STATIONARY;

        TouchEvent(const EventType<TouchEvent>& type, TouchPoint point, std::vector<TouchPoint> points, int eventSetId, const Modifiers& modifiers)
            : InputEvent(type, modifiers), point_(std::move(point)), points_(std::move(points)), eventSetId_(eventSetId)
        {
        }
        [[nodiscard]] int getEventSetId() const { return eventSetId_; }
        /// The finger that this event is about.
        [[nodiscard]] TouchPoint getTouchPoint() const { return here(point_); }
        /// All fingers, in the order in which they touched the screen.
        [[nodiscard]] std::vector<TouchPoint> getTouchPoints() const
        {
            std::vector<TouchPoint> result;
            for (const auto& point : points_)
                result.push_back(here(point));
            return result;
        }
        [[nodiscard]] int getTouchCount() const { return static_cast<int>(points_.size()); }

    private:
        /// With coordinates for the source of the event.
        [[nodiscard]] TouchPoint here(TouchPoint point) const;
        TouchPoint point_;
        std::vector<TouchPoint> points_;
        int eventSetId_;
    };

    inline constexpr EventType<TouchEvent> TouchEvent::ANY{InputEvent::ANY, "TOUCH"};
    inline constexpr EventType<TouchEvent> TouchEvent::TOUCH_PRESSED{TouchEvent::ANY, "TOUCH_PRESSED"};
    inline constexpr EventType<TouchEvent> TouchEvent::TOUCH_MOVED{TouchEvent::ANY, "TOUCH_MOVED"};
    inline constexpr EventType<TouchEvent> TouchEvent::TOUCH_RELEASED{TouchEvent::ANY, "TOUCH_RELEASED"};
    inline constexpr EventType<TouchEvent> TouchEvent::TOUCH_STATIONARY{TouchEvent::ANY, "TOUCH_STATIONARY"};
}
