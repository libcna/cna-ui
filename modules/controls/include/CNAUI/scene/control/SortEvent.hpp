// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/event/Event.hpp"

namespace cnaui::scene::control
{
    /// Sent to a table before it sorts its rows. Consuming it prevents that.
    template <typename C>
    class SortEvent : public event::Event
    {
    public:
        explicit SortEvent(C* source) : Event(SORT), source_(source) {}
        [[nodiscard]] static const event::EventType<SortEvent>& sortEvent() { return SORT; }
        [[nodiscard]] C* getSource() const { return source_; }

    private:
        static constexpr event::EventType<SortEvent> SORT{event::Event::ANY, "SORT_EVENT"};
        C* source_;
    };
}
