// SPDX-License-Identifier: MIT
#pragma once

#include <memory>
#include <type_traits>
#include <vector>

#include "CNAUI/beans/property/Property.hpp"
#include "CNAUI/event/Event.hpp"
#include "CNAUI/event/EventHandlerManager.hpp"

namespace cnaui::event
{
    class EventDispatchChain;

    /// Takes part in event dispatch: sees the event on its way down and on its way up.
    class EventDispatcher
    {
    public:
        virtual ~EventDispatcher() = default;
        /// Handles the event and passes it to @p tail, the elements nearer to the target. Returns the
        /// event, or nullptr to stop it. The implementation here calls the two methods below around
        /// tail.dispatchEvent().
        virtual Event* dispatchEvent(Event& event, EventDispatchChain& tail);

    protected:
        /// Capturing phase, called from the outermost element towards the target.
        virtual void dispatchCapturingEvent(Event& event) { (void)event; }
        /// Bubbling phase, called from the target towards the outermost element.
        virtual void dispatchBubblingEvent(Event& event) { (void)event; }
    };

    /// The route of one event. The elements are kept alive meanwhile.
    class EventDispatchChain
    {
    public:
        /// Adds the next outer element, with the source that its handlers see. @p owner keeps @p source
        /// alive and may be null for objects that are guaranteed to outlive the dispatch.
        EventDispatchChain& prepend(EventTarget& source, std::shared_ptr<void> owner);
        /// Adds a dispatcher around the others, or at the end next to the target. The source of the
        /// event does not change there.
        /// @{
        EventDispatchChain& prepend(std::shared_ptr<EventDispatcher> dispatcher);
        EventDispatchChain& append(std::shared_ptr<EventDispatcher> dispatcher);
        /// @}
        /// Passes the event to the outermost element. Returns nullptr if the event was stopped.
        Event* dispatchEvent(Event& event);

    private:
        friend class Event;
        struct Element
        {
            EventTarget* source;
            std::shared_ptr<EventDispatcher> dispatcher;
            std::shared_ptr<void> owner;
        };
        void dispatch(EventTarget& target, Event& event);
        std::vector<Element> elements_; ///< the outermost one is the last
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
        /// What events for this target go through. A dispatcher of the application gets them instead of
        /// the handlers of the target; it may pass them on to the one that was set before. Nodes,
        /// scenes and windows make these public.
        /// @{
        [[nodiscard]] beans::property::Property<std::shared_ptr<EventDispatcher>>& eventDispatcherProperty()
        {
            if (!dispatcher_)
                dispatcher_ = std::make_unique<beans::property::Property<std::shared_ptr<EventDispatcher>>>(this, "eventDispatcher", ownDispatcher());
            return *dispatcher_;
        }
        [[nodiscard]] std::shared_ptr<EventDispatcher> getEventDispatcher() { return dispatcher_ ? dispatcher_->get() : ownDispatcher(); }
        void setEventDispatcher(std::shared_ptr<EventDispatcher> dispatcher) { eventDispatcherProperty().set(std::move(dispatcher)); }
        /// A function `Event*(Event&, EventDispatchChain& tail)`.
        template <typename F>
            requires std::is_invocable_r_v<Event*, F&, Event&, EventDispatchChain&>
        void setEventDispatcher(F dispatch)
        {
            class Function final : public EventDispatcher
            {
            public:
                explicit Function(F function) : function_(std::move(function)) {}
                Event* dispatchEvent(Event& event, EventDispatchChain& tail) override { return function_(event, tail); }

            private:
                F function_;
            };
            setEventDispatcher(std::shared_ptr<EventDispatcher>(std::make_shared<Function>(std::move(dispatch))));
        }
        /// @}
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
        friend class EventDispatchChain;
        /// This object, not owned.
        [[nodiscard]] std::shared_ptr<EventDispatcher> ownDispatcher() { return {std::shared_ptr<void>(), static_cast<EventDispatcher*>(this)}; }
        std::unique_ptr<EventHandlerManager> handlers_;
        std::unique_ptr<beans::property::Property<std::shared_ptr<EventDispatcher>>> dispatcher_;
    };
}
