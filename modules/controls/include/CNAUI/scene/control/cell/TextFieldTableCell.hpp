// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/scene/control/TableView.hpp"
#include "CNAUI/scene/control/cell/TextFieldListCell.hpp"

namespace cnaui::scene::control::cell
{
    /// A table cell that is edited in a text field.
    template <typename S, typename T>
    class TextFieldTableCell : public TableCell<S, T>
    {
    public:
        using ConverterPtr = std::shared_ptr<util::StringConverter<T>>;
        explicit TextFieldTableCell(ConverterPtr converter = detail::defaultConverter<T>()) : converter_(this, "converter", std::move(converter)) { this->getStyleClass().add("text-field-table-cell"); }
        /// A cell factory for TableColumn::setCellFactory().
        [[nodiscard]] static typename TableColumn<S, T>::CellFactory forTableColumn(ConverterPtr converter = detail::defaultConverter<T>())
        {
            return [converter](TableColumn<S, T>&) { return std::make_shared<TextFieldTableCell<S, T>>(converter); };
        }
        CNAUI_PROPERTY(ConverterPtr, Converter, converter)
        void startEdit() override
        {
            TableCell<S, T>::startEdit();
            if (!this->isEditing())
                return;
            field_ = detail::cellEditor<TextFieldTableCell<S, T>, T>(*this, this->getItem(), getConverter());
            show();
            field_->selectAll();
            field_->requestFocus();
        }
        void cancelEdit() override
        {
            TableCell<S, T>::cancelEdit();
            show();
        }

    protected:
        void updateItem(const T& item, bool empty) override
        {
            TableCell<S, T>::updateItem(item, empty);
            show();
        }

    private:
        void show()
        {
            const bool editing = this->isEditing();
            this->setText(editing || this->isEmpty() ? std::string() : getConverter() ? getConverter()->toString(this->getItem()) : detail::itemText(this->getItem()));
            this->setGraphic(editing ? NodePtr(field_) : nullptr);
        }
        css::OwnedProperty<ConverterPtr> converter_;
        std::shared_ptr<TextField> field_;
    };
}
