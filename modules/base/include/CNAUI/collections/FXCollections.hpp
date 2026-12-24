// SPDX-License-Identifier: MIT
#pragma once

#include <algorithm>
#include <memory>
#include <numeric>
#include <random>
#include <set>
#include <utility>
#include <vector>

#include "CNAUI/collections/ObservableArray.hpp"
#include "CNAUI/collections/ObservableList.hpp"
#include "CNAUI/detail/ObservingList.hpp"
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
        /// Without a type the elements have that of the first one, as Java infers it: `observableArrayList(used, free)`.
        /// Texts make a list of std::string. (The first parameter pack only keeps a type from being named here.)
        template <int&... NoExplicitType, typename First, typename... Rest>
            requires(!requires(const std::remove_cvref_t<First>& list) { list.data(); list.size(); list.begin(); } || std::is_convertible_v<First &&, std::string>)
        [[nodiscard]] static auto observableArrayList(First&& first, Rest&&... rest)
        {
            using T = std::conditional_t<std::is_convertible_v<First&&, std::string>, std::string, std::decay_t<First>>;
            std::vector<T> values;
            values.push_back(std::forward<First>(first));
            (values.push_back(std::forward<Rest>(rest)), ...);
            return observableArrayList<T>(std::move(values));
        }
        /// A list that also reports a change (Change::wasUpdated()) when one of the observables changes that
        /// @p extractor returns for an element: `[](const PersonPtr& p) { return std::vector<beans::Observable*>{&p->name}; }`.
        template <typename T, typename Extractor>
            requires std::is_invocable_r_v<std::vector<beans::Observable*>, Extractor&, const T&>
        [[nodiscard]] static std::shared_ptr<ObservableList<T>> observableArrayList(Extractor extractor)
        {
            return std::make_shared<detail::ObservingList<T>>(std::move(extractor), std::vector<T>());
        }
        template <typename T, typename Extractor>
            requires std::is_invocable_r_v<std::vector<beans::Observable*>, Extractor&, const T&>
        [[nodiscard]] static std::shared_ptr<ObservableList<T>> observableList(std::vector<T> items, Extractor extractor)
        {
            return std::make_shared<detail::ObservingList<T>>(std::move(extractor), std::move(items));
        }
        /// JavaFX wraps the given list or map; here its elements are copied.
        template <typename T>
        [[nodiscard]] static std::shared_ptr<ObservableList<T>> observableList(std::vector<T> items)
        {
            return observableArrayList<T>(std::move(items));
        }
        template <typename Map>
        [[nodiscard]] static auto observableMap(const Map& items)
        {
            auto map = std::make_shared<ObservableMap<typename Map::key_type, typename Map::mapped_type>>();
            for (const auto& [key, value] : items)
                map->put(key, value);
            return map;
        }
        /// Empty collections that nobody can change.
        template <typename T>
        [[nodiscard]] static std::shared_ptr<const ObservableList<T>> emptyObservableList()
        {
            return std::make_shared<const ObservableList<T>>();
        }
        template <typename T>
        [[nodiscard]] static std::shared_ptr<const ObservableSet<T>> emptyObservableSet()
        {
            return std::make_shared<const ObservableSet<T>>();
        }
        template <typename K, typename V>
        [[nodiscard]] static std::shared_ptr<const ObservableMap<K, V>> emptyObservableMap()
        {
            return std::make_shared<const ObservableMap<K, V>>();
        }
        template <typename T>
        [[nodiscard]] static std::shared_ptr<const ObservableList<T>> singletonObservableList(T item)
        {
            return std::make_shared<const ObservableList<T>>(std::vector<T>{std::move(item)});
        }
        template <typename... Items>
        [[nodiscard]] static std::shared_ptr<ObservableFloatArray> observableFloatArray(Items... items)
        {
            return std::shared_ptr<ObservableFloatArray>(new ObservableFloatArray{static_cast<float>(items)...});
        }
        template <typename... Items>
        [[nodiscard]] static std::shared_ptr<ObservableIntegerArray> observableIntegerArray(Items... items)
        {
            return std::shared_ptr<ObservableIntegerArray>(new ObservableIntegerArray{static_cast<int>(items)...});
        }
        /// Copies the elements over the first ones of @p target, which must have at least as many.
        template <typename T>
        static void copy(ObservableList<T>& target, const std::vector<T>& source)
        {
            auto items = target.asVector();
            if (items.size() < source.size())
                throw std::out_of_range("Source does not fit in dest");
            std::ranges::copy(source, items.begin());
            target.setAll(std::move(items));
        }
        template <typename K, typename V>
        [[nodiscard]] static std::shared_ptr<ObservableMap<K, V>> observableHashMap()
        {
            return std::make_shared<ObservableMap<K, V>>();
        }
        /// JavaFX wraps the given set; here its elements are copied.
        template <typename T>
        [[nodiscard]] static std::shared_ptr<ObservableSet<T>> observableSet(const std::set<T>& items)
        {
            auto set = std::make_shared<ObservableSet<T>>();
            for (const auto& item : items)
                set->add(item);
            return set;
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
            const auto same = [&value](const T& item) { return detail::valuesEqual(item, value); };
            if (std::ranges::none_of(items, same))
                return false;
            std::ranges::replace_if(items, same, with);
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
            std::vector<T> items; // reported as a replacement of everything, as in JavaFX
            for (int i = 0; i < size; ++i)
                items.push_back(list.get((((i - distance) % size) + size) % size));
            list.setAll(std::move(items));
        }
        template <typename T, typename Random = std::mt19937>
        static void shuffle(ObservableList<T>& list, Random&& random = Random(std::random_device()()))
        {
            std::vector<T> items = list.asVector(); // reported as a replacement of everything, as in JavaFX
            std::ranges::shuffle(items, random);
            if (items.size() > 1)
                list.setAll(std::move(items));
        }
        /// All elements of some lists in a new one.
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
            // Reported as a replacement of everything, as JavaFX does for this, rotate() and shuffle().
            std::vector<T> items(list.asVector().rbegin(), list.asVector().rend());
            if (items.size() > 1)
                list.setAll(std::move(items));
        }
    };
}
