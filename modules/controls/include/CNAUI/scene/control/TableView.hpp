// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/collections/transformation/SortedList.hpp"
#include "CNAUI/detail/TableModels.hpp"

namespace cnaui::scene::control
{
    template <typename S>
    class TableView;
    template <typename S>
    class TableRow;
    template <typename S, typename T>
    class TableCell;
    template <typename S, typename T = void>
    class TableColumn;
    template <typename S, typename T = void>
    class TablePosition;
}

namespace cnaui::detail
{
    template <typename S>
    struct TableTypes
    {
        using View = scene::control::TableView<S>;
        using Item = S;
        using RowValue = S;
        using Row = scene::control::TableRow<S>;
        using Column = scene::control::TableColumn<S>;
        using Position = scene::control::TablePosition<S>;
        template <typename T>
        using Cell = scene::control::TableCell<S, T>;
        template <typename T>
        using ColumnOf = scene::control::TableColumn<S, T>;
        static const S& rowValue(const S& item) { return item; }
    };
}

namespace cnaui::scene::control
{
    /// Where a cell is in a TableView. JavaFX has the type of the values as a second parameter.
    template <typename S, typename T>
    class TablePosition : public detail::TablePositionCore<detail::TableTypes<S>>
    {
    public:
        using detail::TablePositionCore<detail::TableTypes<S>>::TablePositionCore;
        [[nodiscard]] TableView<S>* getTableView() const { return this->view_; }
    };

    /// A column of a TableView whose values have an unknown type, like `TableColumn<S, ?>` in Java.
    template <typename S>
    class TableColumn<S, void> : public detail::ErasedColumn<detail::TableTypes<S>>
    {
    public:
        [[nodiscard]] TableView<S>* getTableView() const { return static_cast<TableView<S>*>(this->table()); }
        [[nodiscard]] beans::property::ReadOnlyProperty<TableView<S>*>& tableViewProperty() { return this->view_; }

    protected:
        using detail::ErasedColumn<detail::TableTypes<S>>::ErasedColumn;
    };

    /// A column of a TableView: gets values of the type T out of items of the type S.
    template <typename S, typename T>
    class TableColumn : public detail::TypedColumn<detail::TableTypes<S>, T>
    {
    public:
        explicit TableColumn(std::string text = {}) : detail::TypedColumn<detail::TableTypes<S>, T>(std::move(text)) {}
    };

    /// Shows a value in a TableView.
    template <typename S, typename T>
    class TableCell : public detail::TableCellCore<detail::TableTypes<S>, T>
    {
    public:
        TableCell() { this->getStyleClass().add("table-cell"); this->setAccessibleRole(AccessibleRole::TABLE_CELL); }
        [[nodiscard]] TableView<S>* getTableView() const { return this->view_.get(); }
        [[nodiscard]] beans::property::ReadOnlyProperty<TableView<S>*>& tableViewProperty() { return this->view_; }
        [[nodiscard]] TableRow<S>* getTableRow() const { return this->row_.get(); }
        [[nodiscard]] beans::property::ReadOnlyProperty<TableRow<S>*>& tableRowProperty() { return this->row_; }
        [[nodiscard]] std::string_view getTypeSelector() const override { return "TableCell"; }
    };

    /// A row of a TableView. Make your own to give rows another look or a context menu.
    template <typename S>
    class TableRow : public detail::TableRowCore<detail::TableTypes<S>>
    {
    public:
        TableRow() { this->getStyleClass().add("table-row-cell"); this->setAccessibleRole(AccessibleRole::TABLE_ROW); }
        [[nodiscard]] TableView<S>* getTableView() const { return this->view_.get(); }
        [[nodiscard]] beans::property::ReadOnlyProperty<TableView<S>*>& tableViewProperty() { return this->view_; }
        void updateTableView(TableView<S>* view) { this->updateOwner(view); }
        [[nodiscard]] std::string_view getTypeSelector() const override { return "TableRow"; }
    };

    /// Shows items in rows and their values in columns.
    ///
    /// Usually the items are shared pointers to objects with properties:
    /// @code
    /// auto name = std::make_shared<TableColumn<PersonPtr, std::string>>("Name");
    /// name->setCellValueFactory([](auto& data) -> auto& { return data.getValue()->nameProperty(); });
    /// table->getColumns().add(name);
    /// @endcode
    template <typename S>
    class TableView : public detail::TableViewCore<detail::TableTypes<S>>
    {
        using Core = detail::TableViewCore<detail::TableTypes<S>>;

    public:
        using ItemsPtr = std::shared_ptr<collections::ObservableList<S>>;
        using TableViewSelectionModel = detail::TableSelectionCore<detail::TableTypes<S>>;
        using TableViewFocusModel = detail::TableFocusCore<detail::TableTypes<S>>;

        TableView() : TableView(std::make_shared<collections::ObservableList<S>>()) {}
        explicit TableView(ItemsPtr items) : items_(this, "items", nullptr, [this] { itemsReplaced(); })
        {
            this->getStyleClass().setAll("table-view");
            this->setAccessibleRole(AccessibleRole::TABLE_VIEW);
            this->initialize();
            setItems(std::move(items));
        }
        [[nodiscard]] beans::property::Property<ItemsPtr>& itemsProperty() { return items_; }
        /// The items; an empty list while a binding gives the items null, for which JavaFX gives null and shows no items
        /// (tools/javafx-probes/NullItemsLab).
        [[nodiscard]] collections::ObservableList<S>& getItems() const { return items_.get() ? *items_.get() : *noItems_; }
        /// Another list is not sorted, unless it is a SortedList: then the sort order stays.
        void setItems(ItemsPtr items) { items_.set(items ? std::move(items) : std::make_shared<collections::ObservableList<S>>()); }
        using Core::scrollTo;
        void scrollTo(const S& item)
            requires(!std::is_same_v<S, int>)
        {
            for (int i = 0; i < getItems().size(); ++i)
                if (detail::valuesEqual(getItems().get(i), item))
                    return Core::scrollTo(i);
        }
        [[nodiscard]] std::string_view getTypeSelector() const override { return "TableView"; }

        /// @internal
        [[nodiscard]] int rowCount() const override { return items_.get() ? getItems().size() : 0; }
        [[nodiscard]] S rowItem(int row) const override { return getItems().get(row); }

    protected:
        bool sortRows() override
        {
            // Such a list cannot be changed; a SortedList follows comparatorProperty() if it is bound to it.
            if (dynamic_cast<collections::transformation::TransformationList<S>*>(&getItems()) != nullptr)
                return dynamic_cast<collections::transformation::SortedList<S>*>(&getItems()) != nullptr;
            if (const auto& comparator = this->getComparator())
                getItems().sort([&](const S& a, const S& b) { return comparator.compare(a, b) < 0; });
            return true;
        }

    private:
        void itemsReplaced()
        {
            size_ = getItems().size();
            changes_ = getItems().addListener([this](typename collections::ObservableList<S>::Change& change) {
                // Updates that a list hears through its extractor leave the rows as they are: JavaFX 21 shows them again only
                // where the cells follow properties (tools/javafx-probes/ExtractorTableLab).
                bool other = false;
                while (change.next())
                    other = other || !change.wasUpdated();
                change.reset();
                if (other)
                    this->rowsMoved(detail::IndexShift::of(change, std::exchange(size_, getItems().size())));
            });
            if (this->isEditingCell())
                this->edit(-1, nullptr);
            if (dynamic_cast<collections::transformation::SortedList<S>*>(&getItems()) == nullptr && !this->getSortOrder().isEmpty())
                this->getSortOrder().clear();
            if (this->getSelectionModel())
                this->getSelectionModel()->clearSelection();
            if (this->getFocusModel())
                this->getFocusModel()->focus(0);
            this->rowsChanged();
        }
        css::OwnedProperty<ItemsPtr> items_;
        std::shared_ptr<collections::ObservableList<S>> noItems_ = std::make_shared<collections::ObservableList<S>>(); ///< what getItems() gives for null items
        int size_ = 0;
        util::ScopedSubscription changes_;
    };
}
