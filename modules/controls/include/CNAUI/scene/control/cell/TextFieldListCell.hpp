// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/detail/CellEditors.hpp"
#include "CNAUI/scene/control/ListView.hpp"

namespace cnaui::scene::control::cell
{
    /// A cell of a ListView that is edited in a text field.
    template <typename T>
    class TextFieldListCell : public detail::TextFieldCell<ListCell<T>, T>
    {
        using Core = detail::TextFieldCell<ListCell<T>, T>;

    public:

        [[nodiscard]] std::string_view getTypeSelector() const override { return "TextFieldListCell"; }
        using ConverterPtr = typename Core::ConverterPtr;
        explicit TextFieldListCell(ConverterPtr converter = detail::defaultConverter<T>()) : Core(std::move(converter)) { this->getStyleClass().add("text-field-list-cell"); }
        /// A cell factory.
        [[nodiscard]] static typename ListView<T>::CellFactory forListView(ConverterPtr converter = detail::defaultConverter<T>())
        {
            return [converter](ListView<T>&) { return std::make_shared<TextFieldListCell<T>>(converter); };
        }
    };
}
