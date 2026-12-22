// SPDX-License-Identifier: MIT
#pragma once

#include <string>
#include <type_traits>

#include "CNAUI/event/EventType.hpp"

namespace cnaui::event
{
    class EventTarget;

    /// Base class of all events.
    ///
    /// One event object travels along the whole dispatch chain; its source changes on the way.
    /// (JavaFX copies the event for every source instead.) Source and target are not owned: copy
    /// what you need when keeping data of an event beyond its handler.
    class Event
    {
    public:
        static const EventType<Event> ANY;

        explicit Event(const EventTypeBase& eventType) : eventType_(&eventType) {}
        /// An event that already knows its source and target, which may be pointers, shared pointers, objects or
        /// nullptr. Firing the event replaces both.
        template <typename Source, typename Target>
        Event(Source&& source, Target&& target, const EventTypeBase& eventType) : eventType_(&eventType), source_(targetOf(source)), target_(targetOf(target))
        {
        }
        Event(const Event&) = default;
        Event& operator=(const Event&) = default;
        virtual ~Event() = default;

        [[nodiscard]] const EventTypeBase& getEventType() const { return *eventType_; }
        /// The object whose handler is running.
        [[nodiscard]] EventTarget* getSource() const { return source_; }
        /// The object the event was sent to.
        [[nodiscard]] EventTarget* getTarget() const { return target_; }

        /// Stops the event after the handlers of the current source have run.
        void consume() { consumed_ = true; }
        [[nodiscard]] bool isConsumed() const { return consumed_; }

        [[nodiscard]] virtual std::string toString() const;

        /// Dispatches @p event to @p target along the target's dispatch chain.
        static void fireEvent(EventTarget& target, Event& event);
        static void fireEvent(EventTarget& target, Event&& event) { fireEvent(target, event); }

    protected:
        void setEventType(const EventTypeBase& eventType) { eventType_ = &eventType; }
        /// The event target that @p object is, or nullptr if it is none.
        template <typename Object>
        [[nodiscard]] static EventTarget* targetOf(Object&& object)
        {
            using Plain = std::remove_cvref_t<Object>;
            if constexpr (std::is_null_pointer_v<Plain>)
                return nullptr;
            else if constexpr (requires { object.get(); })
                return targetOf(object.get());
            else if constexpr (std::is_pointer_v<Plain>)
            {
                if constexpr (std::is_convertible_v<std::remove_const_t<std::remove_pointer_t<Plain>>*, EventTarget*>)
                    return const_cast<std::remove_const_t<std::remove_pointer_t<Plain>>*>(object);
                else
                    return nullptr;
            }
            else if constexpr (std::is_convertible_v<Plain*, EventTarget*>)
                return const_cast<Plain*>(&object);
            else
                return nullptr;
        }
        void setSourceAndTarget(EventTarget* source, EventTarget* target)
        {
            source_ = source;
            target_ = target;
        }

    private:
        friend class EventDispatchChain;
        const EventTypeBase* eventType_;
        EventTarget* source_ = nullptr;
        EventTarget* target_ = nullptr;
        bool consumed_ = false;
    };

    inline constexpr EventType<Event> Event::ANY{"EVENT"};
}
