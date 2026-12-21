// SPDX-License-Identifier: MIT
#pragma once

#include <functional>
#include <memory>
#include <vector>

#include "CNAUI/detail/ListenerList.hpp"
#include "CNAUI/event/Event.hpp"
#include "CNAUI/event/EventHandler.hpp"
#include "CNAUI/util/Subscription.hpp"

namespace cnaui::event
{
    /// Stores the event handlers and filters of one event target.
    ///
    /// For one event the handlers of the most specific type run first, then those of its super
    /// types. Within a type they run in the order of registration, and the single handler set by a
    /// `setOnXxx` method last. Consuming the event does not skip the remaining handlers here; it
    /// stops the event from reaching the next target.
    class EventHandlerManager
    {
    public:
        template <typename T>
        util::Subscription addEventHandler(const EventType<T>& type, EventHandler<T> handler)
        {
            return entry(type).handlers.add(erase(std::move(handler)));
        }
        template <typename T>
        util::Subscription addEventFilter(const EventType<T>& type, EventHandler<T> filter)
        {
            return entry(type).filters.add(erase(std::move(filter)));
        }
        /// Sets or, with an empty handler, clears the one handler behind `setOnXxx`.
        template <typename T>
        void setEventHandler(const EventType<T>& type, EventHandler<T> handler)
        {
            entry(type).single = handler ? std::make_shared<Function>(erase(std::move(handler))) : nullptr;
        }

        void dispatchCapturing(Event& event) const { dispatch(event, true); }
        void dispatchBubbling(Event& event) const { dispatch(event, false); }

    private:
        using Function = std::function<void(Event&)>;
        struct Entry
        {
            explicit Entry(const EventTypeBase& entryType) : type(&entryType) {}
            const EventTypeBase* type;
            detail::ListenerList<Event&> filters;
            detail::ListenerList<Event&> handlers;
            std::shared_ptr<Function> single;
        };

        template <typename T>
        [[nodiscard]] static Function erase(EventHandler<T> handler)
        {
            // An event type may be declared for a base class of what is really fired (Event::ANY),
            // never for an unrelated class, so the cast follows the type hierarchy.
            return [call = std::move(handler)](Event& event) { call.handle(static_cast<T&>(event)); };
        }
        Entry& entry(const EventTypeBase& type);
        void dispatch(Event& event, bool capturing) const;

        std::vector<std::shared_ptr<Entry>> entries_;
    };
}
