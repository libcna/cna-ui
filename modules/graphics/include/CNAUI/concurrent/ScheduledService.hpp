// SPDX-License-Identifier: MIT
#pragma once

#include <cmath>
#include <limits>

#include "CNAUI/concurrent/Service.hpp"
#include "CNAUI/detail/UiThread.hpp"
#include "CNAUI/util/Callback.hpp"
#include "CNAUI/util/Duration.hpp"

namespace cnaui::concurrent
{
    /// A service that starts again by itself after a while.
    template <typename V>
    class ScheduledService : public Service<V>
    {
    public:
        using typename Worker<V>::Value;
        using Duration = util::Duration;
        /// Computes the period after a failure.
        using BackoffStrategy = util::Callback<const ScheduledService&, Duration>;
        [[nodiscard]] static Duration EXPONENTIAL_BACKOFF_STRATEGY(const ScheduledService& s) { return longer(s, std::exp(s.getCurrentFailureCount())); }
        [[nodiscard]] static Duration LOGARITHMIC_BACKOFF_STRATEGY(const ScheduledService& s) { return longer(s, std::log1p(s.getCurrentFailureCount())); }
        [[nodiscard]] static Duration LINEAR_BACKOFF_STRATEGY(const ScheduledService& s) { return longer(s, s.getCurrentFailureCount()); }

        /// The time before the first run.
        CNAUI_PROPERTY(Duration, Delay, delay)
        /// The time from one start to the next, if the work does not take longer.
        CNAUI_PROPERTY(Duration, Period, period)
        CNAUI_PROPERTY(BackoffStrategy, BackoffStrategy, backoffStrategy)
        CNAUI_PROPERTY(bool, RestartOnFailure, restartOnFailure)
        /// After so many failures it stays FAILED.
        CNAUI_PROPERTY(int, MaximumFailureCount, maximumFailureCount)
        CNAUI_READ_ONLY_PROPERTY(int, CurrentFailureCount, currentFailureCount)
        /// The period with what failures have added.
        CNAUI_READ_ONLY_PROPERTY(Duration, CumulativePeriod, cumulativePeriod)
        CNAUI_PROPERTY(Duration, MaximumCumulativePeriod, maximumCumulativePeriod)
        /// The last result; the value itself is empty while the next run is under way.
        CNAUI_READ_ONLY_PROPERTY(Value, LastValue, lastValue)

        bool cancel() override
        {
            timer_ = {};
            first_ = true;
            return Service<V>::cancel();
        }
        void reset() override
        {
            Service<V>::reset();
            timer_ = {};
            first_ = true;
            currentFailureCount_.store(0);
            lastValue_.store(Value());
        }

    protected:
        ScheduledService()
            : delay_(this, "delay", Duration::ZERO), period_(this, "period", Duration::ZERO), backoffStrategy_(this, "backoffStrategy", BackoffStrategy(&LOGARITHMIC_BACKOFF_STRATEGY)),
              restartOnFailure_(this, "restartOnFailure", true), maximumFailureCount_(this, "maximumFailureCount", std::numeric_limits<int>::max()), currentFailureCount_(this, "currentFailureCount", 0),
              cumulativePeriod_(this, "cumulativePeriod", Duration::ZERO), maximumCumulativePeriod_(this, "maximumCumulativePeriod", Duration::INDEFINITE), lastValue_(this, "lastValue", Value())
        {
        }
        void executeTask(const std::shared_ptr<Task<V>>& task) override
        {
            auto& ui = detail::UiThread::instance();
            double wait = getDelay().toMillis();
            if (std::exchange(first_, false))
                cumulativePeriod_.store(getPeriod());
            else
                wait = getCumulativePeriod().toMillis() - std::chrono::duration<double, std::milli>(ui.frameTime() - lastStart_).count();
            const auto run = [this, task] {
                lastStart_ = detail::UiThread::instance().frameTime();
                Service<V>::executeTask(task);
            };
            if (wait <= 0)
                return run();
            if (!std::isinf(wait))
                timer_ = ui.schedule(std::chrono::milliseconds(static_cast<long long>(std::ceil(wait))), run);
        }
        /// Overrides must call these.
        void succeeded() override
        {
            lastValue_.store(this->getValue());
            cumulativePeriod_.store(getPeriod());
            again();
        }
        void failed() override
        {
            currentFailureCount_.store(getCurrentFailureCount() + 1);
            if (!getRestartOnFailure() || getCurrentFailureCount() >= getMaximumFailureCount())
                return;
            const Duration next = getBackoffStrategy() ? getBackoffStrategy()(*this) : getPeriod();
            cumulativePeriod_.store(next < getMaximumCumulativePeriod() ? next : getMaximumCumulativePeriod());
            again();
        }

    private:
        static Duration longer(const ScheduledService& s, double factor)
        {
            // Without a period, failures would repeat without a pause.
            const double period = s.getPeriod().toMillis();
            return Duration(period > 0 ? period + period * factor : factor * 1000);
        }
        void again()
        {
            if (this->isRunning() || first_)
                return; // a handler has restarted or reset it
            Service<V>::reset();
            this->start();
        }
        css::OwnedProperty<Duration> delay_, period_;
        css::OwnedProperty<BackoffStrategy> backoffStrategy_;
        css::OwnedProperty<bool> restartOnFailure_;
        css::OwnedProperty<int> maximumFailureCount_;
        css::StoredProperty<int> currentFailureCount_;
        css::StoredProperty<Duration> cumulativePeriod_;
        css::OwnedProperty<Duration> maximumCumulativePeriod_;
        css::StoredProperty<Value> lastValue_;
        bool first_ = true;
        std::chrono::steady_clock::time_point lastStart_;
        util::ScopedSubscription timer_;
    };
}
