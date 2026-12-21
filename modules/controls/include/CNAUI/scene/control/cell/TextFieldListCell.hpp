// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/detail/DefaultConverter.hpp"
#include "CNAUI/scene/control/ListView.hpp"
#include "CNAUI/scene/control/TextField.hpp"

namespace cnaui::detail
{
    /// The text field in a cell while it is edited: Enter commits, Escape gives up.
    template <typename CellType, typename T>
    std::shared_ptr<scene::control::TextField> cellEditor(CellType& cell, const T& item, const std::shared_ptr<util::StringConverter<T>>& converter)
    {
        auto field = std::make_shared<scene::control::TextField>(converter ? converter->toString(item) : itemText(item));
        field->setOnAction([&cell, raw = field.get(), converter](event::ActionEvent& event) {
            event.consume();
            const auto use = converter ? converter : defaultConverter<T>();
            try
            {
                cell.commitEdit(use->fromString(raw->getText()));
            }
            catch (const std::invalid_argument&)
            {
                cell.cancelEdit();
            }
        });
        field->addEventHandler(scene::input::KeyEvent::KEY_PRESSED, [&cell](scene::input::KeyEvent& event) {
            if (event.getCode() != scene::input::KeyCode::ESCAPE)
                return;
            event.consume();
            cell.cancelEdit();
        });
        return field;
    }
}

namespace cnaui::scene::control::cell
{
    /// A list cell that is edited in a text field.
    template <typename T>
    class TextFieldListCell : public ListCell<T>
    {
    public:
        using ConverterPtr = std::shared_ptr<util::StringConverter<T>>;
        explicit TextFieldListCell(ConverterPtr converter = detail::defaultConverter<T>()) : converter_(this, "converter", std::move(converter)) { this->getStyleClass().add("text-field-list-cell"); }
        /// A cell factory for ListView::setCellFactory().
        [[nodiscard]] static typename ListView<T>::CellFactory forListView(ConverterPtr converter = detail::defaultConverter<T>())
        {
            return [converter](ListView<T>&) { return std::make_shared<TextFieldListCell<T>>(converter); };
        }
        CNAUI_PROPERTY(ConverterPtr, Converter, converter)
        void startEdit() override
        {
            ListCell<T>::startEdit();
            if (!this->isEditing())
                return;
            field_ = detail::cellEditor<TextFieldListCell<T>, T>(*this, this->getItem(), getConverter());
            show();
            field_->selectAll();
            field_->requestFocus();
        }
        void cancelEdit() override
        {
            ListCell<T>::cancelEdit();
            show();
        }

    protected:
        void updateItem(const T& item, bool empty) override
        {
            ListCell<T>::updateItem(item, empty);
            show();
        }

    private:
        void show()
        {
            const bool editing = this->isEditing();
            if (!editing && field_)
                field_->setVisible(false); // it may be the caller, so it lives until the next edit
            this->setText(editing || this->isEmpty() ? std::string() : getConverter() ? getConverter()->toString(this->getItem()) : detail::itemText(this->getItem()));
            this->setGraphic(editing ? NodePtr(field_) : nullptr);
        }
        css::OwnedProperty<ConverterPtr> converter_;
        std::shared_ptr<TextField> field_;
    };
}
