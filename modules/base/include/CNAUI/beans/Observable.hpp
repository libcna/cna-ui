// SPDX-License-Identifier: MIT
#pragma once

#include <functional>
#include <memory>

#include "CNAUI/detail/ListenerList.hpp"
#include "CNAUI/util/Subscription.hpp"

namespace cnaui::beans
{
    class Observable;

    /// Called when an Observable may have changed. See Observable for when that is.
    using InvalidationListener = std::function<void(const Observable&)>;

    /// Something whose content can become invalid.
    ///
    /// Invalidation is lazy, as in JavaFX: after one notification no further one is sent until the
    /// value has been read again. Observables are identities: they are neither copied nor moved.
    class Observable
    {
    public:
        Observable() = default;
        Observable(const Observable&) = delete;
        Observable& operator=(const Observable&) = delete;
        virtual ~Observable() = default;

        util::Subscription addListener(InvalidationListener listener)
        {
            return invalidationListeners_.add(std::move(listener));
        }
        /// Removes a listener by the Subscription that addListener() returned for it. C++ function
        /// objects have no identity, so JavaFX's removal by listener object cannot be offered.
        void removeListener(util::Subscription subscription) { subscription.unsubscribe(); }

        /// Calls @p callback on every invalidation.
        util::Subscription subscribe(std::function<void()> callback)
        {
            return invalidationListeners_.add([call = std::move(callback)](const Observable&) { call(); });
        }

        /// @internal Notifies once, while the last value can still be read, that this object is about
        /// to be destroyed. Bindings use it to detach instead of dangling.
        util::Subscription addDisposeListener(std::function<void()> listener) const
        {
            return disposeListeners_.add(std::move(listener));
        }
        /// @internal Shared ownership of this object when it has any; bindings hold it so that an
        /// intermediate expression lives as long as whatever was bound to it.
        [[nodiscard]] virtual std::shared_ptr<const Observable> selfReference() const { return nullptr; }

    protected:
        void fireInvalidation() const { invalidationListeners_.fire(*this); }
        void fireDisposed() const { disposeListeners_.fire(); }
        [[nodiscard]] bool hasInvalidationListeners() const { return !invalidationListeners_.empty(); }

    private:
        mutable detail::ListenerList<const Observable&> invalidationListeners_;
        mutable detail::ListenerList<> disposeListeners_;
    };
}
