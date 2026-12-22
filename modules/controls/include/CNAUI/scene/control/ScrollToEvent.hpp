// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/event/Event.hpp"

namespace cnaui::scene::control
{
    /// Tells that a list, tree or table was asked to scroll to a row or a column.
    template <typename T>
    class ScrollToEvent : public event::Event
    {
    public:
        ScrollToEvent(const event::EventType<ScrollToEvent>& type, T target) : Event(type), target_(std::move(target)) {}
        /// For rows; T is int.
        [[nodiscard]] static const event::EventType<ScrollToEvent>& scrollToTopIndex() { return INDEX; }
        /// For columns.
        [[nodiscard]] static const event::EventType<ScrollToEvent>& scrollToColumn() { return COLUMN; }
        [[nodiscard]] const T& getScrollTarget() const { return target_; }

    private:
        static constexpr event::EventType<ScrollToEvent> INDEX{event::Event::ANY, "SCROLL_TO_TOP_INDEX"};
        static constexpr event::EventType<ScrollToEvent> COLUMN{event::Event::ANY, "SCROLL_TO_COLUMN"};
        T target_;
    };
}

/// @internal The handler property of a control for such events.
#define CNAUI_SCROLL_TO_EVENT(Name, Target, TYPE)                                                                                                                                              \
    [[nodiscard]] cnaui::beans::property::Property<cnaui::event::EventHandler<cnaui::scene::control::ScrollToEvent<Target>>>& on##Name##Property()                                              \
    {                                                                                                                                                                                          \
        return this->eventHandlerProperty(cnaui::scene::control::ScrollToEvent<Target>::TYPE(), "on" #Name);                                                                                   \
    }                                                                                                                                                                                          \
    [[nodiscard]] cnaui::event::EventHandler<cnaui::scene::control::ScrollToEvent<Target>> getOn##Name() const { return this->getEventHandler(cnaui::scene::control::ScrollToEvent<Target>::TYPE()); } \
    void setOn##Name(cnaui::event::EventHandler<cnaui::scene::control::ScrollToEvent<Target>> handler) { on##Name##Property().set(std::move(handler)); }
