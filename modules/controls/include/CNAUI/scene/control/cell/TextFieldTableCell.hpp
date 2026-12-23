// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/detail/CellEditors.hpp"
#include "CNAUI/scene/control/TableView.hpp"

namespace cnaui::scene::control::cell
{
    /// A cell of a TableView that is edited in a text field.
    template <typename S, typename T>
    class TextFieldTableCell : public detail::TextFieldCell<TableCell<S, T>, T>
    {
        using Core = detail::TextFieldCell<TableCell<S, T>, T>;

    public:

        [[nodiscard]] std::string_view getTypeSelector() const override { return "TextFieldTableCell"; }
        using ConverterPtr = typename Core::ConverterPtr;
        explicit TextFieldTableCell(ConverterPtr converter = detail::defaultConverter<T>()) : Core(std::move(converter)) { this->getStyleClass().add("text-field-table-cell"); }
        /// A cell factory.
        [[nodiscard]] static typename TableColumn<S, T>::CellFactory forTableColumn(ConverterPtr converter = detail::defaultConverter<T>())
        {
            return [converter](TableColumn<S, T>&) { return std::make_shared<TextFieldTableCell<S, T>>(converter); };
        }
    };
}
