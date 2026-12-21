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
        CNAUI_READ_ONLY_PROPERTY(int, FocusedIndex, focusedIndex)
        CNAUI_READ_ONLY_PROPERTY(T, FocusedItem, focusedItem)
        [[nodiscard]] bool isFocused(int index) const { return index >= 0 && index < getItemCount() && getFocusedIndex() == index; }
        /// Focuses an item, or none if there is no such index.
        virtual void focus(int index)
        {
            const bool known = index >= 0 && index < getItemCount();
            focusedItem_.store(known ? getModelItem(index) : T());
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
    };
}
