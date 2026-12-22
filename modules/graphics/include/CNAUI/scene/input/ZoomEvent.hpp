// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/scene/input/InputEvents.hpp"

namespace cnaui::scene::input
{
    /// Two or more fingers move apart or together.
    class ZoomEvent : public GestureEvent
    {
    public:
        static const EventType<ZoomEvent> ANY;
        static const EventType<ZoomEvent> ZOOM_STARTED;
        static const EventType<ZoomEvent> ZOOM;
        static const EventType<ZoomEvent> ZOOM_FINISHED;

        ZoomEvent(const EventType<ZoomEvent>& type, geometry::Point2D scene, geometry::Point2D screen, double zoomFactor, double totalZoomFactor, const Modifiers& modifiers, bool direct = true, bool inertia = false)
            : GestureEvent(type, modifiers, scene, screen, direct, inertia), factor_(zoomFactor), total_(totalZoomFactor)
        {
        }
        /// What to multiply the scale with: more than 1 to enlarge.
        [[nodiscard]] double getZoomFactor() const { return factor_; }
        /// Since the gesture began.
        [[nodiscard]] double getTotalZoomFactor() const { return total_; }

    private:
        double factor_, total_;
    };

    inline constexpr EventType<ZoomEvent> ZoomEvent::ANY{GestureEvent::ANY, "ANY_ZOOM"};
    inline constexpr EventType<ZoomEvent> ZoomEvent::ZOOM_STARTED{ZoomEvent::ANY, "ZOOM_STARTED"};
    inline constexpr EventType<ZoomEvent> ZoomEvent::ZOOM{ZoomEvent::ANY, "ZOOM"};
    inline constexpr EventType<ZoomEvent> ZoomEvent::ZOOM_FINISHED{ZoomEvent::ANY, "ZOOM_FINISHED"};
}
