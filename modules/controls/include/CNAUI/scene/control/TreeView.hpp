// SPDX-License-Identifier: MIT
#pragma once

#include <utility>

#include "CNAUI/detail/Orientation.hpp"
#include "CNAUI/scene/control/ScrollToEvent.hpp"
#include "CNAUI/detail/RowBehavior.hpp"
#include "CNAUI/detail/TableControl.hpp"
#include "CNAUI/detail/TreeRows.hpp"
#include "CNAUI/scene/control/Skin.hpp"
#include "CNAUI/scene/control/skin/LabeledSkin.hpp"
#include "CNAUI/scene/layout/StackPane.hpp"
#include "CNAUI/util/Callback.hpp"

namespace cnaui::scene::control
{
    template <typename T>
    class TreeView;

    namespace skin
    {
        template <typename T>
        class TreeViewSkin;
        template <typename T>
        class TreeCellSkin;
    }

    /// Shows an item of a TreeView. getItem() is the value of getTreeItem().
    template <typename T>
    class TreeCell : public IndexedCell<T>
    {
    public:
        TreeCell() : treeView_(this, "treeView", nullptr), treeItem_(this, "treeItem", nullptr), disclosureNode_(this, "disclosureNode", nullptr)
        {
            this->getStyleClass().add("tree-cell");
            this->setAccessibleRole(AccessibleRole::TREE_ITEM);
        }
        CNAUI_READ_ONLY_PROPERTY(TreeView<T>*, TreeView, treeView)
        CNAUI_READ_ONLY_PROPERTY(std::shared_ptr<TreeItem<T>>, TreeItem, treeItem)
        /// The arrow that opens and closes a branch.
        CNAUI_PROPERTY(NodePtr, DisclosureNode, disclosureNode)
        void updateTreeView(TreeView<T>* view) { treeView_.store(view); }
        void updateTreeItem(std::shared_ptr<TreeItem<T>> item) { treeItem_.store(std::move(item)); }
        /// Adds DISCLOSURE_LEVEL (int, 0 for the root), EXPANDED and LEAF for a cell that shows an item.
        [[nodiscard]] std::any queryAccessibleAttribute(AccessibleAttribute attribute, const std::vector<std::any>& parameters = {}) override
        {
            const auto& item = getTreeItem();
            if (item && attribute == AccessibleAttribute::DISCLOSURE_LEVEL)
                return TreeView<T>::getTreeItemLevel(item);
            if (item && attribute == AccessibleAttribute::EXPANDED)
                return item->isExpanded();
            if (item && attribute == AccessibleAttribute::LEAF)
                return item->isLeaf();
            return IndexedCell<T>::queryAccessibleAttribute(attribute, parameters);
        }
        void updateIndex(int index) override;
        void startEdit() override;
        void commitEdit(const T& newValue) override;
        void cancelEdit() override;
        [[nodiscard]] std::string_view getTypeSelector() const override { return "TreeCell"; }

    protected:
        [[nodiscard]] SkinPtr createDefaultSkin() override { return std::make_shared<skin::TreeCellSkin<T>>(*this); }

    private:
        css::StoredProperty<TreeView<T>*> treeView_;
        css::StoredProperty<std::shared_ptr<TreeItem<T>>> treeItem_;
        css::OwnedProperty<NodePtr> disclosureNode_;
    };

    /// A tree of TreeItems whose branches can be opened and closed.
    template <typename T>
    class TreeView : public Control
    {
    public:
        using ItemPtr = std::shared_ptr<TreeItem<T>>;
        using CellFactory = util::Callback<TreeView<T>&, std::shared_ptr<TreeCell<T>>>;

        class EditEvent : public event::Event
        {
        public:
            EditEvent(const event::EventType<EditEvent>& type, TreeView<T>& view, ItemPtr item, const T& oldValue, const T& newValue)
                : Event(type), view_(&view), item_(std::move(item)), oldValue_(oldValue), newValue_(newValue)
            {
            }
            [[nodiscard]] TreeView<T>* getSource() const { return view_; }
            [[nodiscard]] const ItemPtr& getTreeItem() const { return item_; }
            [[nodiscard]] const T& getOldValue() const { return oldValue_; }
            [[nodiscard]] const T& getNewValue() const { return newValue_; }

        private:
            TreeView<T>* view_;
            ItemPtr item_;
            T oldValue_, newValue_;
        };
        [[nodiscard]] static const event::EventType<EditEvent>& editAnyEvent() { return EDIT_ANY; }
        [[nodiscard]] static const event::EventType<EditEvent>& editStartEvent() { return EDIT_START; }
        [[nodiscard]] static const event::EventType<EditEvent>& editCommitEvent() { return EDIT_COMMIT; }
        [[nodiscard]] static const event::EventType<EditEvent>& editCancelEvent() { return EDIT_CANCEL; }

        explicit TreeView(ItemPtr root = nullptr)
            : root_(this, "root", nullptr, [this] { rootChanged(); }), showRoot_(this, "showRoot", true, [this] {
                  expandHiddenRoot();
                  rowsChanged();
              }),
              selectionModel_(this, "selectionModel", std::make_shared<Selection>(*this)), focusModel_(this, "focusModel", std::make_shared<Focus>(*this)), cellFactory_(this, "cellFactory", nullptr),
              fixedCellSize_(this, this, "fixedCellSize", "-fx-fixed-cell-size", layout::Region::USE_COMPUTED_SIZE), editable_(this, "editable", false), editingItem_(this, "editingItem", nullptr),
              expandedItemCount_(this, "expandedItemCount", 0)
        {
            this->getStyleClass().setAll("tree-view");
            this->setAccessibleRole(AccessibleRole::TREE_VIEW);
            css::setInitial(this->focusTraversableProperty(), true);
            setOnEditCommit([](EditEvent& event) {
                if (event.getTreeItem())
                    event.getTreeItem()->setValue(event.getNewValue());
            });
            watchFirstSkin();
            setRoot(std::move(root));
        }
        CNAUI_PROPERTY(ItemPtr, Root, root)
        CNAUI_BOOL_PROPERTY(ShowRoot, showRoot)
        CNAUI_PROPERTY(std::shared_ptr<MultipleSelectionModel<ItemPtr>>, SelectionModel, selectionModel)
        CNAUI_PROPERTY(std::shared_ptr<FocusModel<ItemPtr>>, FocusModel, focusModel)
        CNAUI_PROPERTY(CellFactory, CellFactory, cellFactory)
        CNAUI_PROPERTY(double, FixedCellSize, fixedCellSize)
        CNAUI_BOOL_PROPERTY(Editable, editable)
        CNAUI_READ_ONLY_PROPERTY(ItemPtr, EditingItem, editingItem)
        /// Number of rows: items whose parents are all expanded.
        CNAUI_READ_ONLY_PROPERTY(int, ExpandedItemCount, expandedItemCount)
#define CNAUI_EDIT_EVENT(Name, TYPE)                                                                                                                  \
    [[nodiscard]] beans::property::Property<event::EventHandler<EditEvent>>& on##Name##Property() { return this->eventHandlerProperty(TYPE, "on" #Name); } \
    [[nodiscard]] event::EventHandler<EditEvent> getOn##Name() const { return this->getEventHandler(TYPE); }                                          \
    void setOn##Name(event::EventHandler<EditEvent> handler) { on##Name##Property().set(std::move(handler)); }
        CNAUI_EDIT_EVENT(EditStart, EDIT_START)
        CNAUI_EDIT_EVENT(EditCommit, EDIT_COMMIT)
        CNAUI_EDIT_EVENT(EditCancel, EDIT_CANCEL)
#undef CNAUI_EDIT_EVENT

        /// The row of a visible item, or -1.
        [[nodiscard]] int getRow(const ItemPtr& item) const { return rows_.indexOf(item.get()); }
        [[nodiscard]] ItemPtr getTreeItem(int row) const { return rows_.get(row); }
        /// How deep the item is in its tree; 0 for the root.
        [[nodiscard]] static int getTreeItemLevel(const ItemPtr& item)
        {
            int level = -1;
            for (auto at = item; at; at = at->getParent())
                ++level;
            return level;
        }
        [[nodiscard]] static int getNodeLevel(const ItemPtr& item) { return getTreeItemLevel(item); }
        /// Adds ROW_COUNT (int), the rows that are not hidden in a closed branch, and MULTIPLE_SELECTION.
        [[nodiscard]] std::any queryAccessibleAttribute(AccessibleAttribute attribute, const std::vector<std::any>& parameters = {}) override
        {
            if (attribute == AccessibleAttribute::ROW_COUNT)
                return getExpandedItemCount();
            if (attribute == AccessibleAttribute::MULTIPLE_SELECTION)
                return getSelectionModel() && getSelectionModel()->getSelectionMode() == SelectionMode::MULTIPLE;
            return Control::queryAccessibleAttribute(attribute, parameters);
        }
        /// Starts editing an item, or ends editing for nullptr.
        void edit(const ItemPtr& item);
        void scrollTo(int row);
        CNAUI_SCROLL_TO_EVENT(ScrollTo, int, scrollToTopIndex)
        void refresh();
        [[nodiscard]] std::string_view getTypeSelector() const override { return "TreeView"; }

    protected:
        [[nodiscard]] SkinPtr createDefaultSkin() override { return std::make_shared<skin::TreeViewSkin<T>>(*this); }

    private:
        friend class TreeCell<T>;
        static constexpr event::EventType<EditEvent> EDIT_ANY{event::Event::ANY, "TREE_VIEW_EDIT"}, EDIT_START{EDIT_ANY, "EDIT_START"}, EDIT_COMMIT{EDIT_ANY, "EDIT_COMMIT"},
            EDIT_CANCEL{EDIT_ANY, "EDIT_CANCEL"};
        class Focus final : public detail::RowFocusModel<ItemPtr>
        {
        public:
            explicit Focus(const TreeView& view) : view_(view) {}

        protected:
            [[nodiscard]] int getItemCount() const override { return view_.rows_.size(); }
            [[nodiscard]] ItemPtr getModelItem(int index) const override { return view_.rows_.get(index); }

        private:
            const TreeView& view_;
        };
        class Selection final : public detail::RowSelectionModel<ItemPtr>
        {
        public:
            explicit Selection(const TreeView& view) : view_(view) {}
            /// An item of the tree that is under a collapsed one is brought into view first, as in JavaFX.
            void selectItem(const ItemPtr& item) override
            {
                detail::revealTreeItem(item, view_.getRoot());
                detail::RowSelectionModel<ItemPtr>::selectItem(item);
            }

        protected:
            [[nodiscard]] int getItemCount() const override { return view_.rows_.size(); }
            [[nodiscard]] ItemPtr getModelItem(int index) const override { return view_.rows_.get(index); }
            [[nodiscard]] int getFocusedIndex() const override { return view_.getFocusModel() ? view_.getFocusModel()->getFocusedIndex() : -1; }
            void focus(int index) override
            {
                if (view_.getFocusModel())
                    view_.getFocusModel()->focus(index);
            }

        private:
            const TreeView& view_;
        };
        [[nodiscard]] skin::TreeViewSkin<T>* treeSkin() const { return dynamic_cast<skin::TreeViewSkin<T>*>(this->getSkin().get()); }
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
                changes_ = root->addEventHandler(TreeItem<T>::treeNotificationEvent(), [this](typename TreeItem<T>::TreeModificationEvent& event) {
                    if (event.getEventType().isA(TreeItem<T>::expandedItemCountChangeEvent()))
                        rowsChanged();
                    else
                        showRows();
                });
            rowsChanged();
        }
        void rowsChanged()
        {
            const auto shift = rows_.update(getRoot(), isShowRoot());
            if (auto* focus = dynamic_cast<detail::RowFocusModel<ItemPtr>*>(getFocusModel().get()))
                focus->itemsChanged(shift);
            if (auto* selection = dynamic_cast<detail::RowSelectionModel<ItemPtr>*>(getSelectionModel().get()))
                selection->itemsChanged(shift);
            expandedItemCount_.store(rows_.size());
            showRows();
        }
        void showRows();

        detail::TreeRows<T> rows_;
        bool unfocusWhenShown_ = false;
        util::ScopedSubscription shown_;
        css::OwnedProperty<ItemPtr> root_;
        css::OwnedProperty<bool> showRoot_;
        css::OwnedProperty<std::shared_ptr<MultipleSelectionModel<ItemPtr>>> selectionModel_;
        css::OwnedProperty<std::shared_ptr<FocusModel<ItemPtr>>> focusModel_;
        css::OwnedProperty<CellFactory> cellFactory_;
        css::StyleableProperty<double> fixedCellSize_;
        css::OwnedProperty<bool> editable_;
        css::StoredProperty<ItemPtr> editingItem_;
        css::StoredProperty<int> expandedItemCount_;
        util::ScopedSubscription changes_;
    };

    namespace skin
    {
        /// A label that begins further right for deeper items, with an arrow before it.
        template <typename T>
        class TreeCellSkin : public LabeledSkin
        {
        public:
            explicit TreeCellSkin(TreeCell<T>& cell) : LabeledSkin(cell), arrow_(detail::makeDisclosureNode()), indent_(&cell, &cell, "indent", "-fx-indent", 13.0, [&cell] { cell.requestLayout(); })
            {
                consumeMouseEvents(false);
                registerChangeListener(cell.treeItemProperty(), [this] { updateArrow(); });
                registerChangeListener(cell.disclosureNodeProperty(), [this] { updateArrow(); });
                keep(cell.addEventFilter(input::MouseEvent::MOUSE_PRESSED, [this](input::MouseEvent& event) {
                    const auto item = this->cell().getTreeItem();
                    if (!item || item->isLeaf() || event.getButton() != input::MouseButton::PRIMARY || !node()->isVisible())
                        return;
                    if (!node()->getBoundsInParent().contains(geometry::Point2D(event.getX(), event.getY())))
                        return;
                    if (this->cell().getTreeView() != nullptr)
                        this->cell().getTreeView()->requestFocus();
                    item->setExpanded(!item->isExpanded());
                    event.consume();
                }));
                updateArrow();
            }
            /// How much further right each level begins.
            CNAUI_PROPERTY(double, Indent, indent)
            /// To be called when the item was opened, closed or got its first child.
            void updateArrow()
            {
                const auto item = cell().getTreeItem();
                const auto arrow = node();
                if (extraChildren_ != std::vector<NodePtr>{arrow})
                {
                    extraChildren_ = {arrow};
                    updateChildren();
                }
                arrow->setVisible(item && !item->isLeaf());
                arrow->setRotate(item && item->isExpanded() ? 90 : 0);
                cell().pseudoClassStateChanged(css::PseudoClass::getPseudoClass("expanded"), item && !item->isLeaf() && item->isExpanded());
                cell().pseudoClassStateChanged(css::PseudoClass::getPseudoClass("collapsed"), item && !(!item->isLeaf() && item->isExpanded()));
                cell().requestLayout();
            }
            [[nodiscard]] double computeMinWidth(double h, double t, double r, double b, double l) const override { return LabeledSkin::computeMinWidth(h, t, r, b, l) + before(); }
            [[nodiscard]] double computePrefWidth(double h, double t, double r, double b, double l) const override { return LabeledSkin::computePrefWidth(h, t, r, b, l) + before(); }
            [[nodiscard]] double computePrefHeight(double w, double t, double r, double b, double l) const override
            {
                return LabeledSkin::computePrefHeight(w < 0 ? -1 : std::max(0.0, w - before()), t, r, b, l); // the arrow does not make a row higher, as in JavaFX
            }
            void layoutChildren(double x, double y, double w, double h) override
            {
                const double indent = before(), arrow = node()->prefWidth(-1);
                node()->resizeRelocate(x + indent - arrow, y, arrow, h);
                layoutLabelInArea(x + indent, y, std::max(0.0, w - indent), h);
            }

        private:
            [[nodiscard]] TreeCell<T>& cell() const { return static_cast<TreeCell<T>&>(control()); }
            [[nodiscard]] NodePtr node() const { return cell().getDisclosureNode() ? cell().getDisclosureNode() : arrow_; }
            [[nodiscard]] double before() const
            {
                int level = TreeView<T>::getTreeItemLevel(cell().getTreeItem());
                if (cell().getTreeView() != nullptr && !cell().getTreeView()->isShowRoot())
                    --level;
                return std::max(0, level) * indent_.get() + node()->prefWidth(-1);
            }
            NodePtr arrow_;
            css::StyleableProperty<double> indent_;
        };

        template <typename T>
        class TreeViewSkin : public SkinBase<TreeView<T>>
        {
            using View = TreeView<T>;
            using ItemPtr = typename View::ItemPtr;
            class Rows final : public detail::ModelRows<MultipleSelectionModel<ItemPtr>, FocusModel<ItemPtr>>
            {
            public:
                explicit Rows(View& view) : view_(view) {}
                [[nodiscard]] int count() const override { return view_.getExpandedItemCount(); }
                bool edit(int index) override
                {
                    if (!view_.isEditable())
                        return false;
                    view_.edit(view_.getTreeItem(index));
                    return true;
                }

            protected:
                [[nodiscard]] MultipleSelectionModel<ItemPtr>* selection() const override { return view_.getSelectionModel().get(); }
                [[nodiscard]] FocusModel<ItemPtr>* focusModel() const override { return view_.getFocusModel().get(); }

            private:
                View& view_;
            };

        public:
            [[nodiscard]] int getItemCount() const { return this->getSkinnable().getExpandedItemCount(); }
            explicit TreeViewSkin(View& view) : SkinBase<View>(view), flow_(std::make_shared<VirtualFlow>())
            {
                this->getChildren().setAll(flow_);
                this->keep(view.addEventHandler(input::KeyEvent::KEY_PRESSED, [this](input::KeyEvent& event) {
                    if (getSkinnable().isFocused() && branchKey(event))
                        event.consume();
                }));
                behavior_ = std::make_unique<detail::RowBehavior>(view, *flow_, std::make_unique<Rows>(view));
                this->keep(flow_->addEventHandler(input::MouseEvent::MOUSE_PRESSED, [this](input::MouseEvent& event) {
                    auto& v = getSkinnable();
                    if (event.getClickCount() != 2 || event.getButton() != input::MouseButton::PRIMARY || v.isEditable())
                        return;
                    if (const auto item = v.getSelectionModel()->getSelectedItem(); item && !item->isLeaf())
                        item->setExpanded(!item->isExpanded());
                }));
                this->registerChangeListener(view.cellFactoryProperty(), [this] { updateFactory(); });
                this->registerChangeListener(view.fixedCellSizeProperty(), [this] { flow_->setFixedCellSize(std::max(0.0, getSkinnable().getFixedCellSize())); });
                this->registerChangeListener(view.focusedProperty(), [this] { updateCells(); });
                this->registerChangeListener(view.selectionModelProperty(), [this] { watchModels(); });
                this->registerChangeListener(view.focusModelProperty(), [this] { watchModels(); });
                flow_->setFixedCellSize(std::max(0.0, view.getFixedCellSize()));
                updateFactory();
                watchModels();
                rowsChanged();
            }
            using SkinBase<View>::getSkinnable;
            [[nodiscard]] VirtualFlow& flow() const { return *flow_; }
            void rowsChanged()
            {
                flow_->setCellCount(getSkinnable().getExpandedItemCount());
                flow_->reconfigureCells();
            }
            void updateCells()
            {
                for (const auto& cell : std::vector<VirtualFlow::CellPtr>(flow_->cells()))
                    cell->updateIndex(cell->getIndex());
            }
            [[nodiscard]] double computePrefWidth(double, double, double right, double, double left) const override { (void)left, (void)right; return detail::LIST_WIDTH; }
            [[nodiscard]] double computePrefHeight(double, double, double, double, double) const override { return 400; }
            // As in JavaFX the least size is what the insets take: 2 by 2.
            [[nodiscard]] double computeMinWidth(double, double, double r, double, double l) const override { return l + r; }
            [[nodiscard]] double computeMinHeight(double, double t, double, double b, double) const override { return t + b; }
            void layoutChildren(double x, double y, double w, double h) override { flow_->resizeRelocate(x, y, w, h); }

        private:
            bool branchKey(input::KeyEvent& event)
            {
                using input::KeyCode;
                auto& v = getSkinnable();
                const auto& m = event.modifiers();
                // The keys that open and close work on the selected row, as in JavaFX: without one they do nothing.
                const auto item = v.getSelectionModel() ? v.getSelectionModel()->getSelectedItem() : nullptr;
                if (!item || m.control || m.alt || m.meta || m.shift)
                    return false;
                const auto go = [&](int row) {
                    if (row < 0)
                        return;
                    v.getSelectionModel()->clearAndSelect(row);
                    flow_->scrollTo(row);
                };
                switch (cnaui::detail::logicalKey(v, event.getCode()))
                {
                case KeyCode::RIGHT:
                    if (item->isLeaf())
                        return true;
                    if (item->isExpanded())
                        go(v.getRow(item->getChildren().get(0)));
                    item->setExpanded(true);
                    return true;
                case KeyCode::LEFT:
                    if (!item->isLeaf() && item->isExpanded())
                        item->setExpanded(false);
                    else
                        go(v.getRow(item->getParent()));
                    return true;
                case KeyCode::ADD:
                case KeyCode::PLUS: item->setExpanded(true); return true;
                case KeyCode::SUBTRACT:
                case KeyCode::MINUS: item->setExpanded(false); return true;
                case KeyCode::MULTIPLY: expandAll(*item); return true;
                default: return false;
                }
            }
            static void expandAll(TreeItem<T>& item)
            {
                if (item.isLeaf())
                    return;
                item.setExpanded(true);
                for (const auto& child : std::vector<ItemPtr>(item.getChildren().asVector()))
                    expandAll(*child);
            }
            void updateFactory()
            {
                flow_->setCellFactory([&view = getSkinnable()]() -> VirtualFlow::CellPtr {
                    std::shared_ptr<TreeCell<T>> cell;
                    if (view.getCellFactory())
                        cell = view.getCellFactory()(view);
                    if (!cell)
                        cell = std::make_shared<DefaultCell>();
                    cell->updateTreeView(&view);
                    return cell;
                });
            }
            void watchModels()
            {
                selection_ = {};
                focus_ = {};
                if (const auto& model = getSkinnable().getSelectionModel())
                    selection_ = model->getSelectedIndices().subscribe([this] { updateCells(); });
                if (const auto& model = getSkinnable().getFocusModel())
                    focus_ = model->focusedIndexProperty().subscribe([this, raw = model.get()] {
                        (void)raw->getFocusedIndex();
                        updateCells();
                    });
                updateCells();
            }
            class DefaultCell final : public TreeCell<T>
            {
            protected:
                void updateItem(const T& item, bool empty) override
                {
                    TreeCell<T>::updateItem(item, empty);
                    this->showItem(item, empty);
                    if (!empty && this->getTreeItem() && this->getTreeItem()->getGraphic())
                        this->setGraphic(this->getTreeItem()->getGraphic());
                    else if constexpr (!std::is_convertible_v<T, NodePtr>)
                        this->setGraphic(nullptr);
                }
            };
            std::shared_ptr<VirtualFlow> flow_;
            std::unique_ptr<detail::RowBehavior> behavior_;
            util::ScopedSubscription selection_, focus_;
        };
    }

    // ---- TreeCell -----------------------------------------------------------------------------

    template <typename T>
    void TreeCell<T>::updateIndex(int index)
    {
        auto* view = getTreeView();
        const auto item = view != nullptr ? view->getTreeItem(index) : nullptr;
        if (this->isEditing() && item != getTreeItem())
            cancelEdit();
        IndexedCell<T>::updateIndex(index);
        const bool other = item != getTreeItem();
        updateTreeItem(item);
        if (item)
        {
            if (const T value = item->getValue(); other || this->isEmpty() || this->isItemChanged(this->getItem(), value) || (item->getGraphic() && item->getGraphic() != this->getGraphic()))
                this->updateItem(value, false);
        }
        else
            this->updateItem(T(), true);
        if (auto* skin = dynamic_cast<skin::TreeCellSkin<T>*>(this->getSkin().get()))
            skin->updateArrow();
        this->updateSelected(item && view->getSelectionModel() && view->getSelectionModel()->isSelected(index));
        this->showFocused(item && view->isFocused() && view->getFocusModel() && view->getFocusModel()->isFocused(index));
        if (item && view->getEditingItem() == item && !this->isEditing())
            startEdit();
    }
    template <typename T>
    void TreeCell<T>::startEdit()
    {
        auto* view = getTreeView();
        if (view == nullptr || !view->isEditable() || this->isEditing() || !getTreeItem())
            return;
        IndexedCell<T>::startEdit();
        if (!this->isEditing())
            return;
        view->editingItem_.store(getTreeItem());
        typename TreeView<T>::EditEvent event(TreeView<T>::EDIT_START, *view, getTreeItem(), this->getItem(), T());
        view->fireEvent(event);
    }
    template <typename T>
    void TreeCell<T>::commitEdit(const T& newValue)
    {
        if (!this->isEditing())
            return;
        const T value = newValue;
        const auto keep = this->shared_from_this();
        IndexedCell<T>::commitEdit(value);
        if (auto* view = getTreeView())
        {
            view->editingItem_.store(nullptr);
            typename TreeView<T>::EditEvent event(TreeView<T>::EDIT_COMMIT, *view, getTreeItem(), this->getItem(), value);
            view->fireEvent(event);
            if (getTreeItem())
                this->updateItem(getTreeItem()->getValue(), false);
            view->requestFocus();
        }
    }
    template <typename T>
    void TreeCell<T>::cancelEdit()
    {
        if (!this->isEditing())
            return;
        IndexedCell<T>::cancelEdit();
        if (auto* view = getTreeView())
        {
            const bool had = this->isFocusWithin();
            view->editingItem_.store(nullptr);
            typename TreeView<T>::EditEvent event(TreeView<T>::EDIT_CANCEL, *view, getTreeItem(), this->getItem(), T());
            view->fireEvent(event);
            if (had)
                view->requestFocus();
        }
    }

    // ---- TreeView -----------------------------------------------------------------------------

    template <typename T>
    void TreeView<T>::showRows()
    {
        if (auto* skin = treeSkin())
            skin->rowsChanged();
    }
    template <typename T>
    void TreeView<T>::edit(const ItemPtr& item)
    {
        this->ensureSkin();
        auto* skin = treeSkin();
        if (!isEditable() || skin == nullptr || item == getEditingItem())
            return;
        if (const ItemPtr old = getEditingItem())
        {
            editingItem_.store(nullptr);
            if (const auto cell = skin->flow().getVisibleCell(getRow(old)))
                cell->cancelEdit();
        }
        const int row = item ? getRow(item) : -1;
        if (row < 0)
            return;
        if (const auto cell = skin->flow().getVisibleCell(row))
            return cell->startEdit();
        editingItem_.store(item);
        skin->flow().scrollTo(row);
    }
    template <typename T>
    void TreeView<T>::scrollTo(int row)
    {
        this->fireEvent(ScrollToEvent<int>(ScrollToEvent<int>::scrollToTopIndex(), row));
        this->ensureSkin();
        if (auto* skin = treeSkin())
            skin->flow().scrollToTop(std::max(0, row));
    }
    template <typename T>
    void TreeView<T>::refresh()
    {
        if (auto* skin = treeSkin())
            skin->flow().recreateCells();
    }
}
