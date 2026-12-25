// SPDX-License-Identifier: MIT
#pragma once

#include <atomic>
#include <chrono>
#include <exception>
#include <functional>
#include <mutex>
#include <thread>
#include <string_view>
#include <vector>

#include "CNAUI/detail/ListenerList.hpp"
#include "CNAUI/util/Subscription.hpp"

namespace cnaui::detail
{
    /// The one thread that may touch scenes, its queue of posted actions and its frame timers.
    class UiThread
    {
    public:
        using Clock = std::chrono::steady_clock;
        static UiThread& instance();

        /// Declares the calling thread to be the UI thread.
        void attach();
        void detach();
        [[nodiscard]] bool isAttached() const { return attached_; }
        [[nodiscard]] bool isCurrent() const { return attached_ && id_.load() == std::this_thread::get_id(); }
        /// Throws std::logic_error, JavaFX's IllegalStateException, saying @p refusal and naming the calling thread,
        /// when a UI thread is declared and the caller is another one.
        void check(std::string_view refusal) const;

        /// Runs @p action on the UI thread later, in the order of the calls. Any thread may call it.
        void post(std::function<void()> action);
        /// Runs the posted actions and the timers of one frame.
        void pump(Clock::time_point now = Clock::now());

        /// Calls @p timer once per frame with a time stamp in nanoseconds.
        util::Subscription addTimer(std::function<void(long long)> timer) { return timers_.add(std::move(timer)); }
        /// Calls @p action after @p delay unless the subscription is ended before.
        util::Subscription schedule(std::chrono::milliseconds delay, std::function<void()> action);
        [[nodiscard]] Clock::time_point frameTime() const { return now_; }

        /// Where exceptions go that posted actions and timers throw; by default they are rethrown.
        void setExceptionHandler(std::function<void(std::exception_ptr)> handler) { onException_ = std::move(handler); }

    private:
        void guarded(const std::function<void()>& action);
        std::atomic<bool> attached_ = false;
        std::atomic<std::thread::id> id_;
        std::mutex mutex_;
        std::vector<std::function<void()>> posted_;
        ListenerList<long long> timers_;
        Clock::time_point now_ = Clock::now();
        std::function<void(std::exception_ptr)> onException_;
    };
}
