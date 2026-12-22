// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/scene/input/InputEvents.hpp"

namespace cnaui::scene::input
{
    /// Two or more fingers turn around each other.
    class RotateEvent : public GestureEvent
    {
    public:
        static const EventType<RotateEvent> ANY;
        static const EventType<RotateEvent> ROTATION_STARTED;
        static const EventType<RotateEvent> ROTATE;
        static const EventType<RotateEvent> ROTATION_FINISHED;

        RotateEvent(const EventType<RotateEvent>& type, geometry::Point2D scene, geometry::Point2D screen, double angle, double totalAngle, const Modifiers& modifiers, bool direct = true, bool inertia = false)
            : GestureEvent(type, modifiers, scene, screen, direct, inertia), angle_(angle), total_(totalAngle)
        {
        }
        /// Degrees since the last event, clockwise.
        [[nodiscard]] double getAngle() const { return angle_; }
        /// Since the gesture began.
        [[nodiscard]] double getTotalAngle() const { return total_; }

    private:
        double angle_, total_;
    };

    inline constexpr EventType<RotateEvent> RotateEvent::ANY{GestureEvent::ANY, "ANY_ROTATE"};
    inline constexpr EventType<RotateEvent> RotateEvent::ROTATION_STARTED{RotateEvent::ANY, "ROTATION_STARTED"};
    inline constexpr EventType<RotateEvent> RotateEvent::ROTATE{RotateEvent::ANY, "ROTATE"};
    inline constexpr EventType<RotateEvent> RotateEvent::ROTATION_FINISHED{RotateEvent::ANY, "ROTATION_FINISHED"};
}
