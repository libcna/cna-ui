// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/css/StyleableProperty.hpp"
#include "CNAUI/detail/PropertyMacros.hpp"

namespace cnaui::scene::control
{
    /// Which item of a control has the keyboard. It need not be selected.
    template <typename T>
    class FocusModel
    {
    public:
        FocusModel() : focusedIndex_(this, "focusedIndex", -1), focusedItem_(this, "focusedItem", T()) {}
        virtual ~FocusModel() = default;
        FocusModel(const FocusModel&) = delete;
        FocusModel& operator=(const FocusModel&) = delete;
        /// @name The focused index and item
        /// Both change together: a listener of either finds the other one changed already.
        /// @{
        [[nodiscard]] const beans::property::ReadOnlyProperty<int>& focusedIndexProperty() const { return focusedIndex_; }
        [[nodiscard]] beans::property::ReadOnlyProperty<int>& focusedIndexProperty() { return focusedIndex_; }
        [[nodiscard]] int getFocusedIndex() const { return index_; }
        [[nodiscard]] const beans::property::ReadOnlyProperty<T>& focusedItemProperty() const { return focusedItem_; }
        [[nodiscard]] beans::property::ReadOnlyProperty<T>& focusedItemProperty() { return focusedItem_; }
        [[nodiscard]] const T& getFocusedItem() const { return item_; }
        /// @}
        [[nodiscard]] bool isFocused(int index) const { return index >= 0 && index < getItemCount() && getFocusedIndex() == index; }
        /// Focuses an item, or none if there is no such index.
        virtual void focus(int index)
        {
            const bool known = index >= 0 && index < getItemCount();
            const auto change = ++changes_;
            index_ = known ? index : -1;
            item_ = known ? getModelItem(index) : T();
            focusedItem_.store(T(item_));
            if (change == changes_) // a listener that focuses something else has the last word
                focusedIndex_.store(known ? index : -1);
        }
        virtual void focusPrevious()
        {
            if (getFocusedIndex() == -1)
                focus(0);
            else if (getFocusedIndex() > 0)
                focus(getFocusedIndex() - 1);
        }
        virtual void focusNext()
        {
            if (getFocusedIndex() + 1 < getItemCount())
                focus(getFocusedIndex() + 1);
        }

    protected:
        [[nodiscard]] virtual int getItemCount() const = 0;
        [[nodiscard]] virtual T getModelItem(int index) const = 0;

    private:
        css::StoredProperty<int> focusedIndex_;
        css::StoredProperty<T> focusedItem_;
        int index_ = -1; ///< what the getters tell, set before any listener is called
        T item_ = T();
        unsigned changes_ = 0;
    };
}
