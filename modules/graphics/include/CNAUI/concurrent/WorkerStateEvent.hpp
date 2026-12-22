// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/event/Event.hpp"

namespace cnaui::concurrent
{
    /// Tells that a Task or a Service, the source of the event, has reached a state.
    class WorkerStateEvent : public event::Event
    {
    public:
        static const event::EventType<WorkerStateEvent> ANY;
        static const event::EventType<WorkerStateEvent> WORKER_STATE_READY, WORKER_STATE_SCHEDULED, WORKER_STATE_RUNNING, WORKER_STATE_SUCCEEDED, WORKER_STATE_CANCELLED, WORKER_STATE_FAILED;
        explicit WorkerStateEvent(const event::EventType<WorkerStateEvent>& type) : Event(type) {}
        template <typename Worker>
        WorkerStateEvent(Worker&& worker, const event::EventType<WorkerStateEvent>& type) : Event(worker, worker, type)
        {
        }
    };
    inline constexpr event::EventType<WorkerStateEvent> WorkerStateEvent::ANY{Event::ANY, "WORKER_STATE"};
    inline constexpr event::EventType<WorkerStateEvent> WorkerStateEvent::WORKER_STATE_READY{ANY, "WORKER_STATE_READY"};
    inline constexpr event::EventType<WorkerStateEvent> WorkerStateEvent::WORKER_STATE_SCHEDULED{ANY, "WORKER_STATE_SCHEDULED"};
    inline constexpr event::EventType<WorkerStateEvent> WorkerStateEvent::WORKER_STATE_RUNNING{ANY, "WORKER_STATE_RUNNING"};
    inline constexpr event::EventType<WorkerStateEvent> WorkerStateEvent::WORKER_STATE_SUCCEEDED{ANY, "WORKER_STATE_SUCCEEDED"};
    inline constexpr event::EventType<WorkerStateEvent> WorkerStateEvent::WORKER_STATE_CANCELLED{ANY, "WORKER_STATE_CANCELLED"};
    inline constexpr event::EventType<WorkerStateEvent> WorkerStateEvent::WORKER_STATE_FAILED{ANY, "WORKER_STATE_FAILED"};
}
