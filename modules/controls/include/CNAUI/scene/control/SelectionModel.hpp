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
        /// @name The selected index and item
        /// Both change together: a listener of either finds the other one changed already when it asks
        /// getSelectedIndex() or getSelectedItem(). The item is reported first, as in JavaFX.
        /// @{
        [[nodiscard]] const beans::property::ReadOnlyProperty<int>& selectedIndexProperty() const { return selectedIndex_; }
        [[nodiscard]] beans::property::ReadOnlyProperty<int>& selectedIndexProperty() { return selectedIndex_; }
        [[nodiscard]] int getSelectedIndex() const { return index_; }
        [[nodiscard]] const beans::property::ReadOnlyProperty<T>& selectedItemProperty() const { return selectedItem_; }
        [[nodiscard]] beans::property::ReadOnlyProperty<T>& selectedItemProperty() { return selectedItem_; }
        [[nodiscard]] const T& getSelectedItem() const { return item_; }
        /// @}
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
        void setSelectedIndex(int index) { setSelection(index, T(item_)); }
        void setSelectedItem(const T& item) { setSelection(index_, item); }
        /// Index and item at once, the item reported first. A listener that selects something else has the last word.
        void setSelection(int index, const T& item)
        {
            const auto change = ++changes_;
            index_ = index;
            item_ = item;
            selectedItem_.store(item);
            if (change == changes_)
                selectedIndex_.store(index);
        }
        /// An item that the control does not contain: as in JavaFX 21 (tools/javafx-probes/ComboValueOrderLab) the
        /// index -1 is reported before the item.
        void setForeignSelection(const T& item)
        {
            const auto change = ++changes_;
            index_ = -1;
            item_ = item;
            selectedIndex_.store(-1);
            if (change == changes_)
                selectedItem_.store(item);
        }

    private:
        css::StoredProperty<int> selectedIndex_;
        css::StoredProperty<T> selectedItem_;
        int index_ = -1; ///< what the getters tell, set before any listener is called
        T item_ = T();
        unsigned changes_ = 0;
    };
}
