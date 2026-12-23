// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/detail/Orientation.hpp"
#include "CNAUI/detail/TableModels.hpp"
#include "CNAUI/detail/TreeRows.hpp"

namespace cnaui::scene::control
{
    template <typename S>
    class TreeTableView;
    template <typename S>
    class TreeTableRow;
    template <typename S, typename T>
    class TreeTableCell;
    template <typename S, typename T = void>
    class TreeTableColumn;
    template <typename S, typename T = void>
    class TreeTablePosition;

    /// Which items of a tree table are sorted.
    enum class TreeSortMode { ALL_DESCENDANTS, ONLY_FIRST_LEVEL };
}

namespace cnaui::detail
{
    template <typename S>
    struct TreeTableTypes
    {
        using View = scene::control::TreeTableView<S>;
        using Item = std::shared_ptr<scene::control::TreeItem<S>>;
        using RowValue = S;
        using Row = scene::control::TreeTableRow<S>;
        using Column = scene::control::TreeTableColumn<S>;
        using Position = scene::control::TreeTablePosition<S>;
        template <typename T>
        using Cell = scene::control::TreeTableCell<S, T>;
        template <typename T>
        using ColumnOf = scene::control::TreeTableColumn<S, T>;
        static S rowValue(const Item& item) { return item->getValue(); }
    };
}

namespace cnaui::scene::control
{
    /// Where a cell is in a TreeTableView.
    template <typename S, typename T>
    class TreeTablePosition : public detail::TablePositionCore<detail::TreeTableTypes<S>>
    {
    public:
        using detail::TablePositionCore<detail::TreeTableTypes<S>>::TablePositionCore;
        [[nodiscard]] TreeTableView<S>* getTreeTableView() const { return this->view_; }
        [[nodiscard]] std::shared_ptr<TreeItem<S>> getTreeItem() const { return this->view_ != nullptr ? this->view_->getTreeItem(this->row_) : nullptr; }
    };

    /// A column of a TreeTableView whose values have an unknown type.
    template <typename S>
    class TreeTableColumn<S, void> : public detail::ErasedColumn<detail::TreeTableTypes<S>>
    {
    public:
        [[nodiscard]] TreeTableView<S>* getTreeTableView() const { return static_cast<TreeTableView<S>*>(this->table()); }
        [[nodiscard]] beans::property::ReadOnlyProperty<TreeTableView<S>*>& treeTableViewProperty() { return this->view_; }

    protected:
        using detail::ErasedColumn<detail::TreeTableTypes<S>>::ErasedColumn;
    };

    /// A column of a TreeTableView. The cell value factory gets the TreeItem of the row.
    template <typename S, typename T>
    class TreeTableColumn : public detail::TypedColumn<detail::TreeTableTypes<S>, T>
    {
    public:
        explicit TreeTableColumn(std::string text = {}) : detail::TypedColumn<detail::TreeTableTypes<S>, T>(std::move(text)) {}
    };

    /// Shows a value in a TreeTableView.
    template <typename S, typename T>
    class TreeTableCell : public detail::TableCellCore<detail::TreeTableTypes<S>, T>
    {
    public:
        TreeTableCell() { this->getStyleClass().add("tree-table-cell"); this->setAccessibleRole(AccessibleRole::TREE_TABLE_CELL); }
        [[nodiscard]] TreeTableView<S>* getTreeTableView() const { return this->view_.get(); }
        [[nodiscard]] beans::property::ReadOnlyProperty<TreeTableView<S>*>& treeTableViewProperty() { return this->view_; }
        [[nodiscard]] TreeTableRow<S>* getTableRow() const { return this->row_.get(); }
        [[nodiscard]] TreeTableRow<S>* getTreeTableRow() const { return this->row_.get(); }
        void updateTreeTableView(TreeTableView<S>* view) { this->updateTableView(view); }
        void updateTreeTableRow(TreeTableRow<S>* row) { this->updateTableRow(row); }
        void updateTreeTableColumn(std::shared_ptr<TreeTableColumn<S, T>> column) { this->updateTableColumn(std::move(column)); }
        [[nodiscard]] beans::property::ReadOnlyProperty<TreeTableRow<S>*>& tableRowProperty() { return this->row_; }
        [[nodiscard]] std::string_view getTypeSelector() const override { return "TreeTableCell"; }
    };

    /// A row of a TreeTableView.
    template <typename S>
    class TreeTableRow : public detail::TableRowCore<detail::TreeTableTypes<S>>
    {
    public:
        TreeTableRow() : treeItem_(this, "treeItem", nullptr), disclosureNode_(this, "disclosureNode", nullptr, [this] { updateIndex(this->getIndex()); })
        {
            this->getStyleClass().add("tree-table-row-cell");
            this->setAccessibleRole(AccessibleRole::TREE_TABLE_ROW);
        }
        CNAUI_READ_ONLY_PROPERTY(std::shared_ptr<TreeItem<S>>, TreeItem, treeItem)
        /// Shown instead of the arrow of a branch.
        CNAUI_PROPERTY(NodePtr, DisclosureNode, disclosureNode)
        void updateTreeItem(std::shared_ptr<TreeItem<S>> item) { treeItem_.store(std::move(item)); }
        [[nodiscard]] TreeTableView<S>* getTreeTableView() const { return this->view_.get(); }
        [[nodiscard]] beans::property::ReadOnlyProperty<TreeTableView<S>*>& treeTableViewProperty() { return this->view_; }
        void updateTreeTableView(TreeTableView<S>* view) { this->updateOwner(view); }
        void updateIndex(int index) override
        {
            treeItem_.store(getTreeTableView() != nullptr ? getTreeTableView()->getTreeItem(index) : nullptr);
            detail::TableRowCore<detail::TreeTableTypes<S>>::updateIndex(index);
        }
        [[nodiscard]] std::string_view getTypeSelector() const override { return "TreeTableRow"; }

    private:
        css::StoredProperty<std::shared_ptr<TreeItem<S>>> treeItem_;
        css::OwnedProperty<NodePtr> disclosureNode_;
    };

    /// A tree whose items have values in several columns.
    template <typename S>
    class TreeTableView : public detail::TableViewCore<detail::TreeTableTypes<S>>
    {
        using Core = detail::TableViewCore<detail::TreeTableTypes<S>>;
        using Column = typename Core::Column;

    public:
        using ItemPtr = std::shared_ptr<TreeItem<S>>;
        using ColumnPtr = typename Core::ColumnPtr;
        using TreeTableViewSelectionModel = detail::TableSelectionCore<detail::TreeTableTypes<S>>;
        using TreeTableViewFocusModel = detail::TableFocusCore<detail::TreeTableTypes<S>>;

        explicit TreeTableView(ItemPtr root = nullptr)
            : root_(this, "root", nullptr, [this] { rootChanged(); }), showRoot_(this, "showRoot", true, [this] {
                  expandHiddenRoot();
                  treeChanged();
              }), treeColumn_(this, "treeColumn", nullptr, [this] { this->refresh(); }),
              sortMode_(this, "sortMode", TreeSortMode::ALL_DESCENDANTS, [this] { this->sortChanged(); }), expandedItemCount_(this, "expandedItemCount", 0)
        {
            this->getStyleClass().setAll("tree-table-view");
            this->setAccessibleRole(AccessibleRole::TREE_TABLE_VIEW);
            this->initialize();
            watchFirstSkin();
            setRoot(std::move(root));
        }
        CNAUI_PROPERTY(ItemPtr, Root, root)
        CNAUI_BOOL_PROPERTY(ShowRoot, showRoot)
        /// The column with the arrows; the first one if it is not set.
        CNAUI_PROPERTY(ColumnPtr, TreeColumn, treeColumn)
        CNAUI_PROPERTY(TreeSortMode, SortMode, sortMode)
        CNAUI_READ_ONLY_PROPERTY(int, ExpandedItemCount, expandedItemCount)
        [[nodiscard]] int getRow(const ItemPtr& item) const { return rows_.indexOf(item.get()); }
        [[nodiscard]] ItemPtr getTreeItem(int row) const { return rows_.get(row); }
        /// JavaFX has both names.
        [[nodiscard]] static int getNodeLevel(const ItemPtr& item)
        {
            int level = -1;
            for (auto at = item; at; at = at->getParent())
                ++level;
            return level;
        }
        [[nodiscard]] int getTreeItemLevel(const ItemPtr& item) const
        {
            return getNodeLevel(item);
        }
        [[nodiscard]] std::string_view getTypeSelector() const override { return "TreeTableView"; }

        /// @internal
        /// @{
        [[nodiscard]] int rowCount() const override { return rows_.size(); }
        [[nodiscard]] ItemPtr rowItem(int row) const override { return rows_.get(row); }
        [[nodiscard]] const Column* branchColumn() const override
        {
            if (getTreeColumn() && this->leafIndex(getTreeColumn().get()) >= 0)
                return getTreeColumn().get();
            return this->leaves().empty() ? nullptr : static_cast<const Column*>(this->leaves().front().get());
        }
        [[nodiscard]] detail::TableControl::Branch branch(int row) const override
        {
            const auto item = rows_.get(row);
            return {rows_.level(row) - (isShowRoot() ? 0 : 1), !item || item->isLeaf(), item && item->isExpanded()};
        }
        [[nodiscard]] NodePtr disclosureNode(const CellBase& row) const override
        {
            const auto* own = dynamic_cast<const TreeTableRow<S>*>(&row);
            return own != nullptr ? own->getDisclosureNode() : nullptr;
        }
        void toggleBranch(int row) override
        {
            if (const auto item = rows_.get(row); item && !item->isLeaf())
                item->setExpanded(!item->isExpanded());
        }
        bool branchKey(const input::KeyEvent& event, detail::RowBehavior& behavior) override
        {
            using input::KeyCode;
            const auto& m = event.modifiers();
            // The keys that open and close work on the selected row, as in JavaFX: without one they do nothing.
            const auto item = this->getSelectionModel() ? this->getSelectionModel()->getSelectedItem() : nullptr;
            if (!item || m.control || m.alt || m.meta || m.shift)
                return false;
            switch (cnaui::detail::logicalKey(*this, event.getCode()))
            {
            case KeyCode::RIGHT:
                if (!item->isLeaf() && item->isExpanded())
                    behavior.moveTo(getRow(item->getChildren().get(0)));
                item->setExpanded(true);
                return true;
            case KeyCode::LEFT:
                if (!item->isLeaf() && item->isExpanded())
                    item->setExpanded(false);
                else if (item->getParent())
                    behavior.moveTo(getRow(item->getParent()));
                return true;
            case KeyCode::ADD:
            case KeyCode::PLUS: item->setExpanded(true); return true;
            case KeyCode::SUBTRACT:
            case KeyCode::MINUS: item->setExpanded(false); return true;
            case KeyCode::MULTIPLY: expandAll(*item); return true;
            default: return false;
            }
        }
        /// @}

    protected:
        bool sortRows() override
        {
            if (const auto& comparator = this->getComparator(); comparator && getRoot())
            {
                sorting_ = true;
                sortBelow(*getRoot(), comparator);
                sorting_ = false;
                treeChanged();
            }
            return true;
        }

    private:
        static void expandAll(TreeItem<S>& item)
        {
            if (item.isLeaf())
                return;
            item.setExpanded(true);
            for (const auto& child : std::vector<ItemPtr>(item.getChildren().asVector()))
                expandAll(*child);
        }
        void sortBelow(TreeItem<S>& item, const util::Comparator<ItemPtr>& comparator)
        {
            if (item.isLeaf())
                return;
            item.getChildren().sort([&](const ItemPtr& a, const ItemPtr& b) { return comparator.compare(a, b) < 0; });
            if (getSortMode() == TreeSortMode::ALL_DESCENDANTS)
                for (const auto& child : item.getChildren())
                    sortBelow(*child, comparator);
        }
        /// A root that is not shown is expanded, as in JavaFX. There a view whose root was expanded in this way has no
        /// focused row when it is first shown, so that the first arrow key takes the first row.
        void expandHiddenRoot()
        {
            if (const auto& root = getRoot(); root && !isShowRoot() && !root->isExpanded())
            {
                unfocusWhenShown_ = !this->getSkin();
                root->setExpanded(true);
            }
        }
        void watchFirstSkin()
        {
            shown_ = this->skinProperty().subscribe([this] {
                if (this->getSkin() && std::exchange(unfocusWhenShown_, false) && this->getFocusModel())
                    this->getFocusModel()->focus(-1);
            });
        }
        void rootChanged()
        {
            changes_ = {};
            if (const auto& selection = this->getSelectionModel()) // another tree: nothing of it is selected
                selection->clearSelection();
            expandHiddenRoot();
            if (const auto& root = getRoot())
                changes_ = root->addEventHandler(TreeItem<S>::treeNotificationEvent(), [this](typename TreeItem<S>::TreeModificationEvent& event) {
                    if (event.getEventType().isA(TreeItem<S>::expandedItemCountChangeEvent()))
                        treeChanged();
                    else
                        this->updateRows();
                });
            treeChanged();
        }
        void treeChanged()
        {
            if (sorting_)
                return;
            const auto shift = rows_.update(getRoot(), isShowRoot());
            expandedItemCount_.store(rows_.size());
            this->rowsMoved(shift);
        }
        detail::TreeRows<S> rows_;
        bool unfocusWhenShown_ = false;
        util::ScopedSubscription shown_;
        css::OwnedProperty<ItemPtr> root_;
        css::OwnedProperty<bool> showRoot_;
        css::OwnedProperty<ColumnPtr> treeColumn_;
        css::OwnedProperty<TreeSortMode> sortMode_;
        css::StoredProperty<int> expandedItemCount_;
        util::ScopedSubscription changes_;
        bool sorting_ = false;
    };
}
