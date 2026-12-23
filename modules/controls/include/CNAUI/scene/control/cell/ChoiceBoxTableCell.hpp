// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/detail/CellEditors.hpp"
#include "CNAUI/scene/control/TableView.hpp"

namespace cnaui::scene::control::cell
{
    /// A cell of a TableView that is edited in a choice box.
    template <typename S, typename T>
    class ChoiceBoxTableCell : public detail::ChoiceBoxCell<TableCell<S, T>, T>
    {
        using Core = detail::ChoiceBoxCell<TableCell<S, T>, T>;

    public:

        [[nodiscard]] std::string_view getTypeSelector() const override { return "ChoiceBoxTableCell"; }
        using ConverterPtr = typename Core::ConverterPtr;
        using ItemsPtr = std::shared_ptr<collections::ObservableList<T>>;
        explicit ChoiceBoxTableCell(std::vector<T> items = {}) : ChoiceBoxTableCell(detail::defaultConverter<T>(), detail::listOf(std::move(items))) {}
        explicit ChoiceBoxTableCell(ItemsPtr items) : ChoiceBoxTableCell(detail::defaultConverter<T>(), std::move(items)) {}
        ChoiceBoxTableCell(ConverterPtr converter, ItemsPtr items) : Core(std::move(converter), std::move(items)) { this->getStyleClass().add("choice-box-table-cell"); }
        template <typename... Items>
            requires(sizeof...(Items) > 0 && (std::is_convertible_v<Items, T> && ...))
        explicit ChoiceBoxTableCell(Items... items) : ChoiceBoxTableCell(std::vector<T>{T(std::move(items))...})
        {
        }
        template <typename... Items>
            requires(sizeof...(Items) > 0 && (std::is_convertible_v<Items, T> && ...))
        explicit ChoiceBoxTableCell(ConverterPtr converter, Items... items) : ChoiceBoxTableCell(std::move(converter), detail::listOf(std::vector<T>{T(std::move(items))...}))
        {
        }
        /// A cell factory. Its cells share the list of items.
        [[nodiscard]] static typename TableColumn<S, T>::CellFactory forTableColumn(ConverterPtr converter, ItemsPtr items)
        {
            return [converter, items](TableColumn<S, T>&) { return std::make_shared<ChoiceBoxTableCell<S, T>>(converter, items); };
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
