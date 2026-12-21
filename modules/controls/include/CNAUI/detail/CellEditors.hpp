// SPDX-License-Identifier: MIT
// What the ready-made cells in scene/control/cell have in common. `Base` is ListCell<T>,
// TableCell<S, T>, TreeCell<T> or TreeTableCell<S, T>.
#pragma once

#include "CNAUI/detail/CellValue.hpp"
#include "CNAUI/detail/DefaultConverter.hpp"
#include "CNAUI/scene/control/CheckBox.hpp"
#include "CNAUI/scene/control/ChoiceBox.hpp"
#include "CNAUI/scene/control/ComboBox.hpp"
#include "CNAUI/scene/control/ProgressBar.hpp"
#include "CNAUI/scene/control/TextField.hpp"

namespace cnaui::detail
{
    /// Shows the item as text and an editor in its place while the cell is edited.
    template <typename Base, typename T>
    class EditedCell : public Base
    {
    public:
        using ConverterPtr = std::shared_ptr<util::StringConverter<T>>;
        CNAUI_PROPERTY(ConverterPtr, Converter, converter)
        void startEdit() override
        {
            Base::startEdit();
            if (!this->isEditing())
                return;
            editor_ = makeEditor();
            show();
            editor_->requestFocus();
        }
        void cancelEdit() override
        {
            Base::cancelEdit();
            show();
        }

    protected:
        explicit EditedCell(ConverterPtr converter) : converter_(this, "converter", std::move(converter), [this] { show(); }) {}
        [[nodiscard]] virtual std::shared_ptr<scene::control::Control> makeEditor() = 0;
        void updateItem(const T& item, bool empty) override
        {
            Base::updateItem(item, empty);
            show();
        }
        [[nodiscard]] std::string text() const { return this->isEmpty() ? std::string() : getConverter() ? getConverter()->toString(this->getItem()) : itemText(this->getItem()); }
        /// Commits what the text means, or gives up if it means nothing.
        void commitText(const std::string& text)
        {
            const auto converter = getConverter() ? getConverter() : defaultConverter<T>();
            try
            {
                this->commitEdit(converter->fromString(text));
            }
            catch (const std::invalid_argument&)
            {
                this->cancelEdit();
            }
        }
        /// Escape gives up.
        void watchEscape(scene::Node& editor)
        {
            editor.addEventHandler(scene::input::KeyEvent::KEY_PRESSED, [this](scene::input::KeyEvent& event) {
                if (event.getCode() != scene::input::KeyCode::ESCAPE)
                    return;
                event.consume();
                this->cancelEdit();
            });
        }

    private:
        void show()
        {
            const bool editing = this->isEditing() && editor_;
            this->setText(editing ? std::string() : text());
            // The editor may be the caller, so it lives until the next edit.
            this->setGraphic(editing ? scene::NodePtr(editor_) : ownGraphic());
        }
        [[nodiscard]] scene::NodePtr ownGraphic() const
        {
            if constexpr (requires { this->getTreeItem()->getGraphic(); })
                return this->getTreeItem() ? this->getTreeItem()->getGraphic() : nullptr;
            else
                return nullptr;
        }
        css::OwnedProperty<ConverterPtr> converter_;
        std::shared_ptr<scene::control::Control> editor_;
    };

    template <typename Base, typename T>
    class TextFieldCell : public EditedCell<Base, T>
    {
    protected:
        using EditedCell<Base, T>::EditedCell;
        [[nodiscard]] std::shared_ptr<scene::control::Control> makeEditor() override
        {
            auto field = std::make_shared<scene::control::TextField>(this->text());
            field->setOnAction([this, raw = field.get()](event::ActionEvent& event) {
                event.consume();
                this->commitText(std::string(raw->getText()));
            });
            this->watchEscape(*field);
            field->selectAll();
            return field;
        }
    };

    /// Base of the cells with a list of values to choose from.
    template <typename Base, typename T>
    class ChoosingCell : public EditedCell<Base, T>
    {
    public:
        [[nodiscard]] collections::ObservableList<T>& getItems() const { return *items_; }

    protected:
        using ItemsPtr = std::shared_ptr<collections::ObservableList<T>>;
        ChoosingCell(typename EditedCell<Base, T>::ConverterPtr converter, ItemsPtr items) : EditedCell<Base, T>(std::move(converter)), items_(items ? std::move(items) : std::make_shared<collections::ObservableList<T>>()) {}
        ItemsPtr items_;
    };

    template <typename Base, typename T>
    class ComboBoxCell : public ChoosingCell<Base, T>
    {
    public:
        CNAUI_BOOL_PROPERTY(ComboBoxEditable, comboBoxEditable)

    protected:
        ComboBoxCell(typename EditedCell<Base, T>::ConverterPtr converter, typename ChoosingCell<Base, T>::ItemsPtr items)
            : ChoosingCell<Base, T>(std::move(converter), std::move(items)), comboBoxEditable_(this, "comboBoxEditable", false)
        {
        }
        [[nodiscard]] std::shared_ptr<scene::control::Control> makeEditor() override
        {
            auto box = std::make_shared<scene::control::ComboBox<T>>(this->items_);
            box->setMaxWidth(1e9);
            box->setEditable(isComboBoxEditable());
            if (this->getConverter())
                box->setConverter(this->getConverter());
            box->setValue(this->getItem());
            // The arrow keys only try values; the end of the choice commits.
            box->setOnHidden([this, raw = box.get()](event::Event&) { commit(*raw); });
            box->addEventHandler(scene::input::KeyEvent::KEY_PRESSED, [this, raw = box.get()](scene::input::KeyEvent& event) {
                if (event.getCode() != scene::input::KeyCode::ENTER)
                    return;
                event.consume();
                commit(*raw);
            });
            if (isComboBoxEditable())
                box->getEditor()->setOnAction([this, raw = box.get()](event::ActionEvent& event) {
                    event.consume();
                    commit(*raw);
                });
            this->watchEscape(*box);
            return box;
        }

    private:
        void commit(scene::control::ComboBox<T>& box)
        {
            if (!this->isEditing())
                return;
            if (box.isEditable())
                this->commitText(std::string(box.getEditor()->getText()));
            else
                this->commitEdit(T(box.getValue()));
        }
        css::OwnedProperty<bool> comboBoxEditable_;
    };

    template <typename Base, typename T>
    class ChoiceBoxCell : public ChoosingCell<Base, T>
    {
    protected:
        using ChoosingCell<Base, T>::ChoosingCell;
        [[nodiscard]] std::shared_ptr<scene::control::Control> makeEditor() override
        {
            auto box = std::make_shared<scene::control::ChoiceBox<T>>(this->items_);
            box->setMaxWidth(1e9);
            if (this->getConverter())
                box->setConverter(this->getConverter());
            box->setValue(this->getItem());
            box->setOnAction([this, raw = box.get()](event::ActionEvent& event) {
                event.consume();
                if (this->isEditing())
                    this->commitEdit(T(raw->getValue()));
            });
            this->watchEscape(*box);
            return box;
        }
    };

    /// A check box that follows and changes a property.
    template <typename Base, typename T>
    class CheckBoxCellBase : public Base
    {
    public:
        using ConverterPtr = std::shared_ptr<util::StringConverter<T>>;
        /// The text beside the check box; none without a converter in a table.
        CNAUI_PROPERTY(ConverterPtr, Converter, converter)

    protected:
        explicit CheckBoxCellBase(ConverterPtr converter) : converter_(this, "converter", std::move(converter), [this] { refresh(); }), box_(std::make_shared<scene::control::CheckBox>())
        {
            box_->setFocusTraversable(false);
        }
        ~CheckBoxCellBase() override { release(); }
        /// The property of the item in this cell.
        [[nodiscard]] virtual CellValue<bool> state() = 0;
        [[nodiscard]] virtual std::string text() const { return getConverter() ? getConverter()->toString(this->getItem()) : itemText(this->getItem()); }
        void updateItem(const T& item, bool empty) override
        {
            Base::updateItem(item, empty);
            refresh();
        }
        void refresh()
        {
            release();
            this->setText(this->isEmpty() ? std::string() : text());
            this->setGraphic(this->isEmpty() ? nullptr : scene::NodePtr(box_));
            if (this->isEmpty())
                return;
            state_ = state();
            auto* property = dynamic_cast<beans::property::Property<bool>*>(const_cast<beans::value::ObservableValue<bool>*>(state_.observable()));
            if (property != nullptr && !property->isBound())
                box_->selectedProperty().bindBidirectional(*(bound_ = property));
            else
                box_->setSelected(state_.getValue());
        }
        [[nodiscard]] scene::control::CheckBox& box() const { return *box_; }

    private:
        void release()
        {
            if (bound_ != nullptr)
                box_->selectedProperty().unbindBidirectional(*std::exchange(bound_, nullptr));
        }
        css::OwnedProperty<ConverterPtr> converter_;
        std::shared_ptr<scene::control::CheckBox> box_;
        CellValue<bool> state_;
        beans::property::Property<bool>* bound_ = nullptr;
    };

    template <typename T>
    [[nodiscard]] std::shared_ptr<collections::ObservableList<T>> listOf(std::vector<T> items)
    {
        return std::make_shared<collections::ObservableList<T>>(std::move(items));
    }
}
