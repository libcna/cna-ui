// SPDX-License-Identifier: MIT
#pragma once

#include <cstdint>
#include <functional>
#include <memory>
#include <utility>

#include "CNAUI/detail/ListenerList.hpp"

namespace cnaui::util
{
    /// Identifies a registered listener or handler; the counterpart of `javafx.util.Subscription`.
    ///
    /// Dropping a Subscription does **not** remove the listener, exactly as in JavaFX, so that
    /// `property.addListener(...)` works without storing the result. Hold a ScopedSubscription when
    /// the listener must not outlive an object. A Subscription never keeps its subject alive and
    /// may outlive it.
    class Subscription
    {
    public:
        Subscription() = default;
        explicit Subscription(std::function<void()> unsubscribe)
            : action_(std::make_shared<std::function<void()>>(std::move(unsubscribe)))
        {
        }
        Subscription(std::weak_ptr<detail::ListenerListState> list, std::uint64_t id) : list_(std::move(list)), id_(id) {}
        template <typename Handle>
            requires requires(Handle h) { h.list; h.id; }
        Subscription(Handle handle) : Subscription(std::move(handle.list), handle.id) // NOLINT(google-explicit-constructor)
        {
        }

        /// Ends nothing.
        static const Subscription EMPTY;

        /// Removes the listener. Calling it again, or after the subject is gone, does nothing.
        void unsubscribe()
        {
            if (const auto list = list_.lock())
                list->remove(id_);
            list_.reset();
            if (const auto action = std::exchange(action_, nullptr); action && *action)
            {
                const auto call = std::exchange(*action, nullptr); // shared by copies: runs once
                call();
            }
        }

        /// A Subscription that ends both this one and @p other.
        [[nodiscard]] Subscription and_(Subscription other) const
        {
            return Subscription([first = *this, second = std::move(other)]() mutable {
                first.unsubscribe();
                second.unsubscribe();
            });
        }

        /// A Subscription that ends all the given ones.
        template <typename... Others>
        [[nodiscard]] static Subscription combine(Others... others)
        {
            return Subscription([... all = Subscription(std::move(others))]() mutable { (all.unsubscribe(), ...); });
        }

        [[nodiscard]] bool isActive() const
        {
            if (action_)
                return static_cast<bool>(*action_);
            const auto list = list_.lock();
            return list && list->contains(id_);
        }

    private:
        std::weak_ptr<detail::ListenerListState> list_;
        std::uint64_t id_ = 0;
        std::shared_ptr<std::function<void()>> action_;
    };

    inline const Subscription Subscription::EMPTY{};

    /// RAII owner of a Subscription: unsubscribes when destroyed or reassigned.
    class ScopedSubscription
    {
    public:
        ScopedSubscription() = default;
        ScopedSubscription(Subscription subscription) : subscription_(std::move(subscription)) {} // NOLINT
        ScopedSubscription(ScopedSubscription&& other) noexcept
            : subscription_(std::exchange(other.subscription_, Subscription()))
        {
        }
        ScopedSubscription& operator=(ScopedSubscription&& other) noexcept
        {
            if (this != &other)
            {
                subscription_.unsubscribe();
                subscription_ = std::exchange(other.subscription_, Subscription());
            }
            return *this;
        }
        ~ScopedSubscription() { subscription_.unsubscribe(); }

        void unsubscribe() { subscription_.unsubscribe(); }
        /// Gives the subscription up without ending it.
        Subscription release() { return std::exchange(subscription_, Subscription()); }

    private:
        Subscription subscription_;
    };
}
