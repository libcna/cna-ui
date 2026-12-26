// SPDX-License-Identifier: MIT
#pragma once

#include <algorithm>
#include <functional>
#include <memory>
#include <vector>

#include "CNAUI/beans/Observable.hpp"

namespace cnaui::beans::binding
{
    /// The observables that a binding is computed from.
    ///
    /// Subscribes to each one and holds shared ownership of those that offer it (intermediate
    /// bindings). When a dependency without shared ownership is destroyed, @p onLost runs while its
    /// value is still readable; afterwards the binding must not compute again.
    class Dependencies
    {
    public:
        Dependencies() = default;
        Dependencies(const Dependencies&) = delete;
        Dependencies& operator=(const Dependencies&) = delete;

        void set(const std::vector<const Observable*>& observables, const std::function<void()>& onInvalidated,
                 const std::function<void()>& onLost)
        {
            clear();
            add(observables, onInvalidated, onLost);
        }

        /// Listens to more observables, besides those already there.
        void add(const std::vector<const Observable*>& observables, const std::function<void()>& onInvalidated,
                 const std::function<void()>& onLost)
        {
            for (const auto* observable : observables)
            {
                if (observable == nullptr)
                    continue;
                // Listening does not change the observable's value, hence the const_cast.
                auto& target = const_cast<Observable&>(*observable); // NOLINT(cppcoreguidelines-pro-type-const-cast)
                entries_.push_back({observable->selfReference(), observable,
                                    target.addListener(InvalidationListener([onInvalidated](const Observable&) { onInvalidated(); })),
                                    observable->addDisposeListener(onLost)});
            }
        }

        /// Stops listening to each of @p observables once: one bound twice and removed once is still heard, as a listener
        /// added twice to a JavaFX observable and removed once.
        void remove(const std::vector<const Observable*>& observables)
        {
            for (const auto* observable : observables)
                if (const auto it = std::ranges::find(entries_, observable, &Entry::observable); it != entries_.end())
                    entries_.erase(it);
        }

        void clear() { entries_.clear(); }
        [[nodiscard]] bool empty() const { return entries_.empty(); }

    private:
        struct Entry
        {
            std::shared_ptr<const Observable> owner; // declared first: released after unsubscribing
            const Observable* observable;
            util::ScopedSubscription invalidation;
            util::ScopedSubscription disposal;
        };
        std::vector<Entry> entries_;
    };
}
