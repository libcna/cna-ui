// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/detail/CellEditors.hpp"
#include "CNAUI/scene/control/TreeView.hpp"

namespace cnaui::scene::control::cell
{
    /// A cell of a TreeView that is edited in a combo box.
    template <typename T>
    class ComboBoxTreeCell : public detail::ComboBoxCell<TreeCell<T>, T>
    {
        using Core = detail::ComboBoxCell<TreeCell<T>, T>;

    public:
        using ConverterPtr = typename Core::ConverterPtr;
        using ItemsPtr = std::shared_ptr<collections::ObservableList<T>>;
        explicit ComboBoxTreeCell(std::vector<T> items = {}) : ComboBoxTreeCell(detail::defaultConverter<T>(), detail::listOf(std::move(items))) {}
        explicit ComboBoxTreeCell(ItemsPtr items) : ComboBoxTreeCell(detail::defaultConverter<T>(), std::move(items)) {}
        ComboBoxTreeCell(ConverterPtr converter, ItemsPtr items) : Core(std::move(converter), std::move(items)) { this->getStyleClass().add("combo-box-tree-cell"); }
        /// A cell factory. Its cells share the list of items.
        [[nodiscard]] static typename TreeView<T>::CellFactory forTreeView(ConverterPtr converter, ItemsPtr items)
        {
            return [converter, items](TreeView<T>&) { return std::make_shared<ComboBoxTreeCell<T>>(converter, items); };
        }
        [[nodiscard]] static typename TreeView<T>::CellFactory forTreeView(ItemsPtr items) { return forTreeView(detail::defaultConverter<T>(), std::move(items)); }
        [[nodiscard]] static typename TreeView<T>::CellFactory forTreeView(std::vector<T> items) { return forTreeView(detail::listOf(std::move(items))); }
    };
}
