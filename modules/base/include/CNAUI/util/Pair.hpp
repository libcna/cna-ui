// SPDX-License-Identifier: MIT
#pragma once

#include <utility>

namespace cnaui::util
{
    /// A name, or another key, and a value.
    template <typename K, typename V>
    class Pair
    {
    public:
        Pair(K key, V value) : key_(std::move(key)), value_(std::move(value)) {}
        [[nodiscard]] const K& getKey() const { return key_; }
        [[nodiscard]] const V& getValue() const { return value_; }
        friend bool operator==(const Pair&, const Pair&) = default;

    private:
        K key_;
        V value_;
    };
    template <typename K, typename V>
    Pair(K, V) -> Pair<K, V>;
}
