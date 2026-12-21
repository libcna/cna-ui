// SPDX-License-Identifier: MIT
#pragma once

#include <memory>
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
