// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/concurrent/Task.hpp"

namespace cnaui::concurrent
{
    /// Work that can be done again and again: every start makes a new Task. Use it on the UI thread.
    template <typename V>
    class Service : public Worker<V>
    {
    public:
        using typename WorkerBase::State;
        using typename Worker<V>::Value;
        /// Runs a function on another thread, for example in a thread pool.
        using Executor = std::function<void(std::function<void()>)>;
        /// Without one, each task gets a thread of its own.
        CNAUI_PROPERTY(Executor, Executor, executor)
        CNAUI_ON_EVENT(Ready, WorkerStateEvent, WORKER_STATE_READY)

        /// Throws std::logic_error unless the state is READY.
        virtual void start()
        {
            if (this->getState() != State::READY)
                throw std::logic_error("Service: it can only be started in the state READY");
            task_ = createTask();
            if (!task_)
                throw std::logic_error("Service: createTask() returned nothing");
            const auto& task = *task_;
            follow(task.titleProperty(), this->title_);
            follow(task.messageProperty(), this->message_);
            follow(task.workDoneProperty(), this->workDone_);
            follow(task.totalWorkProperty(), this->totalWork_);
            follow(task.progressProperty(), this->progress_);
            follow(task.valueProperty(), this->value_);
            follow(task.exceptionProperty(), this->exception_);
            links_.emplace_back(task_->stateProperty().subscribe([this](State state) {
                if (state != State::READY && state != State::SCHEDULED)
                    this->changeState(state);
            }));
            this->changeState(State::SCHEDULED);
            if (this->getState() == State::SCHEDULED) // a handler may have cancelled it
                executeTask(task_);
        }
        bool cancel() override
        {
            const auto state = this->getState();
            if (state == State::SUCCEEDED || state == State::FAILED || state == State::CANCELLED)
                return false;
            if (const auto task = task_)
                return task->cancel();
            this->changeState(State::CANCELLED);
            return true;
        }
        /// Cancels a running task and starts a new one.
        virtual void restart()
        {
            if (this->isRunning())
                cancel();
            Service::reset();
            start();
        }
        /// Goes back to the state READY; throws std::logic_error while a task is running.
        virtual void reset()
        {
            if (this->isRunning())
                throw std::logic_error("Service: it cannot be reset while it is running");
            links_.clear();
            task_.reset();
            this->title_.store({});
            this->message_.store({});
            this->storeProgress(-1, -1);
            this->value_.store(Value());
            this->exception_.store(nullptr);
            this->changeState(State::READY);
        }

    protected:
        Service() : executor_(this, "executor", nullptr) {}
        /// Called on the UI thread: read here what the task needs from the user interface.
        [[nodiscard]] virtual std::shared_ptr<Task<V>> createTask() = 0;
        virtual void executeTask(const std::shared_ptr<Task<V>>& task)
        {
            auto run = [task]() mutable {
                task->run();
                // The task has properties, so its last owner should not be this thread.
                detail::onUiThread([last = std::move(task)] {});
            };
            getExecutor() ? getExecutor()(std::move(run)) : detail::onNewThread(std::move(run));
        }

    private:
        template <typename T>
        void follow(const beans::property::ReadOnlyProperty<T>& from, css::StoredProperty<T>& to)
        {
            links_.emplace_back(const_cast<beans::property::ReadOnlyProperty<T>&>(from).subscribe([&to](const T& value) { to.store(value); }));
        }
        css::OwnedProperty<Executor> executor_;
        std::shared_ptr<Task<V>> task_;
        std::vector<util::ScopedSubscription> links_;
    };
}
