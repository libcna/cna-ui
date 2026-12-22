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

    Event* EventDispatcher::dispatchEvent(Event& event, EventDispatchChain& tail)
    {
        dispatchCapturingEvent(event);
        if (event.isConsumed() || tail.dispatchEvent(event) == nullptr)
            return nullptr;
        dispatchBubblingEvent(event);
        return event.isConsumed() ? nullptr : &event;
    }

    EventDispatchChain& EventDispatchChain::prepend(EventTarget& source, std::shared_ptr<void> owner)
    {
        elements_.push_back({&source, source.getEventDispatcher(), std::move(owner)});
        return *this;
    }
    EventDispatchChain& EventDispatchChain::prepend(std::shared_ptr<EventDispatcher> dispatcher)
    {
        elements_.push_back({nullptr, std::move(dispatcher), nullptr});
        return *this;
    }
    EventDispatchChain& EventDispatchChain::append(std::shared_ptr<EventDispatcher> dispatcher)
    {
        elements_.insert(elements_.begin(), {nullptr, std::move(dispatcher), nullptr});
        return *this;
    }

    Event* EventDispatchChain::dispatchEvent(Event& event)
    {
        if (elements_.empty())
            return &event;
        // The rest of the chain is what the element passes the event to; afterwards it is whole again.
        struct Taken
        {
            EventDispatchChain& chain;
            Event& event;
            EventTarget* outer;
            Element element;
            ~Taken()
            {
                event.source_ = outer;
                chain.elements_.push_back(std::move(element));
            }
        } const taken{*this, event, event.source_, std::move(elements_.back())};
        elements_.pop_back();
        if (taken.element.source != nullptr)
            event.source_ = taken.element.source;
        return taken.element.dispatcher ? taken.element.dispatcher->dispatchEvent(event, *this) : dispatchEvent(event);
    }

    void EventDispatchChain::dispatch(EventTarget& target, Event& event)
    {
        event.target_ = event.source_ = &target;
        event.consumed_ = false;
        dispatchEvent(event);
    }
}
