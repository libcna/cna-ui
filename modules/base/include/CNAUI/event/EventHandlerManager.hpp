// SPDX-License-Identifier: MIT
#pragma once

#include <functional>
#include <memory>
#include <vector>

#include "CNAUI/beans/property/Property.hpp"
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
            eventHandlerProperty(type, nullptr, {}).set(std::move(handler));
        }
        /// The property behind `setOnXxx`, created when first used. @p bean and @p name count only then.
        template <typename T>
        [[nodiscard]] beans::property::Property<EventHandler<T>>& eventHandlerProperty(const EventType<T>& type, const void* bean, std::string_view name)
        {
            Entry& found = entry(type);
            if (!found.property)
                found.property = std::make_shared<SingleHandler<T>>(found, bean, name);
            return *static_cast<SingleHandler<T>*>(found.property.get());
        }
        template <typename T>
        [[nodiscard]] EventHandler<T> getEventHandler(const EventType<T>& type) const
        {
            for (const auto& found : entries_)
                if (found->type == &type && found->property)
                    return static_cast<const SingleHandler<T>*>(found->property.get())->get();
            return nullptr;
        }

        /// Removes the handlers and filters that were added. Those behind `setOnXxx` stay.
        void removeAll()
        {
            for (const auto& found : entries_)
            {
                found->filters.clear();
                found->handlers.clear();
            }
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
            std::shared_ptr<void> property; ///< SingleHandler<T>, T being the class of the type
        };
        template <typename T>
        class SingleHandler final : public beans::property::Property<EventHandler<T>>
        {
        public:
            SingleHandler(Entry& entry, const void* bean, std::string_view name) : beans::property::Property<EventHandler<T>>(bean, name), entry_(entry) {}

        protected:
            void invalidated() override
            {
                const EventHandler<T>& handler = this->get();
                entry_.single = handler ? std::make_shared<Function>(erase(handler)) : nullptr;
            }

        private:
            Entry& entry_;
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
