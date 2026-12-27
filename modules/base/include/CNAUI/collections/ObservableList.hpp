// SPDX-License-Identifier: MIT
#pragma once

#include <algorithm>
#include <functional>
#include <initializer_list>
#include <memory>
#include <numeric>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "CNAUI/beans/Observable.hpp"
#include "CNAUI/collections/ListChangeListener.hpp"
#include "CNAUI/detail/ValueText.hpp"

namespace cnaui::collections
{
    /// A list that reports its changes; the counterpart of `javafx.collections.ObservableList`.
    ///
    /// Elements are read through const access and changed only through the methods, so that no
    /// change can go unnoticed. Indexes are `int` as in JavaFX; an index outside the list throws
    /// std::out_of_range. `remove(Object)` and `remove(int)` would be ambiguous for a list of
    /// numbers in C++, so the second one is called removeAt().
    template <typename T>
    class ObservableList : public beans::Observable
    {
    public:
        using value_type = T;
        using Change = typename ListChangeListener<T>::Change;
        using ChangeFunction = typename ListChangeListener<T>::Function;
        using const_iterator = typename std::vector<T>::const_iterator;

        ObservableList() = default;
        ObservableList(std::initializer_list<T> items) : items_(items) {}
        explicit ObservableList(std::vector<T> items) : items_(std::move(items)) {}

        using Observable::addListener;
        util::Subscription addListener(ChangeFunction listener) { return changeListeners_.add(std::move(listener)); }

        [[nodiscard]] int size() const { return static_cast<int>(items_.size()); }
        [[nodiscard]] bool isEmpty() const { return items_.empty(); }
        [[nodiscard]] const T& get(int index) const { return items_[checked(index, size())]; }
        [[nodiscard]] const T& operator[](int index) const { return get(index); }
        [[nodiscard]] const T& getFirst() const { return get(0); }
        [[nodiscard]] const T& getLast() const { return get(size() - 1); }
        [[nodiscard]] const_iterator begin() const { return items_.begin(); }
        [[nodiscard]] const_iterator end() const { return items_.end(); }
        [[nodiscard]] const std::vector<T>& asVector() const { return items_; }
        /// The elements as Java writes a list: "[1, 2, 3]".
        [[nodiscard]] std::string toString() const { return detail::rangeText(*this); }

        /// Index of the first equal element, or -1. Elements are compared as Java's equals() does (NaN is found).
        [[nodiscard]] int indexOf(const T& item) const
        {
            const auto it = std::ranges::find_if(items_, [&item](const T& element) { return detail::valuesEqual(element, item); });
            return it == items_.end() ? -1 : static_cast<int>(it - items_.begin());
        }
        [[nodiscard]] bool contains(const T& item) const { return indexOf(item) >= 0; }

        void add(T item) { insert(size(), one(std::move(item))); }
        void add(int index, T item) { insert(index, one(std::move(item))); }
        void addAll(std::vector<T> items) { insert(size(), std::move(items)); }
        void addAll(int index, std::vector<T> items) { insert(index, std::move(items)); }
        /// Adds one or more items, each convertible to T, as the varargs of Java do: `getChildren().addAll(label, button)`,
        /// `getChildren().addAll(box)`. In a list of numbers a number at the front is an item too: `sizes.addAll(11, 13, 16)`.
        template <typename... Items>
            requires(sizeof...(Items) >= 1 && (std::is_convertible_v<Items &&, T> && ...) &&
                     (std::is_arithmetic_v<T> || !std::is_integral_v<std::remove_cvref_t<std::tuple_element_t<0, std::tuple<Items...>>>>))
        void addAll(Items&&... items)
        {
            insert(size(), pack(std::forward<Items>(items)...));
        }

        /// Replaces the element at @p index and returns the old one.
        T set(int index, T item)
        {
            const auto at = checked(index, size());
            T old = items_[at];
            replaceRange(index, index + 1, one(std::move(item)));
            return old;
        }
        /// Replaces the whole content. Reported even when the new content equals the old one.
        bool setAll(std::vector<T> items)
        {
            if (items.empty() && items_.empty())
                return false;
            replaceRange(0, size(), std::move(items));
            return true;
        }
        template <typename... Items>
            requires(sizeof...(Items) >= 1 && (std::is_convertible_v<Items &&, T> && ...))
        bool setAll(Items&&... items)
        {
            return setAll(pack(std::forward<Items>(items)...));
        }

        /// Removes the first element equal to @p item.
        bool remove(const T& item)
        {
            const int index = indexOf(item);
            if (index < 0)
                return false;
            removeAt(index);
            return true;
        }
        T removeAt(int index)
        {
            const auto at = checked(index, size());
            T old = items_[at];
            replaceRange(index, index + 1, {});
            return old;
        }
        /// Removes the elements [from, to).
        void remove(int from, int to)
        {
            if (from > to)
                throw std::out_of_range("ObservableList: from > to");
            if (from < to)
                replaceRange(from, to, {});
        }
        /// Removes every element for which @p predicate holds, one after the other with a report for each, as the
        /// list of JavaFX does.
        template <typename Predicate>
            requires std::is_invocable_r_v<bool, Predicate&, const T&>
        bool removeIf(Predicate predicate)
        {
            bool any = false;
            for (int i = 0; i < size();)
                if (predicate(items_[static_cast<std::size_t>(i)]))
                {
                    removeAt(i);
                    any = true;
                }
                else
                    ++i;
            return any;
        }

        /// Replaces each element with what @p operation gives for it, one after the other with a report for each, as the
        /// list of JavaFX does (List.replaceAll; tools/javafx-probes/ListOpsLab).
        template <typename Operation>
            requires std::is_invocable_r_v<T, Operation&, const T&>
        void replaceAll(Operation operation)
        {
            for (int i = 0; i < size(); ++i)
                set(i, operation(items_[static_cast<std::size_t>(i)]));
        }

    private:
        /// Removes every element for which @p predicate holds; one report describes them all.
        template <typename Predicate>
        bool removeWhere(Predicate predicate)
        {
            std::vector<T> kept;
            std::vector<typename Change::Part> parts;
            bool inRun = false;
            for (const auto& item : items_)
            {
                if (!predicate(item))
                {
                    kept.push_back(item);
                    inRun = false;
                    continue;
                }
                if (!inRun)
                    parts.push_back({static_cast<int>(kept.size()), static_cast<int>(kept.size()), {}, {}, false});
                parts.back().removed.push_back(item);
                inRun = true;
            }
            if (parts.empty())
                return false;
            onProposedChange({}, -1, -1);
            items_ = std::move(kept);
            fire(parts);
            return true;
        }

    public:
        bool removeAll(const std::vector<T>& items)
        {
            return removeWhere([&items](const T& item) { return std::ranges::any_of(items, [&item](const T& other) { return detail::valuesEqual(item, other); }); });
        }
        template <typename... Items>
            requires(sizeof...(Items) > 0 && (std::is_convertible_v<Items &&, T> && ...))
        bool removeAll(Items&&... items)
        {
            return removeAll(std::vector<T>{T(std::forward<Items>(items))...});
        }
        bool retainAll(const std::vector<T>& items)
        {
            return removeWhere([&items](const T& item) { return std::ranges::none_of(items, [&item](const T& other) { return detail::valuesEqual(item, other); }); });
        }
        template <typename... Items>
            requires(sizeof...(Items) > 0 && (std::is_convertible_v<Items &&, T> && ...))
        bool retainAll(Items&&... items)
        {
            return retainAll(std::vector<T>{T(std::forward<Items>(items))...});
        }
        void clear()
        {
            if (!items_.empty())
                replaceRange(0, size(), {});
        }

        /// Sorts stably and reports a permutation.
        template <typename Less = std::less<>>
        void sort(Less less = {})
        {
            if (items_.size() < 2)
                return;
            std::vector<int> order(items_.size());
            std::iota(order.begin(), order.end(), 0);
            std::ranges::stable_sort(order, [&](int a, int b) {
                return less(items_[static_cast<std::size_t>(a)], items_[static_cast<std::size_t>(b)]);
            });
            permute(order);
        }

        /// Reorders the list: element `order[i]` moves to position i. Reports a permutation.
        void permute(const std::vector<int>& order)
        {
            if (order.size() != items_.size())
                throw std::invalid_argument("ObservableList::permute: wrong size");
            onProposedPermutation();
            std::vector<T> sorted;
            sorted.reserve(items_.size());
            std::vector<int> permutation(order.size(), -1);
            for (std::size_t i = 0; i < order.size(); ++i)
            {
                const auto from = checked(order[i], size());
                if (permutation[from] != -1)
                    throw std::invalid_argument("ObservableList::permute: not a permutation");
                permutation[from] = static_cast<int>(i);
                sorted.push_back(items_[from]);
            }
            items_ = std::move(sorted);
            fire({{0, size(), {}, std::move(permutation), false}});
        }

        /// Reports that the element at @p index changed internally (JavaFX: extractor updates).
        void fireUpdated(int index)
        {
            (void)checked(index, size());
            fire({{index, index + 1, {}, {}, true}});
        }

    protected:
        /// Called before a change is made. @p items replace the range [from, to); from is -1 when
        /// elements are only removed at several places. An exception vetoes the change.
        virtual void onProposedChange(const std::vector<T>& items, int from, int to)
        {
            (void)items;
            (void)from;
            (void)to;
        }
        /// Called before the elements are put into another order. An exception vetoes it.
        virtual void onProposedPermutation() {}
        /// Called after every change and before the listeners.
        virtual void onChanged(Change& change) { (void)change; }

        using Part = typename Change::Part;

        [[nodiscard]] static std::vector<T> one(T item)
        {
            std::vector<T> items;
            items.push_back(std::move(item));
            return items;
        }
        template <typename... Items>
        [[nodiscard]] static std::vector<T> pack(Items&&... items)
        {
            std::vector<T> result;
            result.reserve(sizeof...(Items));
            (result.push_back(std::forward<Items>(items)), ...);
            return result;
        }
        [[nodiscard]] static std::size_t checked(int index, int limit)
        {
            if (index < 0 || index >= limit)
                throw std::out_of_range("Index: " + std::to_string(index) + ", Size: " + std::to_string(limit));
            return static_cast<std::size_t>(index);
        }

        void insert(int index, std::vector<T> items)
        {
            (void)checked(index, size() + 1);
            if (!items.empty())
                replaceRange(index, index, std::move(items));
        }

        void replaceRange(int from, int to, std::vector<T> items)
        {
            (void)checked(from, size() + 1);
            (void)checked(to, size() + 1);
            onProposedChange(items, from, to);
            const auto first = items_.begin() + from;
            const auto last = items_.begin() + to;
            Part part{from, from + static_cast<int>(items.size()), std::vector<T>(first, last), {}, false};
            const auto at = items_.erase(first, last);
            items_.insert(at, std::make_move_iterator(items.begin()), std::make_move_iterator(items.end()));
            std::vector<Part> parts;
            parts.push_back(std::move(part));
            fire(parts);
        }

    private:
        void fire(const std::vector<Part>& parts)
        {
            {
                Change change(*this, parts);
                onChanged(change);
            }
            fireInvalidation();
            // Each listener walks its own copy, so that one of them cannot exhaust it for the others.
            changeListeners_.fire(parts);
        }

        /// Adapts the shared part list to one Change per listener.
        class Listeners
        {
        public:
            explicit Listeners(const ObservableList& owner) : owner_(&owner) {}
            util::Subscription add(ChangeFunction listener)
            {
                return list_.add([owner = owner_, call = std::move(listener)](const std::vector<Part>& parts) {
                    Change change(*owner, parts);
                    call(change);
                });
            }
            void fire(const std::vector<Part>& parts) const { list_.fire(parts); }

        private:
            const ObservableList* owner_;
            detail::ListenerList<const std::vector<Part>&> list_;
        };

        std::vector<T> items_;
        Listeners changeListeners_{*this};
    };

    template <typename T>
    std::vector<T> ListChangeListener<T>::Change::getAddedSubList() const
    {
        if (!wasAdded())
            return {};
        const auto& items = list_->asVector();
        return std::vector<T>(items.begin() + getFrom(), items.begin() + getTo());
    }
}
