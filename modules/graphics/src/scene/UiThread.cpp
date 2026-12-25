// SPDX-License-Identifier: MIT
#include "CNAUI/detail/UiThread.hpp"
#include <string>
#include <stdexcept>
#include <sstream>

#include <exception>

namespace cnaui::detail
{
    void UiThread::check(std::string_view refusal) const
    {
        if (!attached_ || isCurrent())
            return;
        // JavaFX names the thread; a C++ thread has no name, so its id stands for it.
        std::ostringstream thread;
        thread << std::this_thread::get_id();
        throw std::logic_error(std::string(refusal) + "; currentThread = " + thread.str());
    }

    UiThread& UiThread::instance()
    {
        // Never destroyed, for threads of the application may still use it while the program ends.
        static auto& thread = *new UiThread;
        return thread;
    }

    void UiThread::attach()
    {
        id_ = std::this_thread::get_id();
        attached_ = true;
        now_ = Clock::now();
    }

    void UiThread::detach()
    {
        attached_ = false;
        timers_.clear(); // running animations own themselves through their timers
        std::vector<std::function<void()>> actions;
        const std::scoped_lock lock(mutex_);
        actions.swap(posted_);
    }

    void UiThread::post(std::function<void()> action)
    {
        const std::scoped_lock lock(mutex_);
        posted_.push_back(std::move(action));
    }

    void UiThread::guarded(const std::function<void()>& action)
    {
        try
        {
            action();
        }
        catch (...)
        {
            if (!onException_)
                throw;
            onException_(std::current_exception());
        }
    }

    void UiThread::pump(Clock::time_point now)
    {
        now_ = now;
        std::vector<std::function<void()>> actions;
        {
            const std::scoped_lock lock(mutex_);
            actions.swap(posted_); // what these post runs in the next frame
        }
        for (const auto& action : actions)
            guarded(action);
        guarded([&] { timers_.fire(std::chrono::duration_cast<std::chrono::nanoseconds>(now.time_since_epoch()).count()); });
    }

    util::Subscription UiThread::schedule(std::chrono::milliseconds delay, std::function<void()> action)
    {
        struct Pending
        {
            util::Subscription timer;
        };
        const auto pending = std::make_shared<Pending>();
        const long long due = std::chrono::duration_cast<std::chrono::nanoseconds>((now_ + delay).time_since_epoch()).count();
        pending->timer = addTimer([pending, due, action = std::move(action)](long long now) {
            if (now < due)
                return;
            const auto run = action; // ending the timer destroys this function object
            pending->timer.unsubscribe();
            run();
        });
        return pending->timer;
    }
}
