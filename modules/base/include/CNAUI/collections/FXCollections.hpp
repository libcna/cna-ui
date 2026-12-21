// SPDX-License-Identifier: MIT
#pragma once

#include <algorithm>
#include <memory>
#include <numeric>
#include <random>
#include <utility>
#include <vector>

#include "CNAUI/collections/ObservableList.hpp"
#include "CNAUI/collections/ObservableMap.hpp"
#include "CNAUI/collections/ObservableSet.hpp"

namespace cnaui::collections
{
    /// Creates shared observable collections, as controls such as ListView take them.
    class FXCollections
    {
    public:
        FXCollections() = delete;

        template <typename T>
        [[nodiscard]] static std::shared_ptr<ObservableList<T>> observableArrayList()
        {
            return std::make_shared<ObservableList<T>>();
        }
        template <typename T>
        [[nodiscard]] static std::shared_ptr<ObservableList<T>> observableArrayList(std::vector<T> items)
        {
            return std::make_shared<ObservableList<T>>(std::move(items));
        }
        template <typename T, typename... Items>
            requires(sizeof...(Items) >= 1 && (std::is_convertible_v<Items &&, T> && ...))
        [[nodiscard]] static std::shared_ptr<ObservableList<T>> observableArrayList(Items&&... items)
        {
            std::vector<T> values;
            (values.push_back(std::forward<Items>(items)), ...);
            return observableArrayList<T>(std::move(values));
        }
        template <typename K, typename V>
        [[nodiscard]] static std::shared_ptr<ObservableMap<K, V>> observableHashMap()
        {
            return std::make_shared<ObservableMap<K, V>>();
        }
        template <typename T, typename... Items>
        [[nodiscard]] static std::shared_ptr<ObservableSet<T>> observableSet(Items&&... items)
        {
            auto set = std::make_shared<ObservableSet<T>>();
            (set->add(std::forward<Items>(items)), ...);
            return set;
        }
        /// Puts @p with in place of every element equal to @p value.
        template <typename T>
        static bool replaceAll(ObservableList<T>& list, const T& value, const T& with)
        {
            auto items = list.asVector();
            if (std::ranges::find(items, value) == items.end())
                return false;
            std::ranges::replace(items, value, with);
            return list.setAll(std::move(items));
        }
        template <typename T>
        static void fill(ObservableList<T>& list, const T& value)
        {
            list.setAll(std::vector<T>(static_cast<std::size_t>(list.size()), value));
        }
        /// Moves every element @p distance places towards the end; the last ones come first.
        template <typename T>
        static void rotate(ObservableList<T>& list, int distance)
        {
            const int size = list.size();
            if (size == 0 || distance % size == 0)
                return;
            std::vector<int> order;
            for (int i = 0; i < size; ++i)
                order.push_back((((i - distance) % size) + size) % size);
            list.permute(order);
        }
        template <typename T, typename Random = std::mt19937>
        static void shuffle(ObservableList<T>& list, Random&& random = Random(std::random_device()()))
        {
            std::vector<int> order(static_cast<std::size_t>(list.size()));
            std::iota(order.begin(), order.end(), 0);
            std::ranges::shuffle(order, random);
            if (order.size() > 1)
                list.permute(order);
        }
        template <typename T, typename... Lists>
        [[nodiscard]] static std::shared_ptr<ObservableList<T>> concat(const ObservableList<T>& first, const Lists&... others)
        {
            auto items = first.asVector();
            (items.insert(items.end(), others.begin(), others.end()), ...);
            return observableArrayList<T>(std::move(items));
        }
        template <typename T, typename... Less>
        static void sort(ObservableList<T>& list, Less... less) { list.sort(less...); }
        template <typename T>
        static void reverse(ObservableList<T>& list)
        {
            std::vector<int> order;
            for (int i = list.size(); i-- > 0;)
                order.push_back(i);
            if (order.size() > 1)
                list.permute(order);
        }
    };
}
