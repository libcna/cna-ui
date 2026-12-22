// SPDX-License-Identifier: MIT
#pragma once

#include <any>
#include <map>

#include "CNAUI/collections/ObservableList.hpp"
#include "CNAUI/css/StyleableProperty.hpp"
#include "CNAUI/detail/PropertyMacros.hpp"
#include "CNAUI/event/EventTarget.hpp"
#include "CNAUI/scene/Node.hpp"

namespace cnaui::detail
{
    class TableControl;
    enum class TableSortType { ASCENDING, DESCENDING };
}

namespace cnaui::scene::control
{
    class CellBase;
    class ContextMenu;

    /// The part of a column that depends neither on its items nor on its values. In JavaFX the
    /// class has type parameters.
    class TableColumnBase : public event::EventTarget, public std::enable_shared_from_this<TableColumnBase>
    {
    public:
        ~TableColumnBase() override = default;
        TableColumnBase(const TableColumnBase&) = delete;
        TableColumnBase& operator=(const TableColumnBase&) = delete;
        CNAUI_PROPERTY(std::string, Text, text)
        CNAUI_PROPERTY(NodePtr, Graphic, graphic)
        /// Shown in the header instead of the arrow while the table is sorted by this column.
        CNAUI_PROPERTY(NodePtr, SortNode, sortNode)
        CNAUI_PROPERTY(std::string, Id, id)
        CNAUI_PROPERTY(std::string, Style, style)
        CNAUI_PROPERTY(std::shared_ptr<ContextMenu>, ContextMenu, contextMenu)
        CNAUI_BOOL_PROPERTY(Visible, visible)
        /// Whether the user may change the width, the place or the order of the rows.
        CNAUI_BOOL_PROPERTY(Resizable, resizable)
        CNAUI_BOOL_PROPERTY(Reorderable, reorderable)
        CNAUI_BOOL_PROPERTY(Sortable, sortable)
        CNAUI_BOOL_PROPERTY(Editable, editable)
        CNAUI_PROPERTY(double, MinWidth, minWidth)
        /// A column whose preferred width was never set gets the width of its content when the
        /// table is shown first.
        CNAUI_PROPERTY(double, PrefWidth, prefWidth)
        CNAUI_PROPERTY(double, MaxWidth, maxWidth)
        CNAUI_READ_ONLY_PROPERTY(double, Width, width)
        CNAUI_PROPERTY(std::any, UserData, userData)
        /// Data of the application or of extensions.
        [[nodiscard]] std::map<std::string, std::any>& getProperties() { return properties_; }
        [[nodiscard]] bool hasProperties() const { return !properties_.empty(); }
        /// The group of columns that this one belongs to, or nullptr.
        [[nodiscard]] TableColumnBase* getParentColumn() const { return parent_; }
        [[nodiscard]] beans::property::ReadOnlyProperty<TableColumnBase*>& parentColumnProperty() { return parentColumn_; }
        /// Style classes for the header and the cells.
        [[nodiscard]] collections::ObservableList<std::string>& getStyleClass() { return styleClass_; }
        void buildEventDispatchChain(event::EventDispatchChain& chain) override { chain.append(*this, *this, weak_from_this().lock()); }

        /// @internal
        /// @{
        [[nodiscard]] virtual std::vector<std::shared_ptr<TableColumnBase>> children() const = 0;
        virtual void moveChild(int from, int to) = 0;
        [[nodiscard]] virtual std::shared_ptr<CellBase> makeCell(detail::TableControl& table, CellBase& row) = 0;
        [[nodiscard]] detail::TableSortType sortDirection() const { return sortType_.get(); }
        void setSortDirection(detail::TableSortType type) { sortType_.set(type); }
        void attach(detail::TableControl* table, TableColumnBase* parent);
        [[nodiscard]] detail::TableControl* table() const { return table_; }
        [[nodiscard]] TableColumnBase* parent() const { return parent_; }
        void storeWidth(double width);
        [[nodiscard]] double limitWidth(double width) const;
        /// Whether the width still has to be found from the content.
        [[nodiscard]] bool wantsFit() const { return !fitted_ && getPrefWidth() == DEFAULT_WIDTH; }
        void setFitted() { fitted_ = true; }
        static constexpr double DEFAULT_WIDTH = 80;
        /// @}

    protected:
        explicit TableColumnBase(std::string text);
        /// The column has come into a table or has left it.
        virtual void attached() {}
        void structureChanged();
        void sortingChanged();
        css::OwnedProperty<detail::TableSortType> sortType_;

    private:
        css::OwnedProperty<std::string> text_;
        css::OwnedProperty<NodePtr> graphic_, sortNode_;
        css::OwnedProperty<std::string> id_, style_;
        css::OwnedProperty<std::shared_ptr<ContextMenu>> contextMenu_;
        css::OwnedProperty<bool> visible_, resizable_, reorderable_, sortable_, editable_;
        css::OwnedProperty<double> minWidth_, prefWidth_, maxWidth_;
        css::StoredProperty<double> width_;
        css::StoredProperty<TableColumnBase*> parentColumn_;
        collections::ObservableList<std::string> styleClass_;
        css::OwnedProperty<std::any> userData_{this, "userData", std::any()};
        std::map<std::string, std::any> properties_;
        detail::TableControl* table_ = nullptr;
        TableColumnBase* parent_ = nullptr;
        bool fitted_ = false;
    };
}
