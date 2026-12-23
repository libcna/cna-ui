// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/detail/CellEditors.hpp"
#include "CNAUI/scene/control/ListView.hpp"

namespace cnaui::scene::control::cell
{
    /// A cell of a ListView that is edited in a choice box.
    template <typename T>
    class ChoiceBoxListCell : public detail::ChoiceBoxCell<ListCell<T>, T>
    {
        using Core = detail::ChoiceBoxCell<ListCell<T>, T>;

    public:

        [[nodiscard]] std::string_view getTypeSelector() const override { return "ChoiceBoxListCell"; }
        using ConverterPtr = typename Core::ConverterPtr;
        using ItemsPtr = std::shared_ptr<collections::ObservableList<T>>;
        explicit ChoiceBoxListCell(std::vector<T> items = {}) : ChoiceBoxListCell(detail::defaultConverter<T>(), detail::listOf(std::move(items))) {}
        explicit ChoiceBoxListCell(ItemsPtr items) : ChoiceBoxListCell(detail::defaultConverter<T>(), std::move(items)) {}
        ChoiceBoxListCell(ConverterPtr converter, ItemsPtr items) : Core(std::move(converter), std::move(items)) { this->getStyleClass().add("choice-box-list-cell"); }
        template <typename... Items>
            requires(sizeof...(Items) > 0 && (std::is_convertible_v<Items, T> && ...))
        explicit ChoiceBoxListCell(Items... items) : ChoiceBoxListCell(std::vector<T>{T(std::move(items))...})
        {
        }
        template <typename... Items>
            requires(sizeof...(Items) > 0 && (std::is_convertible_v<Items, T> && ...))
        explicit ChoiceBoxListCell(ConverterPtr converter, Items... items) : ChoiceBoxListCell(std::move(converter), detail::listOf(std::vector<T>{T(std::move(items))...}))
        {
        }
        /// A cell factory. Its cells share the list of items.
        [[nodiscard]] static typename ListView<T>::CellFactory forListView(ConverterPtr converter, ItemsPtr items)
        {
            return [converter, items](ListView<T>&) { return std::make_shared<ChoiceBoxListCell<T>>(converter, items); };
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
