// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/detail/CellEditors.hpp"
#include "CNAUI/scene/control/TreeTableView.hpp"

namespace cnaui::scene::control::cell
{
    /// A cell of a TreeTableView with a check box. In a column of bools it shows and changes the value
    /// of the cell; otherwise a callback gives the property for a row. The table and the column
    /// must be editable, or else the check box is disabled.
    template <typename S, typename T>
    class CheckBoxTreeTableCell : public detail::CheckBoxCellBase<TreeTableCell<S, T>, T>
    {
        using Core = detail::CheckBoxCellBase<TreeTableCell<S, T>, T>;

    public:

        [[nodiscard]] std::string_view getTypeSelector() const override { return "CheckBoxTreeTableCell"; }
        using ConverterPtr = typename Core::ConverterPtr;
        /// Gets the index of a row.
        using SelectedStateCallback = util::Callback<int, detail::CellValue<bool>>;
        explicit CheckBoxTreeTableCell(SelectedStateCallback callback = nullptr, ConverterPtr converter = nullptr) : Core(std::move(converter)), selectedStateCallback_(this, "selectedStateCallback", std::move(callback), [this] { this->refresh(); })
        {
            this->getStyleClass().add("check-box-tree-table-cell");
        }
        [[nodiscard]] static typename TreeTableColumn<S, T>::CellFactory forTreeTableColumn(SelectedStateCallback callback = nullptr, ConverterPtr converter = nullptr)
        {
            return [callback, converter](TreeTableColumn<S, T>&) { return std::make_shared<CheckBoxTreeTableCell<S, T>>(callback, converter); };
        }
        /// For a column of bools: the cells show and change the column's values, without a text.
        [[nodiscard]] static typename TreeTableColumn<S, T>::CellFactory forTreeTableColumn(const std::shared_ptr<TreeTableColumn<S, bool>>& column)
            requires std::is_same_v<T, bool>
        {
            (void)column; // it is the column that the factory serves, as in JavaFX
            return forTreeTableColumn(nullptr, nullptr);
        }
        /// With showLabel, the value beside the box as text, as the default converter writes it.
        [[nodiscard]] static typename TreeTableColumn<S, T>::CellFactory forTreeTableColumn(SelectedStateCallback callback, bool showLabel)
        {
            return forTreeTableColumn(std::move(callback), showLabel ? detail::defaultConverter<T>() : nullptr);
        }
        CNAUI_PROPERTY(SelectedStateCallback, SelectedStateCallback, selectedStateCallback)

    protected:
        [[nodiscard]] detail::CellValue<bool> state() override
        {
            const auto* table = this->getTreeTableView();
            const auto& column = this->getTableColumn();
            this->box().setDisable(table == nullptr || !column || !table->isEditable() || !column->isEditable());
            if (getSelectedStateCallback())
                return getSelectedStateCallback()(this->getIndex());
            if constexpr (std::is_same_v<T, bool>)
                if (column)
                    return column->getCellObservableValue(this->getIndex());
            return {};
        }
        [[nodiscard]] std::string text() const override { return this->getConverter() ? Core::text() : std::string(); }

    private:
        css::OwnedProperty<SelectedStateCallback> selectedStateCallback_;
    };
}
