// SPDX-License-Identifier: MIT
#pragma once

#include <functional>
#include <set>
#include <utility>
#include <vector>

#include "CNAUI/beans/Observable.hpp"

namespace cnaui::collections
{
    /// A set that reports its changes, one report per element. Elements are ordered.
    template <typename T>
    class ObservableSet : public beans::Observable
    {
    public:
        struct Change
        {
            const ObservableSet& set;
            const T& element;
            bool added;

            [[nodiscard]] const ObservableSet& getSet() const { return set; }
            [[nodiscard]] bool wasAdded() const { return added; }
            [[nodiscard]] bool wasRemoved() const { return !added; }
            [[nodiscard]] const T& getElement() const { return element; }
            /// nullptr if the element was removed.
            [[nodiscard]] const T* getElementAdded() const { return added ? &element : nullptr; }
            /// nullptr if the element was added.
            [[nodiscard]] const T* getElementRemoved() const { return added ? nullptr : &element; }
        };
        using ChangeFunction = std::function<void(const Change&)>;

        ObservableSet() = default;
        ObservableSet(std::initializer_list<T> items) : items_(items) {}

        using Observable::addListener;
        util::Subscription addListener(ChangeFunction listener) { return changeListeners_.add(std::move(listener)); }

        [[nodiscard]] int size() const { return static_cast<int>(items_.size()); }
        [[nodiscard]] bool isEmpty() const { return items_.empty(); }
        [[nodiscard]] bool contains(const T& item) const { return items_.contains(item); }
        [[nodiscard]] auto begin() const { return items_.begin(); }
        [[nodiscard]] auto end() const { return items_.end(); }

        bool add(const T& item)
        {
            if (!items_.insert(item).second)
                return false;
            fire({*this, item, true});
            return true;
        }
        bool remove(const T& item)
        {
            const auto node = items_.extract(item);
            if (node.empty())
                return false;
            fire({*this, node.value(), false});
            return true;
        }
        void clear()
        {
            for (const auto& item : std::vector<T>(items_.begin(), items_.end()))
                remove(item);
        }

    private:
        void fire(const Change& change)
        {
            fireInvalidation();
            changeListeners_.fire(change);
        }
        std::set<T> items_;
        detail::ListenerList<const Change&> changeListeners_;
    };
}
