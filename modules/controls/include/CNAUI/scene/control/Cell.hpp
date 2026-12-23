// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/detail/ItemText.hpp"
#include "CNAUI/scene/control/Labeled.hpp"

namespace cnaui::scene::control
{
    /// The part of Cell that does not depend on the type of the items.
    class CellBase : public Labeled
    {
    public:
        /// Whether the cell has no item to show. A cell without item may still be visible.
        CNAUI_READ_ONLY_BOOL_PROPERTY(Empty, empty)
        CNAUI_READ_ONLY_BOOL_PROPERTY(Selected, selected)
        CNAUI_READ_ONLY_BOOL_PROPERTY(Editing, editing)
        CNAUI_BOOL_PROPERTY(Editable, editable)
        /// Which item of the control the cell shows, or -1.
        CNAUI_READ_ONLY_PROPERTY(int, Index, index)
        virtual void updateSelected(bool selected);
        /// Gives the cell another item. Called by the control.
        virtual void updateIndex(int index);
        virtual void startEdit();
        virtual void cancelEdit();
        [[nodiscard]] std::string_view getTypeSelector() const override { return "Cell"; }
        /// @internal Shows that the item has the keyboard.
        void showFocused(bool focused);
        /// @internal What a style sheet asks for with `-fx-cell-size`, 24 unless it says otherwise. In JavaFX the property
        /// belongs to the skin: skin::CellSkinBase::cellSizeProperty().
        [[nodiscard]] beans::property::ReadOnlyProperty<double>& cellSizeOfSkin() { return cellSize_; }
        [[nodiscard]] double cellSizeOfSkin() const { return cellSize_.get(); }
        /// Adds INDEX (int), unless the cell shows no item, and SELECTED.
        [[nodiscard]] std::any queryAccessibleAttribute(AccessibleAttribute attribute, const std::vector<std::any>& parameters = {}) override
        {
            if (attribute == AccessibleAttribute::INDEX)
                return getIndex() >= 0 ? std::any(getIndex()) : std::any();
            if (attribute == AccessibleAttribute::SELECTED)
                return isSelected();
            return Labeled::queryAccessibleAttribute(attribute, parameters);
        }

    protected:
        CellBase();
        [[nodiscard]] SkinPtr createDefaultSkin() override;
        void setEmpty(bool empty);
        void setEditing(bool editing);

    private:
        css::StoredProperty<bool> empty_, selected_, editing_;
        css::OwnedProperty<bool> editable_;
        css::StoredProperty<int> index_;
        css::StyleableProperty<double> cellSize_;
    };

    /// Shows one item of a control with many items. A few cells are used again and again for the
    /// items that can be seen. Override updateItem() to show an item in your own way:
    /// call the inherited method first, and clear text and graphic when the cell is empty.
    template <typename T>
    class Cell : public CellBase
    {
    public:
        Cell() : item_(this, "item", T()) {}
        CNAUI_PROPERTY(T, Item, item)
        virtual void commitEdit(const T& newValue)
        {
            (void)newValue;
            setEditing(false);
        }
        /// @internal Shows an item that need not belong to an index.
        void showValue(const T& value, bool empty) { updateItem(value, empty); }

    protected:
        /// Whether the cell must be updated for the new item. Equal items are the same by default.
        [[nodiscard]] virtual bool isItemChanged(const T& oldItem, const T& newItem) const { return !detail::valuesEqual(oldItem, newItem); }
        virtual void updateItem(const T& item, bool empty)
        {
            setItem(item);
            setEmpty(empty);
        }
        /// Text or graphic for cells that do not come from the application.
        void showItem(const T& item, bool empty)
        {
            if constexpr (std::is_convertible_v<T, NodePtr>)
            {
                setText("");
                setGraphic(empty ? nullptr : NodePtr(item));
            }
            else
                setText(empty ? std::string() : detail::itemText(item));
        }

    private:
        css::OwnedProperty<T> item_;
    };

    /// A cell with an index.
    template <typename T>
    class IndexedCell : public Cell<T>
    {
    public:
        [[nodiscard]] std::string_view getTypeSelector() const override { return "IndexedCell"; }
        IndexedCell() { this->getStyleClass().add("indexed-cell"); }
    };
}
