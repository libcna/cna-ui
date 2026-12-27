// SPDX-License-Identifier: MIT
#pragma once

#include <algorithm>

#include "CNAUI/scene/control/ScrollToEvent.hpp"
#include "CNAUI/collections/FXCollections.hpp"
#include "CNAUI/detail/ListModels.hpp"
#include "CNAUI/detail/RowBehavior.hpp"
#include "CNAUI/scene/control/Skin.hpp"
#include "CNAUI/scene/layout/StackPane.hpp"
#include "CNAUI/util/Callback.hpp"

namespace cnaui::scene::control
{
    template <typename T>
    class ListView;

    namespace skin
    {
        template <typename T>
        class ListViewSkin;
    }

    /// Shows an item of a ListView or ComboBox.
    template <typename T>
    class ListCell : public IndexedCell<T>
    {
    public:
        ListCell() : listView_(this, "listView", nullptr) { this->getStyleClass().add("list-cell"); this->setAccessibleRole(AccessibleRole::LIST_ITEM); }
        CNAUI_READ_ONLY_PROPERTY(ListView<T>*, ListView, listView)
        /// Called by the control.
        void updateListView(ListView<T>* view) { listView_.store(view); }
        void updateIndex(int index) override;
        void startEdit() override;
        void commitEdit(const T& newValue) override;
        void cancelEdit() override;
        [[nodiscard]] std::string_view getTypeSelector() const override { return "ListCell"; }

    private:
        css::StoredProperty<ListView<T>*> listView_;
    };

    /// A list of items, of which any number can be selected.
    ///
    /// The items need a default value, which stands for "no item". They are shown as text (see
    /// detail::itemText); set a cell factory to show them in another way.
    template <typename T>
    class ListView : public Control
    {
    public:
        using ItemsPtr = std::shared_ptr<collections::ObservableList<T>>;
        using CellFactory = util::Callback<ListView<T>&, std::shared_ptr<ListCell<T>>>;

        /// Editing of an item began, ended with a new value, or was given up.
        class EditEvent : public event::Event
        {
        public:
            EditEvent(const event::EventType<EditEvent>& type, ListView<T>& view, const T& newValue, int index) : Event(type), view_(&view), newValue_(newValue), index_(index) {}
            [[nodiscard]] ListView<T>* getSource() const { return view_; }
            [[nodiscard]] int getIndex() const { return index_; }
            [[nodiscard]] const T& getNewValue() const { return newValue_; }

        private:
            ListView<T>* view_;
            T newValue_;
            int index_;
        };
        [[nodiscard]] static const event::EventType<EditEvent>& editAnyEvent() { return EDIT_ANY; }
        [[nodiscard]] static const event::EventType<EditEvent>& editStartEvent() { return EDIT_START; }
        [[nodiscard]] static const event::EventType<EditEvent>& editCommitEvent() { return EDIT_COMMIT; }
        [[nodiscard]] static const event::EventType<EditEvent>& editCancelEvent() { return EDIT_CANCEL; }

        ListView() : ListView(std::make_shared<collections::ObservableList<T>>()) {}
        explicit ListView(ItemsPtr items)
            : items_(this, "items", nullptr, [this] { itemsReplaced(); }), selectionModel_(this, "selectionModel", std::make_shared<Selection>(*this)),
              focusModel_(this, "focusModel", std::make_shared<Focus>(*this)), cellFactory_(this, "cellFactory", nullptr),
              orientation_(this, this, "orientation", "-fx-orientation", geometry::Orientation::VERTICAL, [this] { showOrientation(); }), placeholder_(this, "placeholder", nullptr),
              fixedCellSize_(this, this, "fixedCellSize", "-fx-fixed-cell-size", layout::Region::USE_COMPUTED_SIZE), editable_(this, "editable", false), editingIndex_(this, "editingIndex", -1)
        {
            this->getStyleClass().setAll("list-view");
            this->setAccessibleRole(AccessibleRole::LIST_VIEW);
            css::setInitial(this->focusTraversableProperty(), true);
            showOrientation();
            setItems(std::move(items));
            // By default a committed value goes into the list.
            setOnEditCommit([this](EditEvent& event) {
                if (event.getIndex() >= 0 && event.getIndex() < getItems().size())
                    getItems().set(event.getIndex(), event.getNewValue());
            });
        }
        [[nodiscard]] beans::property::Property<ItemsPtr>& itemsProperty() { return items_; }
        /// The items; an empty list while a binding gives the items null, for which JavaFX gives null and shows no items
        /// (tools/javafx-probes/NullItemsLab).
        [[nodiscard]] collections::ObservableList<T>& getItems() const { return items_.get() ? *items_.get() : *noItems_; }
        void setItems(ItemsPtr items) { items_.set(items ? std::move(items) : std::make_shared<collections::ObservableList<T>>()); }
        CNAUI_PROPERTY(std::shared_ptr<MultipleSelectionModel<T>>, SelectionModel, selectionModel)
        CNAUI_PROPERTY(std::shared_ptr<FocusModel<T>>, FocusModel, focusModel)
        CNAUI_PROPERTY(CellFactory, CellFactory, cellFactory)
        CNAUI_PROPERTY(geometry::Orientation, Orientation, orientation)
        /// Shown while there are no items.
        CNAUI_PROPERTY(NodePtr, Placeholder, placeholder)
        /// Adds ITEM_COUNT (int) and MULTIPLE_SELECTION.
        [[nodiscard]] std::any queryAccessibleAttribute(AccessibleAttribute attribute, const std::vector<std::any>& parameters = {}) override
        {
            if (attribute == AccessibleAttribute::ITEM_COUNT)
                return static_cast<int>(getItems().size());
            if (attribute == AccessibleAttribute::MULTIPLE_SELECTION)
                return getSelectionModel() && getSelectionModel()->getSelectionMode() == SelectionMode::MULTIPLE;
            return Control::queryAccessibleAttribute(attribute, parameters);
        }
        /// A positive size makes long lists faster, because no cell has to be measured.
        CNAUI_PROPERTY(double, FixedCellSize, fixedCellSize)
        CNAUI_BOOL_PROPERTY(Editable, editable)
        CNAUI_READ_ONLY_PROPERTY(int, EditingIndex, editingIndex)
#define CNAUI_EDIT_EVENT(Name, TYPE)                                                                                                                  \
    [[nodiscard]] beans::property::Property<event::EventHandler<EditEvent>>& on##Name##Property() { return this->eventHandlerProperty(TYPE, "on" #Name); } \
    [[nodiscard]] event::EventHandler<EditEvent> getOn##Name() const { return this->getEventHandler(TYPE); }                                          \
    void setOn##Name(event::EventHandler<EditEvent> handler) { on##Name##Property().set(std::move(handler)); }
        CNAUI_EDIT_EVENT(EditStart, EDIT_START)
        CNAUI_EDIT_EVENT(EditCommit, EDIT_COMMIT)
        CNAUI_EDIT_EVENT(EditCancel, EDIT_CANCEL)
#undef CNAUI_EDIT_EVENT

        /// Starts editing an item, or ends editing for the index -1.
        void edit(int index);
        /// Scrolls until the item is at the start of the view.
        void scrollTo(int index);
        CNAUI_SCROLL_TO_EVENT(ScrollTo, int, scrollToTopIndex)
        void scrollTo(const T& item)
            requires(!std::is_same_v<T, int>)
        {
            for (int i = 0; i < getItems().size(); ++i)
                if (detail::valuesEqual(getItems().get(i), item))
                    return scrollTo(i);
        }
        /// Shows the items again after something in them has changed without the list noticing.
        void refresh();
        [[nodiscard]] std::string_view getTypeSelector() const override { return "ListView"; }

    protected:
        [[nodiscard]] SkinPtr createDefaultSkin() override { return std::make_shared<skin::ListViewSkin<T>>(*this); }

    private:
        friend class ListCell<T>;
        static constexpr event::EventType<EditEvent> EDIT_ANY{event::Event::ANY, "LIST_VIEW_EDIT"}, EDIT_START{EDIT_ANY, "EDIT_START"}, EDIT_COMMIT{EDIT_ANY, "EDIT_COMMIT"},
            EDIT_CANCEL{EDIT_ANY, "EDIT_CANCEL"};

        class Focus final : public detail::RowFocusModel<T>
        {
        public:
            explicit Focus(const ListView& view) : view_(view) {}

        protected:
            [[nodiscard]] int getItemCount() const override { return view_.getItems().size(); }
            [[nodiscard]] T getModelItem(int index) const override { return view_.getItems().get(index); }

        private:
            const ListView& view_;
        };
        class Selection final : public detail::RowSelectionModel<T>
        {
        public:
            explicit Selection(const ListView& view) : view_(view) {}

        protected:
            [[nodiscard]] int getItemCount() const override { return view_.getItems().size(); }
            [[nodiscard]] T getModelItem(int index) const override { return view_.getItems().get(index); }
            [[nodiscard]] int getFocusedIndex() const override { return view_.getFocusModel() ? view_.getFocusModel()->getFocusedIndex() : -1; }
            void focus(int index) override
            {
                if (view_.getFocusModel())
                    view_.getFocusModel()->focus(index);
            }

        private:
            const ListView& view_;
        };

        [[nodiscard]] skin::ListViewSkin<T>* listSkin() const { return dynamic_cast<skin::ListViewSkin<T>*>(this->getSkin().get()); }
        void showOrientation()
        {
            this->pseudoClassStateChanged(css::PseudoClass::getPseudoClass("vertical"), getOrientation() == geometry::Orientation::VERTICAL);
            this->pseudoClassStateChanged(css::PseudoClass::getPseudoClass("horizontal"), getOrientation() == geometry::Orientation::HORIZONTAL);
        }
        void itemsReplaced()
        {
            size_ = getItems().size();
            changes_ = getItems().addListener([this](typename collections::ObservableList<T>::Change& change) {
                // Updates of items that a list hears through its extractor; their cells show them again.
                std::vector<std::pair<int, int>> updated;
                bool other = false;
                while (change.next())
                    if (change.wasUpdated())
                        updated.emplace_back(change.getFrom(), change.getTo());
                    else
                        other = true;
                change.reset();
                if (!other)
                {
                    // Nothing moved: no other cell is touched, as in JavaFX.
                    if (auto* skin = listSkin())
                        skin->itemsUpdated(updated);
                    return;
                }
                const auto shift = detail::IndexShift::of(change, std::exchange(size_, getItems().size()));
                if (getEditingIndex() >= 0)
                    edit(-1);
                if (auto* focus = dynamic_cast<detail::RowFocusModel<T>*>(getFocusModel().get()))
                    focus->itemsChanged(shift);
                if (auto* selection = dynamic_cast<detail::RowSelectionModel<T>*>(getSelectionModel().get()))
                    selection->itemsChanged(shift);
                itemsChanged();
                if (auto* skin = listSkin(); skin != nullptr && !updated.empty())
                    skin->itemsUpdated(updated);
            });
            if (getSelectionModel())
                getSelectionModel()->clearSelection();
            if (getFocusModel())
                getFocusModel()->focus(0);
            itemsChanged();
        }
        void itemsChanged();

        css::OwnedProperty<ItemsPtr> items_;

        std::shared_ptr<collections::ObservableList<T>> noItems_ = std::make_shared<collections::ObservableList<T>>(); ///< what getItems() gives for null items
        css::OwnedProperty<std::shared_ptr<MultipleSelectionModel<T>>> selectionModel_;
        css::OwnedProperty<std::shared_ptr<FocusModel<T>>> focusModel_;
        css::OwnedProperty<CellFactory> cellFactory_;
        css::StyleableProperty<geometry::Orientation> orientation_;
        css::OwnedProperty<NodePtr> placeholder_;
        css::StyleableProperty<double> fixedCellSize_;
        css::OwnedProperty<bool> editable_;
        css::StoredProperty<int> editingIndex_;
        int size_ = 0;
        util::ScopedSubscription changes_;
    };

    namespace skin
    {
        template <typename T>
        class ListViewSkin : public SkinBase<ListView<T>>
        {
            using View = ListView<T>;
            class Rows final : public detail::ModelRows<MultipleSelectionModel<T>, FocusModel<T>>
            {
            public:
                explicit Rows(View& view) : view_(view) {}
                [[nodiscard]] int count() const override { return view_.getItems().size(); }
                bool edit(int index) override
                {
                    if (!view_.isEditable())
                        return false;
                    view_.edit(index);
                    return true;
                }

            protected:
                [[nodiscard]] MultipleSelectionModel<T>* selection() const override { return view_.getSelectionModel().get(); }
                [[nodiscard]] FocusModel<T>* focusModel() const override { return view_.getFocusModel().get(); }

            private:
                View& view_;
            };

        public:
            [[nodiscard]] int getItemCount() const { return this->getSkinnable().getItems().size(); }
            explicit ListViewSkin(View& view)
                : SkinBase<View>(view), flow_(std::make_shared<VirtualFlow>()), empty_(std::make_shared<layout::StackPane>()), behavior_(view, *flow_, std::make_unique<Rows>(view))
            {
                empty_->getStyleClass().setAll("placeholder");
                empty_->setMouseTransparent(true);
                this->getChildren().setAll(flow_, empty_);
                this->registerChangeListener(view.cellFactoryProperty(), [this] { updateFactory(); });
                this->registerChangeListener(view.orientationProperty(), [this] { updateOrientation(); });
                this->registerChangeListener(view.fixedCellSizeProperty(), [this] { flow_->setFixedCellSize(std::max(0.0, getSkinnable().getFixedCellSize())); });
                this->registerChangeListener(view.placeholderProperty(), [this] { updatePlaceholder(); });
                this->registerChangeListener(view.focusedProperty(), [this] { updateCells(); });
                this->registerChangeListener(view.selectionModelProperty(), [this] { watchModels(); });
                this->registerChangeListener(view.focusModelProperty(), [this] { watchModels(); });
                flow_->setFixedCellSize(std::max(0.0, view.getFixedCellSize()));
                updateFactory();
                updateOrientation();
                updatePlaceholder();
                watchModels();
                itemsChanged();
            }
            using SkinBase<View>::getSkinnable;
            [[nodiscard]] VirtualFlow& flow() const { return *flow_; }
            [[nodiscard]] detail::RowBehavior& behavior() { return behavior_; }
            void itemsChanged()
            {
                flow_->setCellCount(getSkinnable().getItems().size());
                flow_->reconfigureCells();
                showPlaceholder();
            }
            /// The placeholder takes the place of the rows: no empty cells are behind it.
            void showPlaceholder()
            {
                empty_->setVisible(getSkinnable().getItems().isEmpty() && getSkinnable().getPlaceholder() != nullptr);
                flow_->setVisible(!empty_->isVisible());
            }
            /// The cells of items that changed inside, as a list with an extractor tells, show them again: updateItem runs
            /// once for each, though the item is the same object (JavaFX 21, tools/javafx-probes/ExtractorCellLab).
            void itemsUpdated(const std::vector<std::pair<int, int>>& ranges)
            {
                auto& items = getSkinnable().getItems();
                for (const auto& cell : std::vector<VirtualFlow::CellPtr>(flow_->cells()))
                {
                    const int index = cell->getIndex();
                    auto* list = dynamic_cast<ListCell<T>*>(cell.get());
                    if (list != nullptr && index >= 0 && index < items.size() && std::ranges::any_of(ranges, [index](const auto& r) { return index >= r.first && index < r.second; }))
                        list->showValue(items.get(index), false);
                }
            }
            /// Shows selection and focus without another layout.
            void updateCells()
            {
                for (const auto& cell : std::vector<VirtualFlow::CellPtr>(flow_->cells()))
                    cell->updateIndex(cell->getIndex());
            }

            [[nodiscard]] double computePrefWidth(double, double, double right, double, double left) const override { (void)left; (void)right; return detail::LIST_WIDTH; } // whichever way the list lies, as in JavaFX
            [[nodiscard]] double computePrefHeight(double, double, double, double, double) const override { return 400; }
            // As in JavaFX the least size is what the insets take: 2 by 2.
            [[nodiscard]] double computeMinWidth(double, double, double r, double, double l) const override { return l + r; }
            [[nodiscard]] double computeMinHeight(double, double t, double, double b, double) const override { return t + b; }
            void layoutChildren(double x, double y, double w, double h) override
            {
                flow_->resizeRelocate(x, y, w, h);
                empty_->resizeRelocate(x, y, w, h);
            }

        private:
            [[nodiscard]] bool vertical() const { return getSkinnable().getOrientation() == geometry::Orientation::VERTICAL; }
            void updateFactory()
            {
                flow_->setCellFactory([&view = getSkinnable()]() -> VirtualFlow::CellPtr {
                    std::shared_ptr<ListCell<T>> cell;
                    if (view.getCellFactory())
                        cell = view.getCellFactory()(view);
                    if (!cell)
                        cell = std::make_shared<DefaultCell>();
                    cell->updateListView(&view);
                    return cell;
                });
            }
            void updateOrientation()
            {
                flow_->setVertical(vertical());
                behavior_.setVertical(vertical());
            }
            void updatePlaceholder()
            {
                empty_->getChildren().clear();
                if (getSkinnable().getPlaceholder())
                    empty_->getChildren().add(getSkinnable().getPlaceholder());
                showPlaceholder();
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
            class DefaultCell final : public ListCell<T>
            {
            protected:
                void updateItem(const T& item, bool empty) override
                {
                    ListCell<T>::updateItem(item, empty);
                    this->showItem(item, empty);
                }
            };

            std::shared_ptr<VirtualFlow> flow_;
            std::shared_ptr<layout::StackPane> empty_;
            detail::RowBehavior behavior_;
            util::ScopedSubscription selection_, focus_;
        };
    }

    // ---- ListCell -----------------------------------------------------------------------------

    template <typename T>
    void ListCell<T>::updateIndex(int index)
    {
        if (this->isEditing() && index != this->getIndex())
            cancelEdit();
        IndexedCell<T>::updateIndex(index);
        auto* view = getListView();
        const bool inside = view != nullptr && index >= 0 && index < view->getItems().size();
        const T item = inside ? view->getItems().get(index) : T();
        if (this->isEmpty() == inside || !inside || this->isItemChanged(this->getItem(), item))
            this->updateItem(item, !inside);
        this->updateSelected(inside && view->getSelectionModel() && view->getSelectionModel()->isSelected(index));
        this->showFocused(inside && view->isFocused() && view->getFocusModel() && view->getFocusModel()->isFocused(index));
        if (view != nullptr && view->getEditingIndex() == index && inside && !this->isEditing())
            startEdit();
    }
    template <typename T>
    void ListCell<T>::startEdit()
    {
        auto* view = getListView();
        if (view == nullptr || !view->isEditable() || this->isEditing())
            return;
        IndexedCell<T>::startEdit();
        if (!this->isEditing())
            return;
        view->editingIndex_.store(this->getIndex());
        typename ListView<T>::EditEvent event(ListView<T>::EDIT_START, *view, T(), this->getIndex());
        view->fireEvent(event);
    }
    template <typename T>
    void ListCell<T>::commitEdit(const T& newValue)
    {
        if (!this->isEditing())
            return;
        const T value = newValue; // the editor may go away
        const auto keep = this->shared_from_this();
        IndexedCell<T>::commitEdit(value);
        if (auto* view = getListView())
        {
            const int index = this->getIndex();
            view->editingIndex_.store(-1);
            typename ListView<T>::EditEvent event(ListView<T>::EDIT_COMMIT, *view, value, index);
            view->fireEvent(event);
            if (this->getIndex() == index)
                this->updateItem(index < view->getItems().size() ? view->getItems().get(index) : T(), index >= view->getItems().size());
            view->requestFocus();
        }
    }
    template <typename T>
    void ListCell<T>::cancelEdit()
    {
        if (!this->isEditing())
            return;
        IndexedCell<T>::cancelEdit();
        if (auto* view = getListView())
        {
            const bool had = view->getScene() != nullptr && this->isFocusWithin();
            view->editingIndex_.store(-1);
            typename ListView<T>::EditEvent event(ListView<T>::EDIT_CANCEL, *view, T(), this->getIndex());
            view->fireEvent(event);
            if (had)
                view->requestFocus();
        }
    }

    // ---- ListView -----------------------------------------------------------------------------

    template <typename T>
    void ListView<T>::edit(int index)
    {
        if (!isEditable())
            return;
        this->ensureSkin();
        auto* skin = listSkin();
        if (skin == nullptr || index == getEditingIndex())
            return;
        const int old = getEditingIndex();
        const auto cancelOld = [&] {
            editingIndex_.store(-1);
            if (const auto cell = old >= 0 ? skin->flow().getVisibleCell(old) : nullptr)
                cell->cancelEdit();
        };
        // The cells take the change in the order of their rows, as in JavaFX 21 (tools/javafx-probes/ListEditLab: from row 2
        // to row 1 the start comes before the cancel); an index past the items is kept, and nothing begins.
        const auto cell = index >= 0 && index < getItems().size() ? skin->flow().getVisibleCell(index) : nullptr;
        if (cell && old > index)
        {
            cell->startEdit();
            cancelOld();
            editingIndex_.store(index);
            return;
        }
        cancelOld();
        if (index < 0)
            return;
        if (index >= getItems().size())
            return editingIndex_.store(index);
        if (cell)
            return cell->startEdit();
        editingIndex_.store(index); // the cell begins when it comes into view
        skin->flow().scrollTo(index);
    }
    template <typename T>
    void ListView<T>::scrollTo(int index)
    {
        this->fireEvent(ScrollToEvent<int>(ScrollToEvent<int>::scrollToTopIndex(), index));
        this->ensureSkin();
        if (auto* skin = listSkin())
            skin->flow().scrollToTop(std::max(0, index));
    }
    template <typename T>
    void ListView<T>::refresh()
    {
        if (auto* skin = listSkin())
            skin->flow().recreateCells();
    }
    template <typename T>
    void ListView<T>::itemsChanged()
    {
        if (auto* skin = listSkin())
            skin->itemsChanged();
    }
}
