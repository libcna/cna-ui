// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/detail/CellEditors.hpp"
#include "CNAUI/scene/control/CheckBoxTreeItem.hpp"
#include "CNAUI/scene/control/TreeView.hpp"

namespace cnaui::scene::control::cell
{
    /// A cell of a TreeView with a check box. A callback gives the property for an item of the tree;
    /// without one the items must be CheckBoxTreeItems.
    template <typename T>
    class CheckBoxTreeCell : public detail::CheckBoxCellBase<TreeCell<T>, T>
    {
        using Core = detail::CheckBoxCellBase<TreeCell<T>, T>;

    public:

        [[nodiscard]] std::string_view getTypeSelector() const override { return "CheckBoxTreeCell"; }
        using ConverterPtr = typename Core::ConverterPtr;
        using SelectedStateCallback = util::Callback<const std::shared_ptr<TreeItem<T>>&, detail::CellValue<bool>>;
        explicit CheckBoxTreeCell(SelectedStateCallback callback = nullptr, ConverterPtr converter = detail::defaultConverter<T>())
            : Core(std::move(converter)), selectedStateCallback_(this, "selectedStateCallback", std::move(callback), [this] { this->refresh(); })
        {
            this->getStyleClass().add("check-box-tree-cell");
            this->setAccessibleRole(AccessibleRole::CHECK_BOX_TREE_ITEM);
        }
        [[nodiscard]] static typename TreeView<T>::CellFactory forTreeView(SelectedStateCallback callback = nullptr, ConverterPtr converter = detail::defaultConverter<T>())
        {
            return [callback, converter](TreeView<T>&) { return std::make_shared<CheckBoxTreeCell<T>>(callback, converter); };
        }
        CNAUI_PROPERTY(SelectedStateCallback, SelectedStateCallback, selectedStateCallback)

        /// TOGGLE_STATE tells whether the box of the cell is checked, unchecked or neither.
        [[nodiscard]] std::any queryAccessibleAttribute(AccessibleAttribute attribute, const std::vector<std::any>& parameters = {}) override
        {
            using State = AccessibleAttribute::ToggleState;
            if (attribute == AccessibleAttribute::TOGGLE_STATE)
                return this->box().isIndeterminate() ? State::INDETERMINATE : this->box().isSelected() ? State::CHECKED : State::UNCHECKED;
            return Core::queryAccessibleAttribute(attribute, parameters);
        }

    protected:
        [[nodiscard]] detail::CellValue<bool> state() override
        {
            const auto item = std::dynamic_pointer_cast<CheckBoxTreeItem<T>>(this->getTreeItem());
            partly_ = {};
            this->box().setIndeterminate(item && item->isIndeterminate());
            if (item)
                partly_ = item->indeterminateProperty().subscribe([this, raw = item.get()] { this->box().setIndeterminate(raw->isIndeterminate()); });
            if (getSelectedStateCallback())
                return getSelectedStateCallback()(this->getTreeItem());
            return item ? detail::CellValue<bool>(item->selectedProperty()) : detail::CellValue<bool>();
        }

    private:
        css::OwnedProperty<SelectedStateCallback> selectedStateCallback_;
        util::ScopedSubscription partly_;
    };
}
