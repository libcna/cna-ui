// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/scene/control/SelectionModel.hpp"

namespace cnaui::scene::control
{
    /// A selection of at most one item.
    template <typename T>
    class SingleSelectionModel : public SelectionModel<T>
    {
    public:
        using SelectionModel<T>::select;
        void clearAndSelect(int index) override { select(index); }
        void select(int index) override
        {
            if (index < 0 || index >= getItemCount())
                return;
            const T item = getModelItem(index); // listeners may change the list
            this->setSelectedIndex(index);
            this->setSelectedItem(item);
        }
        void selectItem(const T& item) override
        {
            for (int i = 0; i < getItemCount(); ++i)
                if (getModelItem(i) == item)
                    return select(i);
            this->setSelectedIndex(-1);
            this->setSelectedItem(item);
        }
        void clearSelection(int index) override
        {
            if (this->getSelectedIndex() == index)
                clearSelection();
        }
        void clearSelection() override
        {
            this->setSelectedIndex(-1);
            this->setSelectedItem(T());
        }
        [[nodiscard]] bool isSelected(int index) const override { return this->getSelectedIndex() == index; }
        [[nodiscard]] bool isEmpty() const override { return getItemCount() == 0 || this->getSelectedIndex() == -1; }
        void selectPrevious() override { select(this->getSelectedIndex() - 1); }
        void selectNext() override { select(this->getSelectedIndex() + 1); }
        void selectFirst() override { select(0); }
        void selectLast() override { select(getItemCount() - 1); }

    protected:
        [[nodiscard]] virtual T getModelItem(int index) const = 0;
        [[nodiscard]] virtual int getItemCount() const = 0;
    };
}
