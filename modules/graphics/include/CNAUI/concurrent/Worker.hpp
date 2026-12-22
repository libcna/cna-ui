// SPDX-License-Identifier: MIT
#pragma once

#include <exception>
#include <string>
#include <variant>

#include "CNAUI/concurrent/WorkerStateEvent.hpp"
#include "CNAUI/detail/PropertyMacros.hpp"
#include "CNAUI/event/EventHandler.hpp"
#include "CNAUI/event/EventTarget.hpp"

namespace cnaui::concurrent
{
    /// What the state of all workers has in common, whatever their results are.
    class WorkerBase : public event::EventTarget
    {
    public:
        enum class State { READY, SCHEDULED, RUNNING, SUCCEEDED, CANCELLED, FAILED };

        CNAUI_READ_ONLY_PROPERTY(State, State, state)
        /// What call() has thrown; std::rethrow_exception() gives it back.
        CNAUI_READ_ONLY_PROPERTY(std::exception_ptr, Exception, exception)
        /// -1 if unknown, as are the total work and the progress.
        CNAUI_READ_ONLY_PROPERTY(double, WorkDone, workDone)
        CNAUI_READ_ONLY_PROPERTY(double, TotalWork, totalWork)
        /// From 0 to 1, for a ProgressBar.
        CNAUI_READ_ONLY_PROPERTY(double, Progress, progress)
        /// Whether it is scheduled or running.
        CNAUI_READ_ONLY_BOOL_PROPERTY(Running, running)
        CNAUI_READ_ONLY_PROPERTY(std::string, Message, message)
        CNAUI_READ_ONLY_PROPERTY(std::string, Title, title)
        /// Ends the work; false if it has ended already.
        virtual bool cancel() = 0;
        void buildEventDispatchChain(event::EventDispatchChain& chain) override { chain.prepend(*this, nullptr); }

        CNAUI_ON_EVENT(Scheduled, WorkerStateEvent, WORKER_STATE_SCHEDULED)
        CNAUI_ON_EVENT(Running, WorkerStateEvent, WORKER_STATE_RUNNING)
        CNAUI_ON_EVENT(Succeeded, WorkerStateEvent, WORKER_STATE_SUCCEEDED)
        CNAUI_ON_EVENT(Cancelled, WorkerStateEvent, WORKER_STATE_CANCELLED)
        CNAUI_ON_EVENT(Failed, WorkerStateEvent, WORKER_STATE_FAILED)

    protected:
        WorkerBase();
        /// Each one is called on the UI thread after the handlers of the event.
        virtual void ready() {}
        virtual void scheduled() {}
        virtual void running() {}
        virtual void succeeded() {}
        virtual void cancelled() {}
        virtual void failed() {}
        /// @internal Called after the last state has been reached and told.
        virtual void finished() {}
        /// Forgets all event handlers and filters.
        void dropHandlers();
        void changeState(State state);
        void storeProgress(double workDone, double totalWork);

        css::StoredProperty<State> state_;
        css::StoredProperty<std::exception_ptr> exception_;
        css::StoredProperty<double> workDone_, totalWork_, progress_;
        css::StoredProperty<bool> running_;
        css::StoredProperty<std::string> message_, title_;
    };

    /// Work with a result of type V that is done on another thread. Its properties belong to the UI
    /// thread. V may be void.
    template <typename V>
    class Worker : public WorkerBase
    {
    public:
        using Value = std::conditional_t<std::is_void_v<V>, std::monostate, V>;
        /// The result; a default value before there is one.
        CNAUI_READ_ONLY_PROPERTY(Value, Value, value)

    protected:
        Worker() : value_(this, "value", Value()) {}
        css::StoredProperty<Value> value_;
    };
}

namespace cnaui::detail
{
    /// Runs @p action now if this is the UI thread, else later there.
    void onUiThread(std::function<void()> action);
    /// Runs @p action on a thread of its own, which does not keep the program from ending.
    void onNewThread(std::function<void()> action);
}
