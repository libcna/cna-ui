// SPDX-License-Identifier: MIT
#include "CNAUI/event/Event.hpp"

#include "CNAUI/event/EventTarget.hpp"

namespace cnaui::event
{
    std::string Event::toString() const
    {
        return "Event[" + std::string(eventType_->getName()) + (consumed_ ? ", consumed]" : "]");
    }

    void Event::fireEvent(EventTarget& target, Event& event)
    {
        EventDispatchChain chain;
        target.buildEventDispatchChain(chain);
        chain.dispatch(target, event);
    }

    EventHandlerManager::Entry& EventHandlerManager::entry(const EventTypeBase& type)
    {
        for (const auto& existing : entries_)
            if (existing->type == &type)
                return *existing;
        entries_.push_back(std::make_shared<Entry>(type));
        return *entries_.back();
    }

    void EventHandlerManager::dispatch(Event& event, bool capturing) const
    {
        for (const auto* type = &event.getEventType(); type != nullptr; type = type->getSuperType())
        {
            std::shared_ptr<Entry> found; // entries_ may grow while a handler runs
            for (const auto& candidate : entries_)
                if (candidate->type == type)
                    found = candidate;
            if (!found)
                continue;
            if (capturing)
            {
                found->filters.fire(event);
                continue;
            }
            found->handlers.fire(event);
            if (const auto single = found->single)
                (*single)(event);
        }
    }

    void EventDispatchChain::append(EventTarget& source, EventDispatcher& dispatcher, std::shared_ptr<void> owner)
    {
        elements_.push_back({&source, &dispatcher, std::move(owner)});
    }

    void EventDispatchChain::dispatch(EventTarget& target, Event& event) const
    {
        event.target_ = &target;
        event.consumed_ = false;
        for (auto it = elements_.rbegin(); it != elements_.rend() && !event.consumed_; ++it)
        {
            event.source_ = it->source;
            it->dispatcher->dispatchCapturingEvent(event);
        }
        for (auto it = elements_.begin(); it != elements_.end() && !event.consumed_; ++it)
        {
            event.source_ = it->source;
            it->dispatcher->dispatchBubblingEvent(event);
        }
    }
}
