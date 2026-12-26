// SPDX-License-Identifier: MIT
#pragma once

#include <algorithm>

#include <functional>
#include <set>
#include <utility>
#include <vector>

#include "CNAUI/beans/Observable.hpp"
#include "CNAUI/detail/ValueText.hpp"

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
        /// The elements as Java writes a set: "[1, 2, 3]", in their order here.
        [[nodiscard]] std::string toString() const { return detail::rangeText(*this); }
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
        /// Set.addAll(): adds the elements that are not there yet, each with a change of its own; true if any was added.
        template <typename Range>
            requires requires(const Range& r) { r.begin(); r.end(); }
        bool addAll(const Range& items)
        {
            bool changed = false;
            for (const auto& item : std::vector<T>(items.begin(), items.end()))
                changed = add(item) || changed;
            return changed;
        }
        /// Set.removeAll(): removes the elements that are given; true if any was removed.
        template <typename Range>
            requires requires(const Range& r) { r.begin(); r.end(); }
        bool removeAll(const Range& items)
        {
            bool changed = false;
            for (const auto& item : std::vector<T>(items.begin(), items.end()))
                changed = remove(item) || changed;
            return changed;
        }
        /// Set.retainAll(): removes the elements that are not given; true if any was removed.
        template <typename Range>
            requires requires(const Range& r) { r.begin(); r.end(); }
        bool retainAll(const Range& items)
        {
            const std::vector<T> keep(items.begin(), items.end());
            bool changed = false;
            for (const auto& item : std::vector<T>(items_.begin(), items_.end()))
                if (std::ranges::find(keep, item) == keep.end())
                    changed = remove(item) || changed;
            return changed;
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
