// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/detail/CellEditors.hpp"
#include "CNAUI/scene/control/TreeTableView.hpp"

namespace cnaui::scene::control::cell
{
    /// A cell of a TreeTableView that is edited in a combo box.
    template <typename S, typename T>
    class ComboBoxTreeTableCell : public detail::ComboBoxCell<TreeTableCell<S, T>, T>
    {
        using Core = detail::ComboBoxCell<TreeTableCell<S, T>, T>;

    public:

        [[nodiscard]] std::string_view getTypeSelector() const override { return "ComboBoxTreeTableCell"; }
        using ConverterPtr = typename Core::ConverterPtr;
        using ItemsPtr = std::shared_ptr<collections::ObservableList<T>>;
        explicit ComboBoxTreeTableCell(std::vector<T> items = {}) : ComboBoxTreeTableCell(detail::defaultConverter<T>(), detail::listOf(std::move(items))) {}
        explicit ComboBoxTreeTableCell(ItemsPtr items) : ComboBoxTreeTableCell(detail::defaultConverter<T>(), std::move(items)) {}
        ComboBoxTreeTableCell(ConverterPtr converter, ItemsPtr items) : Core(std::move(converter), std::move(items)) { this->getStyleClass().add("combo-box-tree-table-cell"); }
        template <typename... Items>
            requires(sizeof...(Items) > 0 && (std::is_convertible_v<Items, T> && ...))
        explicit ComboBoxTreeTableCell(Items... items) : ComboBoxTreeTableCell(std::vector<T>{T(std::move(items))...})
        {
        }
        template <typename... Items>
            requires(sizeof...(Items) > 0 && (std::is_convertible_v<Items, T> && ...))
        explicit ComboBoxTreeTableCell(ConverterPtr converter, Items... items) : ComboBoxTreeTableCell(std::move(converter), detail::listOf(std::vector<T>{T(std::move(items))...}))
        {
        }
        /// A cell factory. Its cells share the list of items.
        [[nodiscard]] static typename TreeTableColumn<S, T>::CellFactory forTreeTableColumn(ConverterPtr converter, ItemsPtr items)
        {
            return [converter, items](TreeTableColumn<S, T>&) { return std::make_shared<ComboBoxTreeTableCell<S, T>>(converter, items); };
        }
        [[nodiscard]] static typename TreeTableColumn<S, T>::CellFactory forTreeTableColumn(ItemsPtr items) { return forTreeTableColumn(detail::defaultConverter<T>(), std::move(items)); }
        [[nodiscard]] static typename TreeTableColumn<S, T>::CellFactory forTreeTableColumn(std::vector<T> items) { return forTreeTableColumn(detail::listOf(std::move(items))); }
        template <typename... Items>
            requires(sizeof...(Items) > 0 && (std::is_convertible_v<Items, T> && ...))
        [[nodiscard]] static typename TreeTableColumn<S, T>::CellFactory forTreeTableColumn(Items... items) { return forTreeTableColumn(std::vector<T>{T(std::move(items))...}); }
        template <typename... Items>
            requires(sizeof...(Items) > 0 && (std::is_convertible_v<Items, T> && ...))
        [[nodiscard]] static typename TreeTableColumn<S, T>::CellFactory forTreeTableColumn(ConverterPtr converter, Items... items) { return forTreeTableColumn(std::move(converter), detail::listOf(std::vector<T>{T(std::move(items))...})); }
    };
}
