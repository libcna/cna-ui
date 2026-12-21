// SPDX-License-Identifier: MIT
#pragma once

#include <memory>
#include <vector>

#include "CNAUI/event/Event.hpp"
#include "CNAUI/event/EventHandlerManager.hpp"

namespace cnaui::event
{
    /// Takes part in event dispatch: sees the event on its way down and on its way up.
    class EventDispatcher
    {
    public:
        virtual ~EventDispatcher() = default;
        /// Capturing phase, called from the outermost element towards the target.
        virtual void dispatchCapturingEvent(Event& event) { (void)event; }
        /// Bubbling phase, called from the target towards the outermost element.
        virtual void dispatchBubblingEvent(Event& event) { (void)event; }
    };

    /// The route of one event, from the target outwards. The elements are kept alive meanwhile.
    class EventDispatchChain
    {
    public:
        /// Adds the next outer element. @p owner keeps @p source alive and may be null for objects
        /// that are guaranteed to outlive the dispatch.
        void append(EventTarget& source, EventDispatcher& dispatcher, std::shared_ptr<void> owner);
        void dispatch(EventTarget& target, Event& event) const;

    private:
        struct Element
        {
            EventTarget* source;
            EventDispatcher* dispatcher;
            std::shared_ptr<void> owner;
        };
        std::vector<Element> elements_;
    };

    /// Something events can be sent to.
    class EventTarget : protected EventDispatcher
    {
    public:
        /// Appends this target and everything around it to @p chain.
        virtual void buildEventDispatchChain(EventDispatchChain& chain) = 0;

        /// Handlers run while the event bubbles up from its target. An event reaches a handler
        /// registered for its own type or for any super type of it.
        template <typename T, typename F>
        util::Subscription addEventHandler(const EventType<T>& type, F&& handler)
        {
            return eventHandlers().addEventHandler(type, EventHandler<T>(std::forward<F>(handler)));
        }
        /// Filters run earlier, while the event travels down to its target.
        template <typename T, typename F>
        util::Subscription addEventFilter(const EventType<T>& type, F&& filter)
        {
            return eventHandlers().addEventFilter(type, EventHandler<T>(std::forward<F>(filter)));
        }
        void removeEventHandler(util::Subscription subscription) { subscription.unsubscribe(); }
        void removeEventFilter(util::Subscription subscription) { subscription.unsubscribe(); }

        void fireEvent(Event& event) { Event::fireEvent(*this, event); }
        void fireEvent(Event&& event) { Event::fireEvent(*this, event); }

    protected:
        [[nodiscard]] EventHandlerManager& eventHandlers()
        {
            if (!handlers_)
                handlers_ = std::make_unique<EventHandlerManager>();
            return *handlers_;
        }
        template <typename T>
        void setEventHandler(const EventType<T>& type, EventHandler<T> handler)
        {
            eventHandlers().setEventHandler(type, std::move(handler));
        }
        template <typename T>
        [[nodiscard]] EventHandler<T> getEventHandler(const EventType<T>& type) const
        {
            return handlers_ ? handlers_->getEventHandler(type) : EventHandler<T>();
        }
        template <typename T>
        [[nodiscard]] beans::property::Property<EventHandler<T>>& eventHandlerProperty(const EventType<T>& type, std::string_view name)
        {
            return eventHandlers().eventHandlerProperty(type, this, name);
        }
        void dispatchCapturingEvent(Event& event) override
        {
            if (handlers_)
                handlers_->dispatchCapturing(event);
        }
        void dispatchBubblingEvent(Event& event) override
        {
            if (handlers_)
                handlers_->dispatchBubbling(event);
        }

    private:
        std::unique_ptr<EventHandlerManager> handlers_;
    };
}
