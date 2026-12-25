// SPDX-License-Identifier: MIT
// What tables and tree tables have in common and what does not depend on the type of the items.
#pragma once

#include "CNAUI/scene/control/ScrollToEvent.hpp"
#include "CNAUI/detail/RowBehavior.hpp"
#include "CNAUI/scene/control/Skin.hpp"
#include "CNAUI/scene/control/TableColumnBase.hpp"
#include "CNAUI/scene/control/skin/LabeledSkin.hpp"
#include "CNAUI/scene/layout/StackPane.hpp"

namespace cnaui::detail
{
    class TableControl;
    class TableHeader;
    class TableSkin;
    using TableColumnPtr = std::shared_ptr<scene::control::TableColumnBase>;

    /// The wish to change the width of a column, or of all columns if there is none.
    class ColumnResizeFeatures
    {
    public:
        ColumnResizeFeatures(TableControl& table, TableColumnPtr column, double delta) : table_(&table), column_(std::move(column)), delta_(delta) {}
        [[nodiscard]] TableControl* getTable() const { return table_; }
        [[nodiscard]] TableControl* getTableControl() const { return table_; }
        [[nodiscard]] const TableColumnPtr& getColumn() const { return column_; }
        [[nodiscard]] double getDelta() const { return delta_; }
        /// The width that the columns can fill.
        [[nodiscard]] double getContentWidth() const;
        void setColumnWidth(scene::control::TableColumnBase& column, double width) const { column.storeWidth(column.limitWidth(width)); }

    private:
        TableControl* table_;
        TableColumnPtr column_;
        double delta_;
    };

    /// Decides about the widths of all columns when one of them or the table gets another width.
    class ColumnResizePolicy
    {
    public:
        enum class Kind { UNCONSTRAINED, ALL, LAST, NEXT, SUBSEQUENT, FLEX_NEXT, FLEX_LAST, CUSTOM };
        ColumnResizePolicy(Kind kind) : kind_(kind) {} // NOLINT(google-explicit-constructor)
        template <typename F>
            requires std::is_invocable_r_v<bool, F&, const ColumnResizeFeatures&>
        ColumnResizePolicy(F f) : kind_(Kind::CUSTOM), custom_(std::make_shared<std::function<bool(const ColumnResizeFeatures&)>>(std::move(f))) // NOLINT(google-explicit-constructor)
        {
        }
        /// Returns whether a width has changed.
        bool call(const ColumnResizeFeatures& features) const;
        [[nodiscard]] bool isConstrained() const { return kind_ != Kind::UNCONSTRAINED; }
        friend bool operator==(const ColumnResizePolicy&, const ColumnResizePolicy&) = default;

    private:
        Kind kind_;
        std::shared_ptr<std::function<bool(const ColumnResizeFeatures&)>> custom_;
    };

    /// Base class of TableView and TreeTableView.
    class TableControl : public scene::control::Control
    {
    public:
        using Column = scene::control::TableColumnBase;
        using CellPtr = std::shared_ptr<scene::control::CellBase>;
        ~TableControl() override;
        CNAUI_PROPERTY(ColumnResizePolicy, ColumnResizePolicy, columnResizePolicy)
        /// Shown while there are no rows or no columns.
        CNAUI_PROPERTY(scene::NodePtr, Placeholder, placeholder)
        /// A button at the end of the header with a menu to show and hide columns.
        CNAUI_BOOL_PROPERTY(TableMenuButtonVisible, tableMenuButtonVisible)
        CNAUI_PROPERTY(double, FixedCellSize, fixedCellSize)
        CNAUI_BOOL_PROPERTY(Editable, editable)
        /// Shows the rows again after something in them has changed that is not observable.
        void refresh();
        /// Scrolls until the row is the first one.
        void scrollTo(int row);
        void scrollToColumn(const TableColumnPtr& column);
        void scrollToColumnIndex(int index);
        CNAUI_SCROLL_TO_EVENT(ScrollTo, int, scrollToTopIndex)
        CNAUI_SCROLL_TO_EVENT(ScrollToColumn, TableColumnPtr, scrollToColumn)

        /// @internal For the skin.
        /// @{
        [[nodiscard]] virtual std::vector<TableColumnPtr> rootColumns() const = 0;
        virtual void moveRootColumn(int from, int to) = 0;
        [[nodiscard]] const std::vector<TableColumnPtr>& leaves() const { return leaves_; }
        [[nodiscard]] int leafIndex(const Column* column) const;
        void columnsChanged();
        void widthsChanged();
        [[nodiscard]] double contentWidth() const { return contentWidth_; }
        void setContentWidth(double width) { contentWidth_ = width; }
        bool resizeBy(const TableColumnPtr& column, double delta) { return getColumnResizePolicy().call({*this, column, delta}); }

        [[nodiscard]] virtual std::vector<TableColumnPtr> sortColumns() const = 0;
        virtual void setSortColumns(const std::vector<TableColumnPtr>& columns) = 0;
        virtual void sortChanged() = 0;

        [[nodiscard]] virtual int rowCount() const = 0;
        [[nodiscard]] virtual CellPtr makeRow() = 0;
        [[nodiscard]] virtual std::unique_ptr<RowOperations> rowOperations() = 0;
        [[nodiscard]] virtual bool cellSelection() const = 0;
        [[nodiscard]] virtual TableColumnPtr currentColumn() const = 0;
        /// The column that keyboard and mouse mean from now on. @p range keeps the start of a range.
        virtual void setCurrentColumn(const TableColumnPtr& column, bool range) = 0;
        [[nodiscard]] virtual bool isEditingCell() const = 0;

        /// Where a row of a tree is.
        struct Branch
        {
            int level = 0;
            bool leaf = true, expanded = false;
        };
        /// The column with the arrows of a tree, if this is one.
        [[nodiscard]] virtual const Column* branchColumn() const { return nullptr; }
        [[nodiscard]] virtual Branch branch(int) const { return {}; }
        virtual void toggleBranch(int) {}
        /// What a row shows instead of the arrow, if anything.
        [[nodiscard]] virtual scene::NodePtr disclosureNode(const scene::control::CellBase&) const { return nullptr; }
        /// Handles the left and right key when rows are selected.
        virtual bool branchKey(const scene::input::KeyEvent&, RowBehavior&) { return false; }
        /// @}

    protected:
        TableControl();
        [[nodiscard]] scene::control::SkinPtr createDefaultSkin() override;
        [[nodiscard]] TableSkin* tableSkin() const;
        /// The rows are not the same as before.
        void rowsChanged();
        /// Selection, focus or editing has changed.
        void updateRows();
        /// Called after the visible columns have changed.
        virtual void leavesChanged() {}
        void showSelectionKind();

    private:
        css::OwnedProperty<ColumnResizePolicy> columnResizePolicy_;
        css::OwnedProperty<scene::NodePtr> placeholder_;
        css::OwnedProperty<bool> tableMenuButtonVisible_;
        css::StyleableProperty<double> fixedCellSize_;
        css::OwnedProperty<bool> editable_;
        std::vector<TableColumnPtr> leaves_, known_;
        double contentWidth_ = 0;
        bool collecting_ = false;
    };

    /// Shows header, rows and scroll bars.
    class TableSkin final : public scene::control::SkinBase<TableControl>
    {
    public:
        explicit TableSkin(TableControl& table);
        ~TableSkin() override;
        [[nodiscard]] scene::control::skin::VirtualFlow& flow() const { return *flow_; }
        [[nodiscard]] TableHeader& header() const { return *header_; }
        void rowsChanged();
        void updateRows();
        void columnsChanged();
        void widthsChanged();
        void scrollToColumn(int leaf);
        /// The visible cell at this place, or nothing.
        [[nodiscard]] TableControl::CellPtr cellAt(int row, const scene::control::TableColumnBase* column) const;
        /// Gives the columns the width of their header and their first cells. At the first layout (@p first) of a table
        /// whose columns fill it, the others keep their widths: the space left is shared afterwards.
        void fit(const std::vector<TableColumnPtr>& columns, bool first = false);
        /// Shows where a column would go or end, in coordinates of the header.
        void showDrag(std::optional<double> line, double from = 0, double to = 0);

        [[nodiscard]] double computePrefWidth(double height, double top, double right, double bottom, double left) const override;
        [[nodiscard]] double computePrefHeight(double width, double top, double right, double bottom, double left) const override;
        [[nodiscard]] double computeMinWidth(double height, double top, double right, double bottom, double left) const override;
        [[nodiscard]] double computeMinHeight(double width, double top, double right, double bottom, double left) const override;
        void layoutChildren(double x, double y, double w, double h) override;

    private:
        void updatePlaceholder();
        void keyPressed(scene::input::KeyEvent& event);
        std::shared_ptr<TableHeader> header_;
        std::shared_ptr<scene::control::skin::VirtualFlow> flow_;
        std::shared_ptr<scene::layout::StackPane> empty_;
        std::shared_ptr<scene::layout::Region> probe_, line_, overlay_;
        std::unique_ptr<RowBehavior> behavior_;
        /// The width of the content and the sum of the widths of the columns when the space left beside fitted columns was
        /// last shared: while both stay, the widths stay as they are.
        double sharedWidth_ = -1, sharedSum_ = -1;
    };

    /// Puts the cells of the visible columns into a row.
    class TableRowSkin final : public scene::control::SkinBase<scene::control::CellBase>
    {
    public:
        TableRowSkin(scene::control::CellBase& row, TableControl* table);
        /// Makes the cells for the columns of a table.
        void setTable(TableControl* table);
        /// Gives the cells the index of the row.
        void update();
        [[nodiscard]] TableControl::CellPtr cell(int leaf) const { return leaf >= 0 && leaf < static_cast<int>(cells_.size()) ? cells_[static_cast<std::size_t>(leaf)] : nullptr; }
        [[nodiscard]] double computePrefWidth(double height, double top, double right, double bottom, double left) const override;
        [[nodiscard]] double computePrefHeight(double width, double top, double right, double bottom, double left) const override;
        [[nodiscard]] double computeMinHeight(double width, double top, double right, double bottom, double left) const override { return computePrefHeight(width, top, right, bottom, left); }
        void layoutChildren(double x, double y, double w, double h) override;
        css::StyleableProperty<double> indent; ///< of the levels in a tree table

    private:
        TableControl* table_ = nullptr;
        std::vector<TableControl::CellPtr> cells_;
    };

    /// A cell of a table; in a tree column it begins with an arrow.
    class TableCellSkin final : public scene::control::skin::LabeledSkin
    {
    public:
        explicit TableCellSkin(scene::control::CellBase& cell);
        /// @param indent how much further right each level begins
        void setBranch(TableControl* table, const TableControl::Branch* branch, const scene::NodePtr& own, double indent);
        [[nodiscard]] double computeMinWidth(double h, double t, double r, double b, double l) const override { return LabeledSkin::computeMinWidth(h, t, r, b, l) + before(); }
        [[nodiscard]] double computePrefWidth(double h, double t, double r, double b, double l) const override { return LabeledSkin::computePrefWidth(h, t, r, b, l) + before(); }
        void layoutChildren(double x, double y, double w, double h) override;

    private:
        [[nodiscard]] double before() const;
        TableControl* table_ = nullptr;
        scene::NodePtr arrow_, own_;
        int level_ = 0;
        double indent_ = 0;
    };

    /// The arrow of a branch, used by trees and tree tables.
    [[nodiscard]] scene::NodePtr makeDisclosureNode();
}
