// SPDX-License-Identifier: MIT
// The typed parts of tables and tree tables. `Types` names the public classes they belong to; see
// TableTypes in TableView.hpp and TreeTableTypes in TreeTableView.hpp.
#pragma once

#include <concepts>
#include <set>

#include "CNAUI/detail/SkinWithParts.hpp"
#include "CNAUI/collections/FXCollections.hpp"
#include "CNAUI/detail/CellValue.hpp"
#include "CNAUI/detail/ListModels.hpp"
#include "CNAUI/detail/TableControl.hpp"
#include "CNAUI/scene/control/SortEvent.hpp"
#include "CNAUI/util/Callback.hpp"
#include "CNAUI/util/Comparator.hpp"

namespace cnaui::detail
{
    /// A cell of a table, given by row and column. The row is -1 for "no cell".
    template <typename Types>
    class TablePositionCore
    {
    public:
        using View = typename Types::View;
        using ColumnPtr = std::shared_ptr<typename Types::Column>;
        TablePositionCore() = default;
        TablePositionCore(View* view, int row, ColumnPtr column) : view_(view), row_(row), column_(std::move(column)) {}
        [[nodiscard]] int getRow() const { return row_; }
        /// Index among the visible columns, or -1.
        [[nodiscard]] int getColumn() const { return view_ != nullptr && column_ ? view_->leafIndex(column_.get()) : -1; }
        [[nodiscard]] const ColumnPtr& getTableColumn() const { return column_; }
        friend bool operator==(const TablePositionCore& a, const TablePositionCore& b) { return a.row_ == b.row_ && a.column_ == b.column_ && a.view_ == b.view_; }

    protected:
        View* view_ = nullptr;
        int row_ = -1;
        ColumnPtr column_;
    };

    /// A column whose type of values is not known.
    template <typename Types>
    class ErasedColumn : public scene::control::TableColumnBase
    {
    public:
        using SortType = TableSortType;
        using Ptr = std::shared_ptr<typename Types::Column>;
        /// Columns below this one, which is then only a heading for them.
        [[nodiscard]] collections::ObservableList<Ptr>& getColumns() { return columns_; }
        [[nodiscard]] beans::property::Property<SortType>& sortTypeProperty() { return this->sortType_; }
        [[nodiscard]] SortType getSortType() const { return this->sortType_.get(); }
        void setSortType(SortType type) { this->sortType_.set(type); }
        [[nodiscard]] Ptr getParentColumn() const { return parent() != nullptr ? std::static_pointer_cast<typename Types::Column>(parent()->shared_from_this()) : nullptr; }

        /// @internal The order of two rows by the values in this column.
        [[nodiscard]] virtual int compareRows(const typename Types::Item& a, const typename Types::Item& b) const = 0;
        [[nodiscard]] std::vector<TableColumnPtr> children() const override { return {columns_.begin(), columns_.end()}; }
        void moveChild(int from, int to) override { moveItem(columns_, from, to); }
        template <typename List>
        static void moveItem(List& list, int from, int to)
        {
            auto all = list.asVector();
            const auto item = all[static_cast<std::size_t>(from)];
            all.erase(all.begin() + from);
            all.insert(all.begin() + to, item);
            list.setAll(std::move(all));
        }

    protected:
        explicit ErasedColumn(std::string text) : TableColumnBase(std::move(text)), view_(this, "tableView", nullptr)
        {
            columns_.subscribe([this] { this->structureChanged(); });
        }

        void attached() override { view_.store(static_cast<typename Types::View*>(this->table())); }
        css::StoredProperty<typename Types::View*> view_;

    private:
        collections::ObservableList<Ptr> columns_;
    };

    template <typename Types, typename T>
    class TypedColumn : public Types::Column
    {
    public:
        using Item = typename Types::Item;
        using View = typename Types::View;
        using Position = typename Types::Position;
        using CellType = typename Types::template Cell<T>;
        using Self = typename Types::template ColumnOf<T>;

        /// What a cell value factory gets.
        class CellDataFeatures
        {
        public:
            CellDataFeatures(View* view, const Self* column, Item value) : view_(view), column_(column), value_(std::move(value)) {}
            /// The item of the row.
            [[nodiscard]] const Item& getValue() const { return value_; }
            [[nodiscard]] View* getTableView() const { return view_; }
            [[nodiscard]] View* getTreeTableView() const { return view_; }
            [[nodiscard]] const Self* getTableColumn() const { return column_; }
            [[nodiscard]] const Self* getTreeTableColumn() const { return column_; }

        protected:
            View* view_;
            const Self* column_;
            Item value_;
        };
        /// Editing of a cell began, ended with a new value, or was given up. Sent to the column.
        class CellEditEvent : public event::Event
        {
        public:
            CellEditEvent(const event::EventType<CellEditEvent>& type, View* view, Position position, Item row, T oldValue, T newValue)
                : Event(type), view_(view), position_(std::move(position)), row_(std::move(row)), oldValue_(std::move(oldValue)), newValue_(std::move(newValue))
            {
            }
            [[nodiscard]] View* getTableView() const { return view_; }
            [[nodiscard]] View* getTreeTableView() const { return view_; }
            [[nodiscard]] const Position& getTablePosition() const { return position_; }
            [[nodiscard]] const Position& getTreeTablePosition() const { return position_; }
            [[nodiscard]] std::shared_ptr<Self> getTableColumn() const { return std::static_pointer_cast<Self>(position_.getTableColumn()); }
            [[nodiscard]] const Item& getRowValue() const { return row_; }
            [[nodiscard]] const T& getOldValue() const { return oldValue_; }
            [[nodiscard]] const T& getNewValue() const { return newValue_; }

        private:
            View* view_;
            Position position_;
            Item row_;
            T oldValue_, newValue_;
        };
        using ValueFactory = util::Callback<const CellDataFeatures&, CellValue<T>>;
        using CellFactory = util::Callback<Self&, std::shared_ptr<CellType>>;

    private:
        class DefaultCell final : public CellType
        {
        protected:
            void updateItem(const T& item, bool empty) override
            {
                CellType::updateItem(item, empty);
                this->showItem(item, empty);
            }
        };

    public:
        [[nodiscard]] static const event::EventType<CellEditEvent>& editAnyEvent() { return EDIT_ANY; }
        [[nodiscard]] static const event::EventType<CellEditEvent>& editStartEvent() { return EDIT_START; }
        [[nodiscard]] static const event::EventType<CellEditEvent>& editCommitEvent() { return EDIT_COMMIT; }
        [[nodiscard]] static const event::EventType<CellEditEvent>& editCancelEvent() { return EDIT_CANCEL; }

        /// By `<` if the values have it, and by their text otherwise.
        static inline const util::Comparator<T> DEFAULT_COMPARATOR = [](const T& x, const T& y) {
            if constexpr (requires { { x < y } -> std::convertible_to<bool>; })
                return x < y ? -1 : y < x ? 1 : 0;
            else
                return itemText(x).compare(itemText(y));
        };
        /// Cells that show the value as text, or the value itself if it is a node.
        static inline const CellFactory DEFAULT_CELL_FACTORY = [](Self&) -> std::shared_ptr<CellType> { return std::make_shared<DefaultCell>(); };

        /// Gives the value of a row in this column: a property of the item, an observable made for
        /// it, or just a value. A lambda that returns a property needs the return type `auto&`.
        CNAUI_PROPERTY(ValueFactory, CellValueFactory, cellValueFactory)
        CNAUI_PROPERTY(CellFactory, CellFactory, cellFactory)
        CNAUI_PROPERTY(util::Comparator<T>, Comparator, comparator)
#define CNAUI_EDIT_EVENT(Name, TYPE)                                                                                                                            \
    [[nodiscard]] beans::property::Property<event::EventHandler<CellEditEvent>>& on##Name##Property() { return this->eventHandlerProperty(TYPE, "on" #Name); } \
    [[nodiscard]] event::EventHandler<CellEditEvent> getOn##Name() const { return this->getEventHandler(TYPE); }                                             \
    void setOn##Name(event::EventHandler<CellEditEvent> handler) { on##Name##Property().set(std::move(handler)); }
        CNAUI_EDIT_EVENT(EditStart, EDIT_START)
        /// By default a new value goes into the property behind the cell, if there is one.
        CNAUI_EDIT_EVENT(EditCommit, EDIT_COMMIT)
        CNAUI_EDIT_EVENT(EditCancel, EDIT_CANCEL)
#undef CNAUI_EDIT_EVENT

        /// The value of a row given by its item, or by its index. Where the items are int themselves, as in TableView<int>,
        /// an int is the index, as Java takes an int for the index and an Integer for the item. @{
        template <typename U>
            requires std::convertible_to<const U&, const Item&>
        [[nodiscard]] CellValue<T> getCellObservableValue(const U& item) const
        {
            return itemValue(item);
        }
        [[nodiscard]] CellValue<T> getCellObservableValue(int row) const
        {
            const auto* view = static_cast<const View*>(this->table());
            return view != nullptr && row >= 0 && row < view->rowCount() ? itemValue(view->rowItem(row)) : CellValue<T>();
        }
        template <typename U>
            requires std::convertible_to<const U&, const Item&>
        [[nodiscard]] T getCellData(const U& item) const
        {
            return itemValue(item).getValue();
        }
        [[nodiscard]] T getCellData(int row) const { return getCellObservableValue(row).getValue(); }
        /// @}
        /// @internal The value of the row of @p item, whatever the type of the items.
        [[nodiscard]] CellValue<T> itemValue(const Item& item) const
        {
            return getCellValueFactory() ? getCellValueFactory()(CellDataFeatures(static_cast<View*>(this->table()), static_cast<const Self*>(this), item)) : CellValue<T>();
        }

        [[nodiscard]] int compareRows(const Item& a, const Item& b) const override
        {
            return getComparator() ? getComparator().compare(itemValue(a).getValue(), itemValue(b).getValue()) : 0;
        }
        [[nodiscard]] std::shared_ptr<scene::control::CellBase> makeCell(TableControl& table, scene::control::CellBase& row) override
        {
            std::shared_ptr<CellType> cell;
            if (getCellFactory())
                cell = getCellFactory()(static_cast<Self&>(*this));
            if (!cell)
                cell = std::make_shared<DefaultCell>();
            for (const auto& name : this->getStyleClass())
                cell->getStyleClass().add(name);
            // A copy, as observed in JavaFX: a cell may set a style of its own later, which replaces that of the column.
            // Other than there, a cell that still has the style of its column also gets the next one.
            if (cell->getStyle().empty())
            {
                cell->setStyle(this->getStyle());
                const std::weak_ptr<CellType> weak = cell;
                auto follow = std::make_shared<util::ScopedSubscription>(this->styleProperty().subscribe([weak, last = this->getStyle()](const std::string&, const std::string& now) mutable {
                    if (const auto held = weak.lock(); held && held->getStyle() == last)
                        held->setStyle(now);
                    last = now;
                }));
                cell->getProperties()["cnaui.column-style"] = std::move(follow);
            }
            if (cell->getId().empty())
                cell->setId(this->getId());
            cell->updateOwner(static_cast<View*>(&table), static_cast<typename Types::Row*>(&row), std::static_pointer_cast<Self>(this->shared_from_this()));
            return cell;
        }

    protected:
        explicit TypedColumn(std::string text)
            : Types::Column(std::move(text)), cellValueFactory_(this, "cellValueFactory", nullptr, [this] { refresh(); }), cellFactory_(this, "cellFactory", DEFAULT_CELL_FACTORY, [this] { refresh(); }),
              comparator_(this, "comparator", DEFAULT_COMPARATOR, [this] { this->sortingChanged(); })
        {
            setOnEditCommit([this](CellEditEvent& event) { (void)itemValue(event.getRowValue()).setValue(event.getNewValue()); });
        }

    private:
        static constexpr event::EventType<CellEditEvent> EDIT_ANY{event::Event::ANY, "TABLE_COLUMN_EDIT"}, EDIT_START{EDIT_ANY, "EDIT_START"}, EDIT_COMMIT{EDIT_ANY, "EDIT_COMMIT"},
            EDIT_CANCEL{EDIT_ANY, "EDIT_CANCEL"};
        void refresh()
        {
            if (this->table() != nullptr)
                this->table()->refresh();
        }
        css::OwnedProperty<ValueFactory> cellValueFactory_;
        css::OwnedProperty<CellFactory> cellFactory_;
        css::OwnedProperty<util::Comparator<T>> comparator_;
    };

    /// A cell in a column.
    template <typename Types, typename T>
    class TableCellCore : public scene::control::IndexedCell<T>
    {
        using Base = scene::control::IndexedCell<T>;

    public:
        using View = typename Types::View;
        using Row = typename Types::Row;
        using Item = typename Types::Item;
        using ColumnPtr = std::shared_ptr<typename Types::template ColumnOf<T>>;
        CNAUI_READ_ONLY_PROPERTY(ColumnPtr, TableColumn, tableColumn)
        /// Adds ROW_INDEX and COLUMN_INDEX (int) for a cell that shows an item.
        [[nodiscard]] std::any queryAccessibleAttribute(scene::AccessibleAttribute attribute, const std::vector<std::any>& parameters = {}) override
        {
            const auto* view = view_.get();
            if (view != nullptr && this->getIndex() >= 0 && attribute == scene::AccessibleAttribute::ROW_INDEX)
                return this->getIndex();
            if (view != nullptr && this->getIndex() >= 0 && getTableColumn() && attribute == scene::AccessibleAttribute::COLUMN_INDEX)
                return view->leafIndex(getTableColumn().get());
            return Base::queryAccessibleAttribute(attribute, parameters);
        }

        /// @internal
        void updateOwner(View* view, Row* row, ColumnPtr column)
        {
            view_.store(view);
            row_.store(row);
            tableColumn_.store(std::move(column));
        }
        void updateIndex(int index) override
        {
            if (this->isEditing() && index != this->getIndex())
                cancelEdit();
            Base::updateIndex(index);
            auto* view = view_.get();
            const auto& column = getTableColumn();
            const bool inside = view != nullptr && column && index >= 0 && index < view->rowCount();
            watch_ = {};
            const Item item = inside ? view->rowItem(index) : Item();
            const bool other = this->isEmpty() == inside || !valuesEqual(item, rowItem_);
            value_ = inside ? column->itemValue(item) : CellValue<T>();
            rowItem_ = item; // keeps the property behind the value alive
            if (value_.observable() != nullptr)
                watch_ = const_cast<beans::value::ObservableValue<T>*>(value_.observable())->subscribe([this] {
                    const T value = value_.getValue();
                    if (!this->isEditing())
                        this->updateItem(value, false);
                });
            if (const T value = value_.getValue(); other || this->isItemChanged(this->getItem(), value))
                this->updateItem(value, !inside);
            const bool cells = view != nullptr && view->cellSelection();
            this->updateSelected(inside && cells && view->getSelectionModel()->isSelected(index, column));
            this->showFocused(inside && cells && view->isFocused() && view->getFocusModel() && view->getFocusModel()->isFocused(index, column));
            if (inside && !this->isEditing() && view->isEditingAt(index, column.get()))
                startEdit();
        }
        void startEdit() override
        {
            auto* view = view_.get();
            const auto column = getTableColumn();
            if (view == nullptr || !column || !view->isEditable() || !column->isEditable() || (row_.get() != nullptr && !row_.get()->isEditable()) || this->isEditing())
                return;
            Base::startEdit();
            if (!this->isEditing())
                return;
            view->storeEditing(position());
            send(column->editStartEvent(), T());
        }
        void commitEdit(const T& newValue) override
        {
            if (!this->isEditing())
                return;
            const T value = newValue; // the editor may go away
            const auto keep = this->shared_from_this();
            auto* view = view_.get();
            const int index = this->getIndex();
            Base::commitEdit(value);
            if (view == nullptr)
                return;
            view->storeEditing({});
            send(getTableColumn()->editCommitEvent(), value);
            if (this->getIndex() == index && index < view->rowCount())
                this->updateItem(getTableColumn()->getCellData(index), false);
            view->requestFocus();
        }
        void cancelEdit() override
        {
            if (!this->isEditing())
                return;
            Base::cancelEdit();
            auto* view = view_.get();
            if (view == nullptr)
                return;
            const bool had = this->isFocusWithin();
            view->storeEditing({});
            send(getTableColumn()->editCancelEvent(), T());
            if (had)
                view->requestFocus();
        }

        /// JavaFX: updateTableView(), updateTableRow() and updateTableColumn(). For skins that build their own rows.
        /// @{
        void updateTableView(View* view) { view_.store(view); }
        void updateTableRow(Row* row) { row_.store(row); }
        void updateTableColumn(ColumnPtr column) { tableColumn_.store(std::move(column)); }
        /// @}

    protected:
        TableCellCore() : view_(this, "tableView", nullptr), row_(this, "tableRow", nullptr), tableColumn_(this, "tableColumn", nullptr) {}
        [[nodiscard]] scene::control::SkinPtr createDefaultSkin() override { return std::make_shared<TableCellSkin>(*this); }
        css::StoredProperty<View*> view_;
        css::StoredProperty<Row*> row_;

    private:
        using Event = typename Types::template ColumnOf<T>::CellEditEvent;
        [[nodiscard]] typename Types::Position position() const { return {view_.get(), this->getIndex(), getTableColumn()}; }
        void send(const event::EventType<Event>& type, const T& newValue)
        {
            Event event(type, view_.get(), position(), rowItem_, this->getItem(), newValue);
            getTableColumn()->fireEvent(event);
        }
        css::StoredProperty<ColumnPtr> tableColumn_;
        Item rowItem_{};
        CellValue<T> value_;
        util::ScopedSubscription watch_;
    };

    /// A row, which shows the cells of all visible columns.
    template <typename Types>
    class TableRowCore : public scene::control::IndexedCell<typename Types::RowValue>
    {
        using Value = typename Types::RowValue;
        using Base = scene::control::IndexedCell<Value>;

    public:
        using View = typename Types::View;
        void updateOwner(View* view)
        {
            view_.store(view);
            if (auto* skin = skinAs<TableRowSkin>(this->getSkin())) // set before the row belonged to the table
                skin->setTable(view);
        }
        void updateIndex(int index) override
        {
            Base::updateIndex(index);
            auto* view = view_.get();
            const bool inside = view != nullptr && index >= 0 && index < view->rowCount();
            const Value value = inside ? Types::rowValue(view->rowItem(index)) : Value();
            if (this->isEmpty() == inside || this->isItemChanged(this->getItem(), value))
                this->updateItem(value, !inside);
            const bool rows = inside && !view->cellSelection();
            this->updateSelected(rows && view->getSelectionModel() && view->getSelectionModel()->isSelected(index));
            this->showFocused(rows && view->isFocused() && view->getFocusModel() && view->getFocusModel()->isFocused(index));
            if (auto* skin = skinAs<TableRowSkin>(this->getSkin()))
                skin->update();
        }

    protected:
        TableRowCore() : view_(this, "tableView", nullptr) {}
        [[nodiscard]] scene::control::SkinPtr createDefaultSkin() override { return std::make_shared<TableRowSkin>(*this, view_.get()); }
        css::StoredProperty<View*> view_;
    };

    /// The row that has the keyboard, and its column if single cells can be selected.
    template <typename Types>
    class TableFocusCore final : public RowFocusModel<typename Types::Item>
    {
        using Base = RowFocusModel<typename Types::Item>;

    public:
        using View = typename Types::View;
        using Position = typename Types::Position;
        using ColumnPtr = std::shared_ptr<typename Types::Column>;
        explicit TableFocusCore(View& view) : view_(view), focusedCell_(this, "focusedCell", Position()) {}
        CNAUI_READ_ONLY_PROPERTY(Position, FocusedCell, focusedCell)
        using Base::isFocused;
        [[nodiscard]] bool isFocused(int row, const ColumnPtr& column) const { return Base::isFocused(row) && (!column || column == getFocusedCell().getTableColumn()); }
        void focus(int row) override { focus(row, nullptr); }
        void focus(int row, const ColumnPtr& column)
        {
            const bool known = row >= 0 && row < getItemCount();
            focusedCell_.store(known ? Position(&view_, row, column) : Position());
            Base::focus(row);
        }
        void focus(const Position& position) { focus(position.getRow(), position.getTableColumn()); }
        void focusAboveCell() { step(-1, 0); }
        void focusBelowCell() { step(1, 0); }
        void focusLeftCell() { step(0, -1); }
        void focusRightCell() { step(0, 1); }

    protected:
        [[nodiscard]] int getItemCount() const override { return view_.rowCount(); }
        [[nodiscard]] typename Types::Item getModelItem(int index) const override { return view_.rowItem(index); }

    private:
        void step(int rows, int columns)
        {
            const Position now = getFocusedCell();
            const int row = std::clamp(now.getRow() + rows, 0, std::max(0, getItemCount() - 1));
            const int count = static_cast<int>(view_.leaves().size()), column = std::clamp(std::max(0, now.getColumn()) + columns, 0, std::max(0, count - 1));
            focus(row, columns != 0 && count > 0 ? view_.getVisibleLeafColumn(column) : now.getTableColumn());
        }
        View& view_;
        css::StoredProperty<Position> focusedCell_;
    };

    /// Selection of rows, or of single cells if cellSelectionEnabled is set.
    template <typename Types>
    class TableSelectionCore final : public RowSelectionModel<typename Types::Item>
    {
        using Base = RowSelectionModel<typename Types::Item>;
        using Mode = scene::control::SelectionMode;

    public:
        using View = typename Types::View;
        using Position = typename Types::Position;
        using ColumnPtr = std::shared_ptr<typename Types::Column>;
        explicit TableSelectionCore(View& view) : view_(view), cellSelectionEnabled_(this, "cellSelectionEnabled", false, [this] {
            const int lead = this->getSelectedIndex();
            clearSelection();
            view_.selectionKindChanged();
            if (!isCellSelectionEnabled() && lead >= 0 && lead < getItemCount()) // back to rows: the last one stays, as in JavaFX
                select(lead);
        })
        {
            Base::getSelectedIndices().subscribe([this] {
                if (!isCellSelectionEnabled())
                    publish();
            });
        }
        CNAUI_BOOL_PROPERTY(CellSelectionEnabled, cellSelectionEnabled)
        /// The selected cells in the order of rows and columns. When rows are selected there is one
        /// position without column for each of them.
        [[nodiscard]] collections::ObservableList<Position>& getSelectedCells() { return positions_; }
        [[nodiscard]] View* getTableView() const { return &view_; }
        [[nodiscard]] View* getTreeTableView() const { return &view_; }

        using Base::isSelected;
        using Base::select;
        [[nodiscard]] bool isSelected(int row, const ColumnPtr& column) const
        {
            if (!isCellSelectionEnabled())
                return Base::isSelected(row);
            if (!column) // any cell of the row
                return std::ranges::any_of(cells_, [row](const Cell& cell) { return cell.row == row; });
            return std::ranges::find(cells_, Cell{row, column}) != cells_.end();
        }
        void select(int row, const ColumnPtr& column) { change(row, column, this->getSelectionMode() == Mode::MULTIPLE); }
        void clearAndSelect(int row, const ColumnPtr& column) { change(row, column, false); }
        void clearSelection(int row, const ColumnPtr& column)
        {
            if (!isCellSelectionEnabled())
                return Base::clearSelection(row);
            auto rest = cells_;
            std::erase_if(rest, [&](const Cell& cell) { return cell.row == row && (!column || cell.column == column); });
            store(std::move(rest), this->getSelectedIndex());
        }
        void selectRange(int minRow, const ColumnPtr& minColumn, int maxRow, const ColumnPtr& maxColumn)
        {
            if (!isCellSelectionEnabled())
                return this->selectRange(minRow, maxRow + 1);
            const int a = view_.leafIndex(minColumn.get()), b = view_.leafIndex(maxColumn.get());
            auto all = cells_;
            for (int row = std::max(0, std::min(minRow, maxRow)); row <= std::min(std::max(minRow, maxRow), getItemCount() - 1); ++row)
                for (int column = std::max(0, std::min(a, b)); column <= std::max(a, b); ++column)
                    all.push_back({row, view_.getVisibleLeafColumn(column)});
            store(std::move(all), maxRow);
            focusCell(maxRow, maxColumn);
        }
        using Base::selectRange;
        void selectAboveCell() { step(-1, 0); }
        void selectBelowCell() { step(1, 0); }
        void selectLeftCell() { step(0, -1); }
        void selectRightCell() { step(0, 1); }

        // With cells, a whole row means all of its cells.
        using Base::clearSelection;
        void clearSelection() override
        {
            cells_.clear();
            Base::clearSelection();
            publish();
        }
        void clearSelection(int row) override { isCellSelectionEnabled() ? clearSelection(row, nullptr) : Base::clearSelection(row); }
        void select(int row) override { isCellSelectionEnabled() && row >= 0 ? change(row, nullptr, this->getSelectionMode() == Mode::MULTIPLE) : Base::select(row); }
        void clearAndSelect(int row) override { isCellSelectionEnabled() && row >= 0 ? change(row, nullptr, false) : Base::clearAndSelect(row); }
        void selectAll() override
        {
            if (!isCellSelectionEnabled())
                return Base::selectAll();
            if (this->getSelectionMode() == Mode::SINGLE || view_.leaves().empty() || getItemCount() == 0)
                return;
            std::vector<Cell> all;
            for (int row = 0; row < getItemCount(); ++row)
                for (int column = 0; column < static_cast<int>(view_.leaves().size()); ++column)
                    all.push_back({row, view_.getVisibleLeafColumn(column)});
            const Cell last = all.back(); // which becomes the selected and the focused one, as in JavaFX
            store(std::move(all), last.row);
            focusCell(last.row, last.column);
        }

        /// @internal
        void rowsMoved(const IndexShift& shift)
        {
            if (!isCellSelectionEnabled() || cells_.empty())
            {
                this->itemsChanged(shift);
                return publish();
            }
            if (shift.everything() || getItemCount() == 0)
                return clearSelection();
            std::vector<Cell> kept;
            for (const auto& cell : cells_)
                if (const auto now = shift(cell.row))
                    kept.push_back({*now, cell.column});
            if (kept.empty())
                return clearAndSelect(std::clamp(shift.place(cells_.front().row) - 1, 0, getItemCount() - 1));
            const auto lead = shift(this->getSelectedIndex());
            store(std::move(kept), lead ? *lead : -1);
        }
        void columnsMoved()
        {
            // The focus leaves a column that is gone for the first one.
            if (const auto& focus = view_.getFocusModel())
                if (const auto cell = focus->getFocusedCell(); cell.getTableColumn() && view_.leafIndex(cell.getTableColumn().get()) < 0)
                    focus->focus(cell.getRow(), view_.leaves().empty() ? nullptr : view_.getVisibleLeafColumn(0));
            if (!isCellSelectionEnabled())
                return;
            auto kept = cells_;
            std::erase_if(kept, [this](const Cell& cell) { return view_.leafIndex(cell.column.get()) < 0; });
            store(std::move(kept), this->getSelectedIndex());
        }

    protected:
        [[nodiscard]] int getItemCount() const override { return view_.rowCount(); }
        [[nodiscard]] typename Types::Item getModelItem(int index) const override { return view_.rowItem(index); }
        [[nodiscard]] int getFocusedIndex() const override { return view_.getFocusModel() ? view_.getFocusModel()->getFocusedIndex() : -1; }
        [[nodiscard]] bool followsItems() const override { return true; }
        void focus(int index) override { focusCell(index, nullptr); }
        void selectionModeChanged() override
        {
            if (!isCellSelectionEnabled())
                return Base::selectionModeChanged();
            if (this->getSelectionMode() == Mode::SINGLE && cells_.size() > 1)
                store({cells_.back()}, cells_.back().row);
        }

    private:
        struct Cell
        {
            int row;
            ColumnPtr column;
            bool operator==(const Cell&) const = default;
        };
        void focusCell(int row, const ColumnPtr& column)
        {
            if (view_.getFocusModel())
                view_.getFocusModel()->focus(row, column);
        }
        void change(int row, const ColumnPtr& column, bool keep)
        {
            if (!isCellSelectionEnabled())
            {
                keep ? Base::select(row) : Base::clearAndSelect(row);
                if (column && row >= 0)
                    focusCell(row, column);
                return;
            }
            if (row < 0 || row >= getItemCount() || (column && view_.leafIndex(column.get()) < 0))
                return;
            auto cells = keep ? cells_ : std::vector<Cell>();
            ColumnPtr last = column;
            if (column)
                cells.push_back({row, column});
            else
                for (int i = 0; i < static_cast<int>(view_.leaves().size()); ++i)
                    cells.push_back({row, last = view_.getVisibleLeafColumn(i)});
            store(std::move(cells), row);
            focusCell(row, last);
        }
        void step(int rows, int columns)
        {
            const auto cell = view_.getFocusModel() ? view_.getFocusModel()->getFocusedCell() : Position();
            const int row = cell.getRow() + rows, column = std::max(0, cell.getColumn()) + columns;
            if (row < 0 || row >= getItemCount() || column < 0 || column >= static_cast<int>(view_.leaves().size()))
                return;
            change(row, view_.getVisibleLeafColumn(column), this->getSelectionMode() == Mode::MULTIPLE);
        }
        void store(std::vector<Cell> cells, int lead)
        {
            const auto key = [this](const Cell& cell) { return std::pair(cell.row, view_.leafIndex(cell.column.get())); };
            std::ranges::sort(cells, {}, key);
            const auto rest = std::ranges::unique(cells);
            cells.erase(rest.begin(), rest.end());
            cells_ = std::move(cells);
            std::vector<int> rows;
            for (const auto& cell : cells_)
                if (rows.empty() || rows.back() != cell.row)
                    rows.push_back(cell.row);
            if (rows.empty() || std::ranges::find(rows, lead) == rows.end())
                lead = rows.empty() ? -1 : rows.back();
            Base::store(std::move(rows), lead);
            publish();
        }
        void publish()
        {
            std::vector<Position> now;
            if (isCellSelectionEnabled())
                for (const auto& cell : cells_)
                    now.emplace_back(&view_, cell.row, cell.column);
            else
                for (const int row : Base::getSelectedIndices())
                    now.emplace_back(&view_, row, nullptr);
            if (now != positions_.asVector())
                positions_.setAll(std::move(now));
        }
        View& view_;
        css::OwnedProperty<bool> cellSelectionEnabled_;
        std::vector<Cell> cells_;
        collections::ObservableList<Position> positions_;
    };

    /// The typed base of TableView and TreeTableView.
    template <typename Types>
    class TableViewCore : public TableControl
    {
    public:
        using View = typename Types::View;
        using Item = typename Types::Item;
        using Position = typename Types::Position;
        using ColumnPtr = std::shared_ptr<typename Types::Column>;
        using SelectionModelPtr = std::shared_ptr<TableSelectionCore<Types>>;
        using FocusModelPtr = std::shared_ptr<TableFocusCore<Types>>;
        using RowFactory = util::Callback<View&, std::shared_ptr<typename Types::Row>>;
        using SortPolicy = util::Callback<View&, bool>;
        using ResizeFeatures = ColumnResizeFeatures;
        using ResizePolicy = ColumnResizePolicy;

        static inline const ResizePolicy UNCONSTRAINED_RESIZE_POLICY = ResizePolicy::Kind::UNCONSTRAINED;
        /// The columns always fill the width of the table. These differ in which columns change
        /// when the user changes the width of one.
        /// As in JavaFX 21, the same policy as CONSTRAINED_RESIZE_POLICY_FLEX_LAST_COLUMN (TableConstrainedLab).
        static inline const ResizePolicy CONSTRAINED_RESIZE_POLICY = ResizePolicy::Kind::FLEX_LAST;
        static inline const ResizePolicy CONSTRAINED_RESIZE_POLICY_ALL_COLUMNS = ResizePolicy::Kind::ALL;
        static inline const ResizePolicy CONSTRAINED_RESIZE_POLICY_LAST_COLUMN = ResizePolicy::Kind::LAST;
        static inline const ResizePolicy CONSTRAINED_RESIZE_POLICY_NEXT_COLUMN = ResizePolicy::Kind::NEXT;
        static inline const ResizePolicy CONSTRAINED_RESIZE_POLICY_SUBSEQUENT_COLUMNS = ResizePolicy::Kind::SUBSEQUENT;
        static inline const ResizePolicy CONSTRAINED_RESIZE_POLICY_FLEX_NEXT_COLUMN = ResizePolicy::Kind::FLEX_NEXT;
        static inline const ResizePolicy CONSTRAINED_RESIZE_POLICY_FLEX_LAST_COLUMN = ResizePolicy::Kind::FLEX_LAST;

        [[nodiscard]] collections::ObservableList<ColumnPtr>& getColumns() { return columns_; }
        /// Adds ROW_COUNT and COLUMN_COUNT (int; the columns that are shown) and MULTIPLE_SELECTION.
        [[nodiscard]] std::any queryAccessibleAttribute(scene::AccessibleAttribute attribute, const std::vector<std::any>& parameters = {}) override
        {
            if (attribute == scene::AccessibleAttribute::ROW_COUNT)
                return rowCount();
            if (attribute == scene::AccessibleAttribute::COLUMN_COUNT)
                return static_cast<int>(leaves().size());
            if (attribute == scene::AccessibleAttribute::MULTIPLE_SELECTION)
                return getSelectionModel() && getSelectionModel()->getSelectionMode() == scene::control::SelectionMode::MULTIPLE;
            return TableControl::queryAccessibleAttribute(attribute, parameters);
        }
        /// The columns the rows are sorted by, the most important one first.
        [[nodiscard]] collections::ObservableList<ColumnPtr>& getSortOrder() { return sortOrder_; }
    protected:
        /// Declared before the policy that calls it: the initializer of a static member sees only what stands above it.
        virtual bool sortRows() = 0;

    public:
        /// Sorts the items themselves; a list that cannot be changed is not sorted.
        static inline const SortPolicy DEFAULT_SORT_POLICY = [](View& view) { return static_cast<TableViewCore&>(view).sortRows(); };

        CNAUI_PROPERTY(SelectionModelPtr, SelectionModel, selectionModel)
        CNAUI_PROPERTY(FocusModelPtr, FocusModel, focusModel)
        CNAUI_PROPERTY(RowFactory, RowFactory, rowFactory)
        /// Sorts the rows by getComparator(); returns false if it could not.
        CNAUI_PROPERTY(SortPolicy, SortPolicy, sortPolicy)
        /// The order that the columns in getSortOrder() give, or nothing.
        CNAUI_READ_ONLY_PROPERTY(util::Comparator<Item>, Comparator, comparator)
        CNAUI_READ_ONLY_PROPERTY(Position, EditingCell, editingCell)
        [[nodiscard]] beans::property::Property<event::EventHandler<scene::control::SortEvent<View>>>& onSortProperty() { return this->eventHandlerProperty(scene::control::SortEvent<View>::sortEvent(), "onSort"); }
        [[nodiscard]] event::EventHandler<scene::control::SortEvent<View>> getOnSort() const { return this->getEventHandler(scene::control::SortEvent<View>::sortEvent()); }
        void setOnSort(event::EventHandler<scene::control::SortEvent<View>> handler) { onSortProperty().set(std::move(handler)); }

        [[nodiscard]] std::vector<ColumnPtr> getVisibleLeafColumns() const
        {
            std::vector<ColumnPtr> result;
            for (const auto& column : leaves())
                result.push_back(std::static_pointer_cast<typename Types::Column>(column));
            return result;
        }
        [[nodiscard]] ColumnPtr getVisibleLeafColumn(int index) const
        {
            return index >= 0 && index < static_cast<int>(leaves().size()) ? std::static_pointer_cast<typename Types::Column>(leaves()[static_cast<std::size_t>(index)]) : nullptr;
        }
        [[nodiscard]] int getVisibleLeafIndex(const ColumnPtr& column) const { return leafIndex(column.get()); }
        bool resizeColumn(const ColumnPtr& column, double delta) { return resizeBy(column, delta); }
        /// Sorts the rows again, for example after items have changed.
        void sort()
        {
            std::vector<ColumnPtr> columns;
            for (const auto& column : sortOrder_)
                if (column->isSortable())
                    columns.push_back(column);
            comparator_.store(columns.empty() ? util::Comparator<Item>() : util::Comparator<Item>([columns](const Item& a, const Item& b) {
                for (const auto& column : columns)
                    if (const int order = column->compareRows(a, b); order != 0)
                        return column->getSortType() == TableSortType::ASCENDING ? order : -order;
                return 0;
            }));
            scene::control::SortEvent<View> event(&view());
            this->fireEvent(event);
            // No sort policy sorts nothing; a policy that cannot sort brings the sort order back to the one of the last sort, as
            // in JavaFX 21 (tools/javafx-probes/TableSortLab). A consumed event keeps the new order (SortConsumeLab).
            if (!event.isConsumed() && getSortPolicy())
            {
                if (getSortPolicy()(view()))
                    sorted_.assign(sortOrder_.begin(), sortOrder_.end());
                else if (!restoring_ && !std::ranges::equal(sorted_, sortOrder_))
                {
                    restoring_ = true;
                    sortOrder_.setAll(sorted_);
                    restoring_ = false;
                }
            }
            updateRows();
        }
        /// Starts editing a cell; ends editing if there is no such row.
        void edit(int row, const ColumnPtr& column)
        {
            if (!isEditable())
                return;
            this->ensureSkin();
            auto* skin = tableSkin();
            const Position old = getEditingCell();
            if (skin == nullptr || (row == old.getRow() && column == old.getTableColumn()))
                return;
            if (old.getRow() >= 0)
            {
                if (const auto cell = skin->cellAt(old.getRow(), old.getTableColumn().get()))
                    cell->cancelEdit();
                storeEditing({});
            }
            if (row < 0 || row >= rowCount() || !column || !column->isEditable() || leafIndex(column.get()) < 0)
                return;
            if (const auto cell = skin->cellAt(row, column.get()))
                return cell->startEdit();
            storeEditing(Position(&view(), row, column)); // the cell begins when it comes into view
            skin->flow().scrollTo(row);
        }

        /// @internal
        /// @{
        [[nodiscard]] virtual Item rowItem(int row) const = 0;
        void storeEditing(const Position& position) { editingCell_.store(position); }
        [[nodiscard]] bool isEditingAt(int row, const Column* column) const { return getEditingCell().getRow() == row && getEditingCell().getTableColumn().get() == column; }
        [[nodiscard]] bool isEditingCell() const override { return getEditingCell().getRow() >= 0; }
        void selectionKindChanged()
        {
            showSelectionKind();
            updateRows();
        }
        [[nodiscard]] std::vector<TableColumnPtr> rootColumns() const override { return {columns_.begin(), columns_.end()}; }
        void moveRootColumn(int from, int to) override { Types::Column::moveItem(columns_, from, to); }
        [[nodiscard]] std::vector<TableColumnPtr> sortColumns() const override { return {sortOrder_.begin(), sortOrder_.end()}; }
        void setSortColumns(const std::vector<TableColumnPtr>& columns) override
        {
            std::vector<ColumnPtr> typed;
            for (const auto& column : columns)
                typed.push_back(std::static_pointer_cast<typename Types::Column>(column));
            sortOrder_.setAll(std::move(typed));
        }
        void sortChanged() override
        {
            if (!sortOrder_.isEmpty())
                sort();
        }
        [[nodiscard]] CellPtr makeRow() override
        {
            std::shared_ptr<typename Types::Row> row;
            if (getRowFactory())
                row = getRowFactory()(view());
            if (!row)
                row = std::make_shared<typename Types::Row>();
            row->updateOwner(&view());
            return row;
        }
        [[nodiscard]] bool cellSelection() const override { return getSelectionModel() && getSelectionModel()->isCellSelectionEnabled(); }
        [[nodiscard]] TableColumnPtr currentColumn() const override { return current(); }
        void setCurrentColumn(const TableColumnPtr& column, bool range) override
        {
            current_ = column;
            if (!range)
                anchor_ = column;
        }
        [[nodiscard]] std::unique_ptr<RowOperations> rowOperations() override { return std::make_unique<Rows>(*this); }
        /// @}

    protected:
        TableViewCore()
            : selectionModel_(this, "selectionModel", nullptr, [this] { watchModels(); }), focusModel_(this, "focusModel", nullptr, [this] { watchModels(); }),
              rowFactory_(this, "rowFactory", nullptr, [this] { this->refresh(); }), sortPolicy_(this, "sortPolicy", DEFAULT_SORT_POLICY), comparator_(this, "comparator", nullptr), editingCell_(this, "editingCell", Position())
        {
        }
        /// To be called by the constructor of the final class.
        void initialize()
        {
            setFocusModel(std::make_shared<TableFocusCore<Types>>(view()));
            setSelectionModel(std::make_shared<TableSelectionCore<Types>>(view()));
            columns_.subscribe([this] { columnsChanged(); });
            sortOrder_.subscribe([this] { sort(); });
        }
        [[nodiscard]] View& view() { return static_cast<View&>(*this); }
        /// Takes selection and focus along and shows the new rows.
        void rowsMoved(const IndexShift& shift)
        {
            if (isEditingCell())
                edit(-1, nullptr);
            if (getFocusModel())
                getFocusModel()->itemsChanged(shift);
            if (getSelectionModel())
                getSelectionModel()->rowsMoved(shift);
            rowsChanged();
        }
        void leavesChanged() override
        {
            if (getSelectionModel())
                getSelectionModel()->columnsMoved();
            if (leafIndex(current_.get()) < 0)
                current_ = anchor_ = nullptr;
        }

    private:
        [[nodiscard]] ColumnPtr current() const
        {
            if (getFocusModel() && getFocusModel()->getFocusedCell().getTableColumn() && !current_)
                return getFocusModel()->getFocusedCell().getTableColumn();
            return std::static_pointer_cast<typename Types::Column>(current_);
        }
        void watchModels()
        {
            selection_ = {};
            focus_ = {};
            cell_ = {};
            if (const auto& model = getSelectionModel())
                selection_ = model->getSelectedCells().subscribe([this] { updateRows(); });
            if (const auto& model = getFocusModel())
                focus_ = model->focusedCellProperty().subscribe([this, raw = model.get()] {
                    if (const auto& column = raw->getFocusedCell().getTableColumn())
                        current_ = column;
                    updateRows();
                });
            showSelectionKind();
            updateRows();
        }

        /// Keyboard and mouse: with cells, always those in the current column.
        class Rows final : public ModelRows<TableSelectionCore<Types>, TableFocusCore<Types>>
        {
            using Base = ModelRows<TableSelectionCore<Types>, TableFocusCore<Types>>;

        public:
            explicit Rows(TableViewCore& view) : view_(view) {}
            [[nodiscard]] int count() const override { return view_.rowCount(); }
            bool edit(int index) override
            {
                const auto column = view_.current();
                if (!view_.isEditable() || !column)
                    return false;
                view_.edit(index, column);
                return true;
            }
            void focus(int index) override
            {
                if (focusModel())
                    focusModel()->focus(index, column());
            }
            [[nodiscard]] bool isSelected(int index) const override { return view_.cellSelection() ? selection()->isSelected(index, column()) : Base::isSelected(index); }
            void clearAndSelect(int index) override
            {
                view_.anchor_ = column(); // a range begins here
                if (selection())
                    selection()->clearAndSelect(index, column());
            }
            void select(int index) override
            {
                if (selection())
                    selection()->select(index, column());
            }
            void deselect(int index) override
            {
                if (selection())
                    selection()->clearSelection(index, column());
            }
            void selectOnly(const std::vector<int>& indices) override
            {
                if (!view_.cellSelection())
                    return Base::selectOnly(indices);
                const auto anchor = view_.leafIndex(view_.anchor_.get()) >= 0 ? view_.getVisibleLeafColumn(view_.leafIndex(view_.anchor_.get())) : column();
                selection()->clearSelection();
                selection()->selectRange(indices.front(), anchor, indices.back(), column());
            }

        protected:
            [[nodiscard]] TableSelectionCore<Types>* selection() const override { return view_.getSelectionModel().get(); }
            [[nodiscard]] TableFocusCore<Types>* focusModel() const override { return view_.getFocusModel().get(); }

        private:
            [[nodiscard]] ColumnPtr column() const
            {
                if (const auto column = view_.current(); column || !view_.cellSelection())
                    return column;
                return view_.getVisibleLeafColumn(0);
            }
            TableViewCore& view_;
        };

        collections::ObservableList<ColumnPtr> columns_, sortOrder_;
        std::vector<ColumnPtr> sorted_; ///< the sort order of the last sort that the sort policy did
        bool restoring_ = false;
        css::OwnedProperty<SelectionModelPtr> selectionModel_;
        css::OwnedProperty<FocusModelPtr> focusModel_;
        css::OwnedProperty<RowFactory> rowFactory_;
        css::OwnedProperty<SortPolicy> sortPolicy_;
        css::StoredProperty<util::Comparator<Item>> comparator_;
        css::StoredProperty<Position> editingCell_;
        TableColumnPtr current_, anchor_;
        util::ScopedSubscription selection_, focus_, cell_;
    };
}
