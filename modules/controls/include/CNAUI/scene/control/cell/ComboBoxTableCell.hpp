// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/detail/CellEditors.hpp"
#include "CNAUI/scene/control/TableView.hpp"

namespace cnaui::scene::control::cell
{
    /// A cell of a TableView that is edited in a combo box.
    template <typename S, typename T>
    class ComboBoxTableCell : public detail::ComboBoxCell<TableCell<S, T>, T>
    {
        using Core = detail::ComboBoxCell<TableCell<S, T>, T>;

    public:

        [[nodiscard]] std::string_view getTypeSelector() const override { return "ComboBoxTableCell"; }
        using ConverterPtr = typename Core::ConverterPtr;
        using ItemsPtr = std::shared_ptr<collections::ObservableList<T>>;
        explicit ComboBoxTableCell(std::vector<T> items = {}) : ComboBoxTableCell(detail::defaultConverter<T>(), detail::listOf(std::move(items))) {}
        explicit ComboBoxTableCell(ItemsPtr items) : ComboBoxTableCell(detail::defaultConverter<T>(), std::move(items)) {}
        ComboBoxTableCell(ConverterPtr converter, ItemsPtr items) : Core(std::move(converter), std::move(items)) { this->getStyleClass().add("combo-box-table-cell"); }
        template <typename... Items>
            requires(sizeof...(Items) > 0 && (std::is_convertible_v<Items, T> && ...))
        explicit ComboBoxTableCell(Items... items) : ComboBoxTableCell(std::vector<T>{T(std::move(items))...})
        {
        }
        template <typename... Items>
            requires(sizeof...(Items) > 0 && (std::is_convertible_v<Items, T> && ...))
        explicit ComboBoxTableCell(ConverterPtr converter, Items... items) : ComboBoxTableCell(std::move(converter), detail::listOf(std::vector<T>{T(std::move(items))...}))
        {
        }
        /// A cell factory. Its cells share the list of items.
        [[nodiscard]] static typename TableColumn<S, T>::CellFactory forTableColumn(ConverterPtr converter, ItemsPtr items)
        {
            return [converter, items](TableColumn<S, T>&) { return std::make_shared<ComboBoxTableCell<S, T>>(converter, items); };
        }
        [[nodiscard]] static typename TableColumn<S, T>::CellFactory forTableColumn(ItemsPtr items) { return forTableColumn(detail::defaultConverter<T>(), std::move(items)); }
        [[nodiscard]] static typename TableColumn<S, T>::CellFactory forTableColumn(std::vector<T> items) { return forTableColumn(detail::listOf(std::move(items))); }
        template <typename... Items>
            requires(sizeof...(Items) > 0 && (std::is_convertible_v<Items, T> && ...))
        [[nodiscard]] static typename TableColumn<S, T>::CellFactory forTableColumn(Items... items) { return forTableColumn(std::vector<T>{T(std::move(items))...}); }
        template <typename... Items>
            requires(sizeof...(Items) > 0 && (std::is_convertible_v<Items, T> && ...))
        [[nodiscard]] static typename TableColumn<S, T>::CellFactory forTableColumn(ConverterPtr converter, Items... items) { return forTableColumn(std::move(converter), detail::listOf(std::vector<T>{T(std::move(items))...})); }
    };
}
