// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/scene/control/TreeItem.hpp"

namespace cnaui::scene::control
{
    /// A tree item that can be checked. Checking it checks everything below, and an item whose
    /// children differ is indeterminate, unless it is independent.
    template <typename T>
    class CheckBoxTreeItem : public TreeItem<T>
    {
    public:
        class TreeModificationEvent : public event::Event
        {
        public:
            TreeModificationEvent(CheckBoxTreeItem& item, bool indeterminateChanged) : Event(CHANGED), item_(&item), indeterminate_(indeterminateChanged) {}
            [[nodiscard]] CheckBoxTreeItem* getTreeItem() const { return item_; }
            [[nodiscard]] bool wasSelectionChanged() const { return !indeterminate_; }
            [[nodiscard]] bool wasIndeterminateChanged() const { return indeterminate_; }

        private:
            CheckBoxTreeItem* item_;
            bool indeterminate_;
        };
        [[nodiscard]] static const event::EventType<TreeModificationEvent>& checkBoxSelectionChangedEvent() { return CHANGED; }

        explicit CheckBoxTreeItem(T value = T(), NodePtr graphic = nullptr, bool selected = false, bool independent = false)
            : TreeItem<T>(std::move(value), std::move(graphic)), selected_(this, "selected", selected, [this] { changed(false); }), indeterminate_(this, "indeterminate", false, [this] { changed(true); }),
              independent_(this, "independent", independent)
        {
        }
        CNAUI_BOOL_PROPERTY(Selected, selected)
        CNAUI_BOOL_PROPERTY(Indeterminate, indeterminate)
        CNAUI_BOOL_PROPERTY(Independent, independent)

    private:
        static constexpr event::EventType<TreeModificationEvent> CHANGED{event::Event::ANY, "checkBoxSelectionChangedEvent"};
        void changed(bool indeterminate)
        {
            if (!quiet_ && !isIndependent())
            {
                if (!indeterminate)
                {
                    quiet_ = true;
                    setIndeterminate(false);
                    quiet_ = false;
                    for (const auto& child : std::vector<typename TreeItem<T>::Ptr>(this->getChildren().asVector()))
                        if (auto* item = dynamic_cast<CheckBoxTreeItem*>(child.get()); item != nullptr && !item->isIndependent())
                        {
                            item->fromAbove_ = true;
                            item->setIndeterminate(false);
                            item->setSelected(isSelected());
                            item->fromAbove_ = false;
                        }
                }
                if (!fromAbove_)
                    updateParent();
            }
            TreeModificationEvent event(*this, indeterminate);
            this->fireEvent(event);
        }
        void updateParent()
        {
            const auto parent = std::dynamic_pointer_cast<CheckBoxTreeItem>(this->getParent());
            if (!parent || parent->isIndependent())
                return;
            int selected = 0, partly = 0, count = 0;
            for (const auto& child : parent->getChildren())
                if (const auto* item = dynamic_cast<const CheckBoxTreeItem*>(child.get()))
                {
                    ++count;
                    selected += item->isSelected();
                    partly += item->isIndeterminate();
                }
            parent->quiet_ = true; // it must not change its children now
            parent->setSelected(selected == count);
            parent->setIndeterminate(partly > 0 || (selected > 0 && selected < count));
            parent->quiet_ = false;
            parent->updateParent();
        }
        css::OwnedProperty<bool> selected_, indeterminate_, independent_;
        bool quiet_ = false, fromAbove_ = false;
    };
}
