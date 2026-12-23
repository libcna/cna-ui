// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/collections/ObservableList.hpp"
#include "CNAUI/css/StyleableProperty.hpp"
#include "CNAUI/detail/PropertyMacros.hpp"
#include "CNAUI/event/EventTarget.hpp"
#include "CNAUI/scene/Node.hpp"

namespace cnaui::scene::control
{
    /// A value in a tree. Items are shared: std::make_shared<TreeItem<std::string>>("text").
    /// Its events also go to all items above it.
    template <typename T>
    class TreeItem : public event::EventTarget, public std::enable_shared_from_this<TreeItem<T>>
    {
    public:
        using Ptr = std::shared_ptr<TreeItem<T>>;

        class TreeModificationEvent : public event::Event
        {
        public:
            TreeModificationEvent(const event::EventType<TreeModificationEvent>& type, TreeItem& item, std::vector<Ptr> added = {}, std::vector<Ptr> removed = {})
                : Event(type), item_(&item), added_(std::move(added)), removed_(std::move(removed))
            {
            }
            /// The item that has changed.
            [[nodiscard]] TreeItem* getTreeItem() const { return item_; }
            /// The item that has changed too, as in JavaFX, also where an item above it is told.
            [[nodiscard]] TreeItem* getSource() const { return item_; }
            [[nodiscard]] const std::vector<Ptr>& getAddedChildren() const { return added_; }
            [[nodiscard]] const std::vector<Ptr>& getRemovedChildren() const { return removed_; }
            [[nodiscard]] int getAddedSize() const { return static_cast<int>(added_.size()); }
            [[nodiscard]] int getRemovedSize() const { return static_cast<int>(removed_.size()); }
            /// The value that the item has now.
            [[nodiscard]] const T& getNewValue() const { return item_->getValue(); }
            /// Whether the children only have another order.
            [[nodiscard]] bool wasPermutated() const { return &getEventType() == &CHILDREN && added_.empty() && removed_.empty(); }
            [[nodiscard]] bool wasAdded() const { return !added_.empty(); }
            [[nodiscard]] bool wasRemoved() const { return !removed_.empty(); }
            [[nodiscard]] bool wasExpanded() const { return &getEventType() == &EXPANDED; }
            [[nodiscard]] bool wasCollapsed() const { return &getEventType() == &COLLAPSED; }

        private:
            TreeItem* item_;
            std::vector<Ptr> added_, removed_;
        };
        using ModificationType = event::EventType<TreeModificationEvent>;
        [[nodiscard]] static const ModificationType& treeNotificationEvent() { return NOTIFICATION; }
        /// The number of visible items has changed: expanded, collapsed or other children.
        [[nodiscard]] static const ModificationType& expandedItemCountChangeEvent() { return COUNT; }
        [[nodiscard]] static const ModificationType& branchExpandedEvent() { return EXPANDED; }
        [[nodiscard]] static const ModificationType& branchCollapsedEvent() { return COLLAPSED; }
        [[nodiscard]] static const ModificationType& childrenModificationEvent() { return CHILDREN; }
        [[nodiscard]] static const ModificationType& valueChangedEvent() { return VALUE; }
        [[nodiscard]] static const ModificationType& graphicChangedEvent() { return GRAPHIC; }

        explicit TreeItem(T value = T(), NodePtr graphic = nullptr)
            : value_(this, "value", std::move(value), [this] { send(VALUE); }), graphic_(this, "graphic", std::move(graphic), [this] { send(GRAPHIC); }),
              expanded_(this, "expanded", false,
                        [this] {
                            if (!isLeaf())
                                send(isExpanded() ? EXPANDED : COLLAPSED);
                        }),
              leaf_(this, "leaf", true)
        {
            children_.addListener([this](typename collections::ObservableList<Ptr>::Change& change) {
                std::vector<Ptr> added, removed;
                while (change.next())
                {
                    if (!change.wasPermutated())
                        for (const auto& item : change.getRemoved())
                            removed.push_back(item);
                    if (change.wasAdded())
                        for (const auto& item : change.getAddedSubList())
                            added.push_back(item);
                }
                for (const auto& item : removed)
                    if (item->parent_.get() == this && !children_.contains(item))
                        item->parent_.store(nullptr);
                for (const auto& item : added)
                {
                    if (item->parent_.get() != nullptr && item->parent_.get() != this)
                        item->parent_.get()->children_.remove(item);
                    item->parent_.store(this);
                }
                leaf_.store(children_.isEmpty());
                TreeModificationEvent event(CHILDREN, *this, std::move(added), std::move(removed));
                this->fireEvent(event);
            });
        }
        virtual ~TreeItem()
        {
            for (const auto& child : children_)
                if (child->parent_.get() == this)
                    child->parent_.store(nullptr);
        }
        TreeItem(const TreeItem&) = delete;
        TreeItem& operator=(const TreeItem&) = delete;

        CNAUI_PROPERTY(T, Value, value)
        CNAUI_PROPERTY(NodePtr, Graphic, graphic)
        CNAUI_BOOL_PROPERTY(Expanded, expanded)
        /// Whether the item has no children. A tree that finds its children later overrides
        /// isLeaf() and getChildren().
        [[nodiscard]] virtual bool isLeaf() const { return leaf_.get(); }
        [[nodiscard]] beans::property::ReadOnlyProperty<bool>& leafProperty() { return leaf_; }
        [[nodiscard]] virtual collections::ObservableList<Ptr>& getChildren() { return children_; }
        [[nodiscard]] Ptr getParent() const { return parent_.get() != nullptr ? parent_.get()->shared_from_this() : nullptr; }
        [[nodiscard]] beans::property::ReadOnlyProperty<TreeItem*>& parentProperty() { return parent_; }
        [[nodiscard]] Ptr previousSibling() { return sibling(-1); }
        [[nodiscard]] Ptr nextSibling() { return sibling(1); }
        /// The neighbour of another item among the children of the parent of this one, as in JavaFX.
        [[nodiscard]] Ptr previousSibling(const Ptr& beforeNode) { return neighbour(beforeNode, -1); }
        [[nodiscard]] Ptr nextSibling(const Ptr& afterNode) { return neighbour(afterNode, 1); }
        void buildEventDispatchChain(event::EventDispatchChain& chain) override
        {
            for (TreeItem* item = this; item != nullptr; item = item->parent_.get())
                chain.prepend(*item, item->weak_from_this().lock());
        }

    private:
        static constexpr ModificationType NOTIFICATION{event::Event::ANY, "TreeNotificationEvent"}, COUNT{NOTIFICATION, "ExpandedItemCountChangeEvent"}, EXPANDED{COUNT, "BranchExpandedEvent"},
            COLLAPSED{COUNT, "BranchCollapsedEvent"}, CHILDREN{COUNT, "ChildrenModificationEvent"}, VALUE{NOTIFICATION, "ValueChangedEvent"}, GRAPHIC{NOTIFICATION, "GraphicChangedEvent"};
        void send(const ModificationType& type)
        {
            TreeModificationEvent event(type, *this);
            this->fireEvent(event);
        }
        [[nodiscard]] Ptr neighbour(const Ptr& other, int by)
        {
            if (parent_.get() == nullptr || !other)
                return nullptr;
            const auto& children = parent_.get()->children_;
            const int at = children.indexOf(other);
            return at >= 0 && at + by >= 0 && at + by < children.size() ? children.get(at + by) : nullptr;
        }
        [[nodiscard]] Ptr sibling(int by)
        {
            if (parent_.get() == nullptr)
                return nullptr;
            const int index = parent_.get()->children_.indexOf(this->shared_from_this()) + by;
            return index >= 0 && index < parent_.get()->children_.size() ? parent_.get()->children_.get(index) : nullptr;
        }
        css::OwnedProperty<T> value_;
        css::OwnedProperty<NodePtr> graphic_;
        css::OwnedProperty<bool> expanded_;
        css::StoredProperty<bool> leaf_;
        collections::ObservableList<Ptr> children_;
        css::StoredProperty<TreeItem*> parent_{this, "parent", nullptr};
    };
}
