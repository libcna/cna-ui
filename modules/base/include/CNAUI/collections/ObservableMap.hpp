// SPDX-License-Identifier: MIT
#pragma once

#include <functional>
#include <map>
#include <optional>
#include <utility>
#include <vector>

#include "CNAUI/beans/Observable.hpp"
#include "CNAUI/detail/ValueText.hpp"

namespace cnaui::collections
{
    /// A map that reports its changes, one report per key. Keys are ordered.
    template <typename K, typename V>
    class ObservableMap : public beans::Observable
    {
    public:
        struct Change
        {
            const ObservableMap& map;
            const K& key;
            std::optional<V> valueRemoved;
            std::optional<V> valueAdded;

            [[nodiscard]] const ObservableMap& getMap() const { return map; }
            [[nodiscard]] const K& getKey() const { return key; }
            [[nodiscard]] bool wasAdded() const { return valueAdded.has_value(); }
            [[nodiscard]] bool wasRemoved() const { return valueRemoved.has_value(); }
            [[nodiscard]] const V& getValueAdded() const { return valueAdded.value(); }
            [[nodiscard]] const V& getValueRemoved() const { return valueRemoved.value(); }
        };
        using ChangeFunction = std::function<void(const Change&)>;

        ObservableMap() = default;
        ObservableMap(std::initializer_list<std::pair<const K, V>> items) : items_(items) {}

        using Observable::addListener;
        util::Subscription addListener(ChangeFunction listener) { return changeListeners_.add(std::move(listener)); }

        [[nodiscard]] int size() const { return static_cast<int>(items_.size()); }
        [[nodiscard]] bool isEmpty() const { return items_.empty(); }
        [[nodiscard]] bool containsKey(const K& key) const { return items_.contains(key); }
        /// The value for @p key, or nullptr. The pointer is valid until the next change.
        [[nodiscard]] const V* get(const K& key) const
        {
            const auto it = items_.find(key);
            return it == items_.end() ? nullptr : &it->second;
        }
        [[nodiscard]] auto begin() const { return items_.begin(); }
        /// The entries as Java writes a map: "{a=1, b=2}", in the order of the keys.
        [[nodiscard]] std::string toString() const { return detail::rangeText(*this); }
        [[nodiscard]] auto end() const { return items_.end(); }

        /// Stores a value and returns the previous one. Storing an equal value reports nothing.
        std::optional<V> put(const K& key, V value)
        {
            const auto it = items_.find(key);
            if (it == items_.end())
            {
                items_.emplace(key, value);
                fire({*this, key, std::nullopt, std::move(value)});
                return std::nullopt;
            }
            V old = std::exchange(it->second, value);
            if (!detail::valuesEqual(old, value))
                fire({*this, key, old, std::move(value)});
            return old;
        }
        std::optional<V> remove(const K& key)
        {
            auto node = items_.extract(key);
            if (node.empty())
                return std::nullopt;
            fire({*this, node.key(), node.mapped(), std::nullopt});
            return std::move(node.mapped());
        }
        void clear()
        {
            std::vector<K> keys;
            for (const auto& [key, value] : items_)
                keys.push_back(key);
            for (const auto& key : keys)
                remove(key);
        }

    private:
        void fire(const Change& change)
        {
            fireInvalidation();
            changeListeners_.fire(change);
        }
        std::map<K, V> items_;
        detail::ListenerList<const Change&> changeListeners_;
    };
}
