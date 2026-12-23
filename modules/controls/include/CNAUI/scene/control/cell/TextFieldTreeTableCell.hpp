// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/detail/CellEditors.hpp"
#include "CNAUI/scene/control/TreeTableView.hpp"

namespace cnaui::scene::control::cell
{
    /// A cell of a TreeTableView that is edited in a text field.
    template <typename S, typename T>
    class TextFieldTreeTableCell : public detail::TextFieldCell<TreeTableCell<S, T>, T>
    {
        using Core = detail::TextFieldCell<TreeTableCell<S, T>, T>;

    public:

        [[nodiscard]] std::string_view getTypeSelector() const override { return "TextFieldTreeTableCell"; }
        using ConverterPtr = typename Core::ConverterPtr;
        explicit TextFieldTreeTableCell(ConverterPtr converter = detail::defaultConverter<T>()) : Core(std::move(converter)) { this->getStyleClass().add("text-field-tree-table-cell"); }
        /// A cell factory.
        [[nodiscard]] static typename TreeTableColumn<S, T>::CellFactory forTreeTableColumn(ConverterPtr converter = detail::defaultConverter<T>())
        {
            return [converter](TreeTableColumn<S, T>&) { return std::make_shared<TextFieldTreeTableCell<S, T>>(converter); };
        }
    };
}
