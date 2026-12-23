// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/detail/CellEditors.hpp"
#include "CNAUI/scene/control/ListView.hpp"

namespace cnaui::scene::control::cell
{
    /// A cell of a ListView that is edited in a combo box.
    template <typename T>
    class ComboBoxListCell : public detail::ComboBoxCell<ListCell<T>, T>
    {
        using Core = detail::ComboBoxCell<ListCell<T>, T>;

    public:

        [[nodiscard]] std::string_view getTypeSelector() const override { return "ComboBoxListCell"; }
        using ConverterPtr = typename Core::ConverterPtr;
        using ItemsPtr = std::shared_ptr<collections::ObservableList<T>>;
        explicit ComboBoxListCell(std::vector<T> items = {}) : ComboBoxListCell(detail::defaultConverter<T>(), detail::listOf(std::move(items))) {}
        explicit ComboBoxListCell(ItemsPtr items) : ComboBoxListCell(detail::defaultConverter<T>(), std::move(items)) {}
        ComboBoxListCell(ConverterPtr converter, ItemsPtr items) : Core(std::move(converter), std::move(items)) { this->getStyleClass().add("combo-box-list-cell"); }
        template <typename... Items>
            requires(sizeof...(Items) > 0 && (std::is_convertible_v<Items, T> && ...))
        explicit ComboBoxListCell(Items... items) : ComboBoxListCell(std::vector<T>{T(std::move(items))...})
        {
        }
        template <typename... Items>
            requires(sizeof...(Items) > 0 && (std::is_convertible_v<Items, T> && ...))
        explicit ComboBoxListCell(ConverterPtr converter, Items... items) : ComboBoxListCell(std::move(converter), detail::listOf(std::vector<T>{T(std::move(items))...}))
        {
        }
        /// A cell factory. Its cells share the list of items.
        [[nodiscard]] static typename ListView<T>::CellFactory forListView(ConverterPtr converter, ItemsPtr items)
        {
            return [converter, items](ListView<T>&) { return std::make_shared<ComboBoxListCell<T>>(converter, items); };
        }
        [[nodiscard]] static typename ListView<T>::CellFactory forListView(ItemsPtr items) { return forListView(detail::defaultConverter<T>(), std::move(items)); }
        [[nodiscard]] static typename ListView<T>::CellFactory forListView(std::vector<T> items) { return forListView(detail::listOf(std::move(items))); }
        template <typename... Items>
            requires(sizeof...(Items) > 0 && (std::is_convertible_v<Items, T> && ...))
        [[nodiscard]] static typename ListView<T>::CellFactory forListView(Items... items) { return forListView(std::vector<T>{T(std::move(items))...}); }
        template <typename... Items>
            requires(sizeof...(Items) > 0 && (std::is_convertible_v<Items, T> && ...))
        [[nodiscard]] static typename ListView<T>::CellFactory forListView(ConverterPtr converter, Items... items) { return forListView(std::move(converter), detail::listOf(std::vector<T>{T(std::move(items))...})); }
    };
}
