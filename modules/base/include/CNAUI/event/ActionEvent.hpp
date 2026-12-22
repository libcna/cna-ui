// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/event/Event.hpp"

namespace cnaui::event
{
    /// Some action happened: a button was fired, a timeline key frame was reached.
    class ActionEvent : public Event
    {
    public:
        static const EventType<ActionEvent> ACTION;
        static const EventType<ActionEvent>& ANY;

        ActionEvent() : Event(ACTION) {}
        template <typename Source, typename Target>
        ActionEvent(Source&& source, Target&& target) : Event(source, target, ACTION)
        {
        }
    };

    inline constexpr EventType<ActionEvent> ActionEvent::ACTION{Event::ANY, "ACTION"};
    inline constexpr const EventType<ActionEvent>& ActionEvent::ANY = ActionEvent::ACTION;
}
