// SPDX-License-Identifier: MIT
#pragma once

#include <type_traits>

#include "CNAUI/css/StyleableProperty.hpp"
#include "CNAUI/detail/PropertyMacros.hpp"

namespace cnaui::scene::control
{
    /// Which item of a control is selected. Without a selection the index is -1 and the item is a
    /// default constructed T, for example an empty string or a null pointer.
    template <typename T>
    class SelectionModel
    {
    public:
        virtual ~SelectionModel() = default;
        SelectionModel(const SelectionModel&) = delete;
        SelectionModel& operator=(const SelectionModel&) = delete;
        CNAUI_READ_ONLY_PROPERTY(int, SelectedIndex, selectedIndex)
        CNAUI_READ_ONLY_PROPERTY(T, SelectedItem, selectedItem)
        /// Selects only this index.
        virtual void clearAndSelect(int index) = 0;
        virtual void select(int index) = 0;
        /// Selects an item, even one that the control does not contain; the index is -1 then.
        void select(const T& item)
            requires(!std::is_same_v<T, int>)
        {
            selectItem(item);
        }
        /// The same as select(item), also for a control with numbers as items.
        virtual void selectItem(const T& item) = 0;
        virtual void clearSelection(int index) = 0;
        virtual void clearSelection() = 0;
        [[nodiscard]] virtual bool isSelected(int index) const = 0;
        [[nodiscard]] virtual bool isEmpty() const = 0;
        virtual void selectPrevious() = 0;
        virtual void selectNext() = 0;
        virtual void selectFirst() = 0;
        virtual void selectLast() = 0;

    protected:
        SelectionModel() : selectedIndex_(this, "selectedIndex", -1), selectedItem_(this, "selectedItem", T()) {}
        void setSelectedIndex(int index) { selectedIndex_.store(index); }
        void setSelectedItem(const T& item) { selectedItem_.store(item); }

    private:
        css::StoredProperty<int> selectedIndex_;
        css::StoredProperty<T> selectedItem_;
    };
}
