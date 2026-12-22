// SPDX-License-Identifier: MIT
#pragma once

#include <atomic>
#include <condition_variable>
#include <exception>
#include <memory>
#include <mutex>
#include <optional>
#include <stdexcept>

#include "CNAUI/concurrent/Worker.hpp"

namespace cnaui::concurrent
{
    /// Work that is done once. Make it with std::make_shared and call run() on another thread:
    /// `std::thread([task] { task->run(); }).detach();`, or give it to a Service.
    ///
    /// call() must not touch the user interface; the update functions may be called there.
    template <typename V>
    class Task : public Worker<V>, public std::enable_shared_from_this<Task<V>>
    {
    public:
        using typename Worker<V>::Value;
        using typename WorkerBase::State;
        /// Does the work on this thread. The second time it does nothing.
        void run()
        {
            const auto self = this->shared_from_this();
            if (auto expected = Phase::New; !phase_.compare_exchange_strong(expected, Phase::Running))
                return;
            detail::onUiThread([self] { self->begin(); });
            std::exception_ptr error;
            std::optional<Value> result;
            try
            {
                if constexpr (std::is_void_v<V>)
                {
                    call();
                    result.emplace();
                }
                else
                    result = call();
            }
            catch (...)
            {
                error = std::current_exception();
            }
            if (auto expected = Phase::Running; !phase_.compare_exchange_strong(expected, Phase::Ended))
                return; // cancelled, so nobody wants the result
            {
                const std::scoped_lock lock(mutex_);
                error_ = error;
                result_ = result;
            }
            ended_.notify_all();
            detail::onUiThread([self, error, result = std::move(result)] {
                self->flush();
                if (result)
                    self->value_.store(*result);
                self->exception_.store(error);
                self->changeState(error ? State::FAILED : State::SUCCEEDED);
            });
        }
        /// There is no way to interrupt a thread: call() has to ask isCancelled() from time to time.
        bool cancel() override
        {
            for (auto phase = phase_.load(); phase == Phase::New || phase == Phase::Running;)
                if (phase_.compare_exchange_weak(phase, Phase::Cancelled))
                {
                    {
                        const std::scoped_lock lock(mutex_); // get() may be about to wait
                    }
                    ended_.notify_all();
                    if (const auto self = this->weak_from_this().lock())
                        detail::onUiThread([self] { self->changeState(State::CANCELLED); });
                    else
                        this->changeState(State::CANCELLED);
                    return true;
                }
            return false;
        }
        /// The parameter has no effect, as no thread can be interrupted.
        bool cancel(bool mayInterruptIfRunning)
        {
            (void)mayInterruptIfRunning;
            return cancel();
        }
        [[nodiscard]] bool isCancelled() const { return phase_ == Phase::Cancelled; }
        [[nodiscard]] bool isDone() const { return phase_ == Phase::Cancelled || phase_ == Phase::Ended; }
        /// Waits for the result. It throws what call() has thrown, and std::runtime_error if the
        /// task is cancelled.
        [[nodiscard]] Value get()
        {
            std::unique_lock lock(mutex_);
            ended_.wait(lock, [this] { return isCancelled() || result_ || error_; });
            if (error_)
                std::rethrow_exception(error_);
            if (!result_)
                throw std::runtime_error("Task: it has been cancelled");
            return *result_;
        }

    protected:
        virtual V call() = 0;
        /// These may be called on any thread. Of several updates between two frames the last counts.
        void updateProgress(double workDone, double max)
        {
            update([&](Updates& u) { u.progress = std::pair(workDone, max); });
        }
        void updateMessage(std::string message)
        {
            update([&](Updates& u) { u.message = std::move(message); });
        }
        void updateTitle(std::string title)
        {
            update([&](Updates& u) { u.title = std::move(title); });
        }
        /// A preliminary result.
        void updateValue(Value value)
        {
            update([&](Updates& u) { u.value = std::move(value); });
        }

        /// A task runs once, so its handlers cannot be called again. Letting go of them frees a task whose
        /// handler refers to it, as in `task->setOnSucceeded([task](auto&) { use(task->getValue()); })`.
        void finished() override { this->dropHandlers(); }

    private:
        enum class Phase { New, Running, Ended, Cancelled };
        struct Updates
        {
            std::optional<std::pair<double, double>> progress;
            std::optional<std::string> message, title;
            std::optional<Value> value;
        };
        template <typename F>
        void update(F change)
        {
            bool first = false;
            {
                const std::scoped_lock lock(mutex_);
                change(updates_);
                first = !std::exchange(posted_, true);
            }
            if (!first)
                return;
            if (const auto self = this->weak_from_this().lock())
                detail::onUiThread([self] { self->flush(); });
            else
                flush(); // still in the constructor
        }
        void flush()
        {
            Updates updates;
            {
                const std::scoped_lock lock(mutex_);
                std::swap(updates, updates_);
                posted_ = false;
            }
            if (isCancelled())
                return;
            if (updates.title)
                this->title_.store(*updates.title);
            if (updates.message)
                this->message_.store(*updates.message);
            if (updates.progress)
                this->storeProgress(updates.progress->first, updates.progress->second);
            if (updates.value)
                this->value_.store(*updates.value);
        }
        void begin()
        {
            for (const auto state : {State::SCHEDULED, State::RUNNING})
                if (!isCancelled())
                    this->changeState(state);
        }
        std::atomic<Phase> phase_ = Phase::New;
        std::mutex mutex_;
        std::condition_variable ended_;
        Updates updates_;
        bool posted_ = false;
        std::exception_ptr error_;
        std::optional<Value> result_;
    };
}
