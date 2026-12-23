// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/detail/CellEditors.hpp"
#include "CNAUI/scene/control/TreeView.hpp"

namespace cnaui::scene::control::cell
{
    /// A cell of a TreeView that is edited in a text field.
    template <typename T>
    class TextFieldTreeCell : public detail::TextFieldCell<TreeCell<T>, T>
    {
        using Core = detail::TextFieldCell<TreeCell<T>, T>;

    public:

        [[nodiscard]] std::string_view getTypeSelector() const override { return "TextFieldTreeCell"; }
        using ConverterPtr = typename Core::ConverterPtr;
        explicit TextFieldTreeCell(ConverterPtr converter = detail::defaultConverter<T>()) : Core(std::move(converter)) { this->getStyleClass().add("text-field-tree-cell"); }
        /// A cell factory.
        [[nodiscard]] static typename TreeView<T>::CellFactory forTreeView(ConverterPtr converter = detail::defaultConverter<T>())
        {
            return [converter](TreeView<T>&) { return std::make_shared<TextFieldTreeCell<T>>(converter); };
        }
    };
}
