// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/detail/CellEditors.hpp"
#include "CNAUI/scene/control/TreeView.hpp"

namespace cnaui::scene::control::cell
{
    /// A cell of a TreeView that is edited in a choice box.
    template <typename T>
    class ChoiceBoxTreeCell : public detail::ChoiceBoxCell<TreeCell<T>, T>
    {
        using Core = detail::ChoiceBoxCell<TreeCell<T>, T>;

    public:

        [[nodiscard]] std::string_view getTypeSelector() const override { return "ChoiceBoxTreeCell"; }
        using ConverterPtr = typename Core::ConverterPtr;
        using ItemsPtr = std::shared_ptr<collections::ObservableList<T>>;
        explicit ChoiceBoxTreeCell(std::vector<T> items = {}) : ChoiceBoxTreeCell(detail::defaultConverter<T>(), detail::listOf(std::move(items))) {}
        explicit ChoiceBoxTreeCell(ItemsPtr items) : ChoiceBoxTreeCell(detail::defaultConverter<T>(), std::move(items)) {}
        ChoiceBoxTreeCell(ConverterPtr converter, ItemsPtr items) : Core(std::move(converter), std::move(items)) { this->getStyleClass().add("choice-box-tree-cell"); }
        template <typename... Items>
            requires(sizeof...(Items) > 0 && (std::is_convertible_v<Items, T> && ...))
        explicit ChoiceBoxTreeCell(Items... items) : ChoiceBoxTreeCell(std::vector<T>{T(std::move(items))...})
        {
        }
        template <typename... Items>
            requires(sizeof...(Items) > 0 && (std::is_convertible_v<Items, T> && ...))
        explicit ChoiceBoxTreeCell(ConverterPtr converter, Items... items) : ChoiceBoxTreeCell(std::move(converter), detail::listOf(std::vector<T>{T(std::move(items))...}))
        {
        }
        /// A cell factory. Its cells share the list of items.
        [[nodiscard]] static typename TreeView<T>::CellFactory forTreeView(ConverterPtr converter, ItemsPtr items)
        {
            return [converter, items](TreeView<T>&) { return std::make_shared<ChoiceBoxTreeCell<T>>(converter, items); };
        }
        [[nodiscard]] static typename TreeView<T>::CellFactory forTreeView(ItemsPtr items) { return forTreeView(detail::defaultConverter<T>(), std::move(items)); }
        [[nodiscard]] static typename TreeView<T>::CellFactory forTreeView(std::vector<T> items) { return forTreeView(detail::listOf(std::move(items))); }
        template <typename... Items>
            requires(sizeof...(Items) > 0 && (std::is_convertible_v<Items, T> && ...))
        [[nodiscard]] static typename TreeView<T>::CellFactory forTreeView(Items... items) { return forTreeView(std::vector<T>{T(std::move(items))...}); }
        template <typename... Items>
            requires(sizeof...(Items) > 0 && (std::is_convertible_v<Items, T> && ...))
        [[nodiscard]] static typename TreeView<T>::CellFactory forTreeView(ConverterPtr converter, Items... items) { return forTreeView(std::move(converter), detail::listOf(std::vector<T>{T(std::move(items))...})); }
    };
}
