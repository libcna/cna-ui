// SPDX-License-Identifier: MIT
#pragma once

#include <algorithm>
#include <functional>
#include <initializer_list>
#include <span>
#include <stdexcept>
#include <vector>

#include "CNAUI/beans/Observable.hpp"

namespace cnaui::collections
{
    template <typename T>
    class ObservableArray;

    /// Called after a change: the array, whether its size has changed, and the changed range [from, to).
    template <typename T>
    using ArrayChangeListener = std::function<void(const ObservableArray<T>&, bool, int, int)>;

    /// Numbers in one piece of memory that report changes without copies of the old values.
    template <typename T>
    class ObservableArray : public beans::Observable
    {
    public:
        ObservableArray() = default;
        ObservableArray(std::initializer_list<T> items) : items_(items) {}

        using Observable::addListener;
        util::Subscription addListener(ArrayChangeListener<T> listener) { return listeners_.add(std::move(listener)); }

        [[nodiscard]] int size() const { return static_cast<int>(items_.size()); }
        [[nodiscard]] T get(int index) const { return items_[checked(index, 1)]; }
        void set(int index, T value)
        {
            items_[checked(index, 1)] = value;
            fire(false, index, index + 1);
        }
        /// Replaces the elements from @p index on; the size stays.
        void set(int index, std::span<const T> values)
        {
            const auto at = checked(index, values.size());
            std::ranges::copy(values, items_.begin() + static_cast<std::ptrdiff_t>(at));
            if (!values.empty())
                fire(false, index, index + static_cast<int>(values.size()));
        }
        void set(int index, std::span<const T> values, int from, int length) { set(index, part(values, from, length)); }
        void addAll(std::span<const T> values)
        {
            const int from = size();
            items_.insert(items_.end(), values.begin(), values.end());
            if (!values.empty())
                fire(true, from, size());
        }
        void addAll(std::initializer_list<T> values) { addAll(std::span(values.begin(), values.size())); }
        template <typename... Values>
            requires(sizeof...(Values) > 0 && (std::is_arithmetic_v<Values> && ...))
        void addAll(Values... values) { addAll({static_cast<T>(values)...}); }
        /// Adds a part of an array.
        void addAll(std::span<const T> values, int from, int length) { addAll(part(values, from, length)); }
        template <typename... Values>
            requires(sizeof...(Values) > 0 && (std::is_arithmetic_v<Values> && ...))
        void setAll(Values... values) { setAll({static_cast<T>(values)...}); }
        void setAll(std::span<const T> values, int from, int length) { setAll(part(values, from, length)); }
        void setAll(std::span<const T> values)
        {
            const bool resized = values.size() != items_.size();
            items_.assign(values.begin(), values.end());
            if (resized || !values.empty())
                fire(resized, 0, size());
        }
        void setAll(std::initializer_list<T> values) { setAll(std::span(values.begin(), values.size())); }
        /// New elements are 0.
        void resize(int newSize)
        {
            if (newSize < 0)
                throw std::invalid_argument("ObservableArray::resize: negative size");
            const int old = size();
            if (newSize == old)
                return;
            items_.resize(static_cast<std::size_t>(newSize));
            fire(true, std::min(old, newSize), newSize);
        }
        void clear() { resize(0); }
        void ensureCapacity(int capacity) { items_.reserve(static_cast<std::size_t>(std::max(0, capacity))); }
        void trimToSize() { items_.shrink_to_fit(); }

        /// The elements themselves; valid until the next change of the size.
        [[nodiscard]] std::span<const T> asSpan() const { return items_; }
        [[nodiscard]] std::vector<T> toArray() const { return items_; }
        /// Copies into @p destination, which grows if it is too small, and returns it. @{
        std::vector<T>& toArray(std::vector<T>& destination) const { return toArray(0, destination, static_cast<int>(items_.size())); }
        std::vector<T>& toArray(int from, std::vector<T>& destination, int length) const
        {
            const auto source = part(std::span<const T>(items_), from, length);
            if (destination.size() < source.size())
                destination.resize(source.size());
            std::ranges::copy(source, destination.begin());
            return destination;
        }
        /// @}
        void copyTo(int from, std::span<T> target, int targetFrom, int length) const { copyTo(from, part(target, targetFrom, length)); }
        void copyTo(int from, std::span<T> target) const
        {
            const auto at = checked(from, target.size());
            std::copy_n(items_.begin() + static_cast<std::ptrdiff_t>(at), target.size(), target.begin());
        }

    private:
        template <typename U>
        [[nodiscard]] static std::span<U> part(std::span<U> values, int from, int length)
        {
            if (from < 0 || length < 0 || static_cast<std::size_t>(from) + static_cast<std::size_t>(length) > values.size())
                throw std::out_of_range("ObservableArray: the part exceeds the array");
            return values.subspan(static_cast<std::size_t>(from), static_cast<std::size_t>(length));
        }
        [[nodiscard]] std::size_t checked(int index, std::size_t count) const
        {
            if (index < 0 || static_cast<std::size_t>(index) + count > items_.size())
                throw std::out_of_range("ObservableArray: index out of range");
            return static_cast<std::size_t>(index);
        }
        void fire(bool sizeChanged, int from, int to)
        {
            fireInvalidation();
            listeners_.fire(*this, sizeChanged, from, to);
        }
        std::vector<T> items_;
        detail::ListenerList<const ObservableArray&, bool, int, int> listeners_;
    };
    using ObservableFloatArray = ObservableArray<float>;
    using ObservableIntegerArray = ObservableArray<int>;
}
