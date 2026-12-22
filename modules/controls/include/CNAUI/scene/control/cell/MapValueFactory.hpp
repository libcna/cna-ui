// SPDX-License-Identifier: MIT
#pragma once

#include <any>
#include <utility>

#include "CNAUI/scene/control/TableColumn.hpp"

namespace cnaui::scene::control::cell
{
    /// A cell value factory for rows that are maps: a std::map, an ObservableMap, or a pointer to one of them. The
    /// values are of the type of the column, properties of it, or a std::any with one of these:
    /// `column->setCellValueFactory(MapValueFactory<Row, std::string>("name"))`.
    template <typename S, typename T, typename Key = std::string>
    class MapValueFactory
    {
    public:
        explicit MapValueFactory(Key key) : key_(std::move(key)) {}
        [[nodiscard]] cnaui::detail::CellValue<T> operator()(const typename TableColumn<S, T>::CellDataFeatures& features) const
        {
            const auto& row = features.getValue();
            if constexpr (requires { *row; })
                return row ? find(*row) : cnaui::detail::CellValue<T>();
            else
                return find(row);
        }

    private:
        [[nodiscard]] cnaui::detail::CellValue<T> find(const auto& map) const
        {
            if constexpr (requires { map.get(key_); })
            {
                const auto* value = map.get(key_);
                return value != nullptr ? convert(*value) : cnaui::detail::CellValue<T>();
            }
            else
            {
                const auto it = map.find(key_);
                return it != map.end() ? convert(it->second) : cnaui::detail::CellValue<T>();
            }
        }
        template <typename V>
        [[nodiscard]] static cnaui::detail::CellValue<T> convert(const V& value)
        {
            if constexpr (std::is_same_v<V, std::any>)
            {
                if (const auto* own = std::any_cast<T>(&value))
                    return *own;
                if (const auto* property = std::any_cast<std::shared_ptr<beans::property::Property<T>>>(&value))
                    return *property;
                return {};
            }
            else
                return value;
        }
        Key key_;
    };
}
