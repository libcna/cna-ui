// SPDX-License-Identifier: MIT
#include "CNAUI/detail/ListModels.hpp"
#include "CNAUI/detail/Orientation.hpp"
#include "CNAUI/detail/SkinWithParts.hpp"
#include "CNAUI/detail/TableControl.hpp"
#include "CNAUI/detail/text/TextLayout.hpp"

#include <algorithm>
#include <cmath>
#include <functional>

#include "CNAUI/scene/control/CheckMenuItem.hpp"
#include "CNAUI/scene/control/ContextMenu.hpp"
#include "CNAUI/scene/control/Label.hpp"
#include "CNAUI/stage/Window.hpp"

namespace cnaui::scene::control
{
    using detail::TableSortType;

    // ---- TableColumnBase ----------------------------------------------------------------------

    TableColumnBase::TableColumnBase(std::string text)
        : sortType_(this, "sortType", TableSortType::ASCENDING, [this] { sortingChanged(); }), text_(this, "text", std::move(text)), graphic_(this, "graphic", nullptr), sortNode_(this, "sortNode", nullptr), id_(this, "id", ""),
          style_(this, "style", ""), contextMenu_(this, "contextMenu", nullptr), visible_(this, "visible", true, [this] { structureChanged(); }), resizable_(this, "resizable", true),
          reorderable_(this, "reorderable", true), sortable_(this, "sortable", true, [this] { sortingChanged(); }) /* sorts again, as JavaFX 21 does (TableSortLab) */, editable_(this, "editable", true), minWidth_(this, "minWidth", 10,
                    [this] {
                        if (getMinWidth() < 0) // not below 0, as in JavaFX
                            return setMinWidth(0);
                        storeWidth(limitWidth(getWidth()));
                    }),
          prefWidth_(this, "prefWidth", DEFAULT_WIDTH, [this] { storeWidth(limitWidth(getPrefWidth())); }), maxWidth_(this, "maxWidth", 5000, [this] { storeWidth(limitWidth(getWidth())); }),
          width_(this, "width", DEFAULT_WIDTH), parentColumn_(this, "parentColumn", nullptr)
    {
        styleClass_.add("table-column");
    }
    void TableColumnBase::attach(detail::TableControl* table, TableColumnBase* parent)
    {
        table_ = table;
        parent_ = parent;
        parentColumn_.store(parent);
        attached();
    }
    void TableColumnBase::storeWidth(double width)
    {
        if (std::abs(width - getWidth()) < 1e-9)
            return;
        width_.store(width);
        if (table_ != nullptr)
            table_->widthsChanged();
    }
    double TableColumnBase::limitWidth(double width) const { return std::max(getMinWidth(), std::min(width, getMaxWidth())); }
    void TableColumnBase::structureChanged()
    {
        if (table_ != nullptr)
            table_->columnsChanged();
    }
    void TableColumnBase::sortingChanged()
    {
        if (table_ != nullptr)
            table_->sortChanged();
    }
}

namespace cnaui::detail
{
    using namespace scene::control;
    using scene::NodePtr;
    using scene::input::KeyCode;
    using scene::input::KeyEvent;
    using scene::input::MouseButton;
    using scene::input::MouseEvent;
    using scene::layout::Region;
    using scene::layout::StackPane;

    namespace
    {
        css::PseudoClass pseudo(const char* name) { return css::PseudoClass::getPseudoClass(name); }

        template <typename R = Region>
        std::shared_ptr<R> part(const char* styleClass)
        {
            auto result = std::make_shared<R>();
            result->getStyleClass().setAll(styleClass);
            return result;
        }

        /// Shares @p delta equally among the columns as far as their limits allow. Returns the rest.
        double share(const std::vector<TableColumnPtr>& columns, double delta)
        {
            for (int pass = 0; pass < 50 && std::abs(delta) > 1e-6; ++pass)
            {
                std::vector<TableColumnPtr> open;
                for (const auto& column : columns)
                    if (column->isResizable() && std::abs(column->limitWidth(column->getWidth() + delta) - column->getWidth()) > 1e-9)
                        open.push_back(column);
                if (open.empty())
                    break;
                const double each = delta / static_cast<double>(open.size());
                for (const auto& column : open)
                {
                    const double old = column->getWidth();
                    column->storeWidth(column->limitWidth(old + each));
                    delta -= column->getWidth() - old;
                }
            }
            return delta;
        }

        double total(const std::vector<TableColumnPtr>& columns)
        {
            double sum = 0;
            for (const auto& column : columns)
                sum += column->getWidth();
            return sum;
        }
        /// Left edges of the columns, and the right edge of the last one, on whole pixels. As in JavaFX 21 (TwoColumnLab):
        /// each column takes its width rounded up, and the next one starts there.
        std::vector<double> edges(const TableControl& table)
        {
            std::vector<double> result{0};
            double at = 0;
            for (const auto& column : table.leaves())
                result.push_back(at += std::ceil(column->getWidth() - 1e-6));
            return result;
        }
    }

    // ---- Widths -------------------------------------------------------------------------------

    double ColumnResizeFeatures::getContentWidth() const { return table_->contentWidth(); }

    bool ColumnResizePolicy::call(const ColumnResizeFeatures& features) const
    {
        if (kind_ == Kind::CUSTOM)
            return (*custom_)(features);
        const auto& all = features.getTable()->leaves();
        const auto& column = features.getColumn();
        if (kind_ == Kind::UNCONSTRAINED)
        {
            if (!column || !column->isResizable())
                return false;
            const double old = column->getWidth();
            column->storeWidth(column->limitWidth(old + features.getDelta()));
            return column->getWidth() != old;
        }
        if (!column) // the table has another width
        {
            const double delta = features.getContentWidth() - total(all);
            return std::abs(delta) > 1e-6 && std::abs(share(all, delta) - delta) > 1e-6;
        }
        const auto at = std::ranges::find(all, column);
        if (at == all.end() || !column->isResizable())
            return false;
        // Who gives or takes the width, one group after the other.
        std::vector<std::vector<TableColumnPtr>> groups;
        const std::vector<TableColumnPtr> after(at + 1, all.end());
        switch (kind_)
        {
        case Kind::ALL:
            groups.push_back(all);
            std::erase(groups.back(), column);
            break;
        case Kind::LAST:
            if (!after.empty())
                groups.push_back({after.back()});
            break;
        case Kind::NEXT:
            if (!after.empty())
                groups.push_back({after.front()});
            break;
        case Kind::SUBSEQUENT: groups.push_back(after); break;
        case Kind::FLEX_NEXT:
            for (const auto& each : after)
                groups.push_back({each});
            break;
        default:
            for (auto it = after.rbegin(); it != after.rend(); ++it)
                groups.push_back({*it});
        }
        const double old = column->getWidth(), wanted = column->limitWidth(old + features.getDelta()) - old;
        double rest = -wanted;
        for (const auto& group : groups)
            rest = share(group, rest);
        column->storeWidth(old + wanted + rest);
        return std::abs(wanted + rest) > 1e-6;
    }

    // ---- TableControl -------------------------------------------------------------------------

    TableControl::TableControl()
        : columnResizePolicy_(this, "columnResizePolicy", ColumnResizePolicy(ColumnResizePolicy::Kind::UNCONSTRAINED),
                              [this] {
                                  pseudoClassStateChanged(pseudo("constrained-resize"), getColumnResizePolicy().isConstrained());
                                  pseudoClassStateChanged(pseudo("unconstrained-resize"), !getColumnResizePolicy().isConstrained());
                                  requestLayout();
                              }),
          placeholder_(this, "placeholder", nullptr), tableMenuButtonVisible_(this, "tableMenuButtonVisible", false),
          fixedCellSize_(this, this, "fixedCellSize", "-fx-fixed-cell-size", Region::USE_COMPUTED_SIZE), editable_(this, "editable", false)
    {
        css::setInitial(focusTraversableProperty(), true);
        pseudoClassStateChanged(pseudo("unconstrained-resize"), true);
    }
    TableControl::~TableControl()
    {
        for (const auto& column : known_)
            column->attach(nullptr, nullptr);
    }
    SkinPtr TableControl::createDefaultSkin() { return std::make_shared<TableSkin>(*this); }
    TableSkin* TableControl::tableSkin() const { return skinAs<TableSkin>(getSkin()); }

    int TableControl::leafIndex(const Column* column) const
    {
        const auto found = std::ranges::find_if(leaves_, [column](const auto& each) { return each.get() == column; });
        return found == leaves_.end() ? -1 : static_cast<int>(found - leaves_.begin());
    }

    void TableControl::columnsChanged()
    {
        if (collecting_)
            return;
        collecting_ = true;
        const auto old = std::move(known_);
        known_.clear();
        leaves_.clear();
        const std::function<void(const std::vector<TableColumnPtr>&, Column*, bool)> collect = [&](const auto& columns, Column* parent, bool visible) {
            for (const auto& column : columns)
            {
                column->attach(this, parent);
                known_.push_back(column);
                const bool shown = visible && column->isVisible();
                const auto children = column->children();
                if (!children.empty())
                    collect(children, column.get(), shown);
                else if (shown)
                    leaves_.push_back(column);
            }
        };
        collect(rootColumns(), nullptr, true);
        for (const auto& column : old)
            if (std::ranges::find(known_, column) == known_.end())
                column->attach(nullptr, nullptr);
        // Nothing can be sorted by a column that is gone.
        auto sorted = sortColumns();
        if (std::erase_if(sorted, [this](const auto& column) { return std::ranges::find(known_, column) == known_.end(); }) > 0)
            setSortColumns(sorted);
        collecting_ = false;
        leavesChanged();
        if (auto* skin = tableSkin())
            skin->columnsChanged();
        requestLayout();
    }
    void TableControl::widthsChanged()
    {
        if (auto* skin = tableSkin())
            skin->widthsChanged();
    }
    void TableControl::rowsChanged()
    {
        if (auto* skin = tableSkin())
            skin->rowsChanged();
    }
    void TableControl::updateRows()
    {
        if (auto* skin = tableSkin())
            skin->updateRows();
    }
    void TableControl::showSelectionKind()
    {
        pseudoClassStateChanged(pseudo("cell-selection"), cellSelection());
        pseudoClassStateChanged(pseudo("row-selection"), !cellSelection());
    }
    void TableControl::refresh()
    {
        if (auto* skin = tableSkin())
            skin->flow().recreateCells();
    }
    void TableControl::scrollTo(int row)
    {
        using Event = scene::control::ScrollToEvent<int>;
        fireEvent(Event(Event::scrollToTopIndex(), row));
        ensureSkin();
        if (auto* skin = tableSkin())
            skin->flow().scrollToTop(std::max(0, row));
    }
    void TableControl::scrollToColumnIndex(int index)
    {
        const auto& columns = leaves();
        if (index >= 0 && index < static_cast<int>(columns.size()))
            scrollToColumn(columns[static_cast<std::size_t>(index)]);
    }
    void TableControl::scrollToColumn(const TableColumnPtr& column)
    {
        using Event = scene::control::ScrollToEvent<TableColumnPtr>;
        fireEvent(Event(Event::scrollToColumn(), column));
        const int index = leafIndex(column.get());
        ensureSkin();
        if (auto* skin = tableSkin(); skin != nullptr && index >= 0)
            skin->scrollToColumn(index);
    }

    // ---- Header -------------------------------------------------------------------------------

    /// The header of one column, or of a group of columns.
    class ColumnHeader final : public Region
    {
    public:
        ColumnHeader(TableColumnPtr column, bool leaf)
            : size(this, this, "size", "-fx-size", 20.0, [this] { requestLayout(); }), column_(std::move(column)), leaf_(leaf), label_(std::make_shared<Label>()), arrow_(part("arrow")),
              order_(part<Label>("sort-order"))
        {
            getStyleClass().setAll("column-header");
            for (const auto& name : column_->getStyleClass())
                getStyleClass().add(name);
            label_->textProperty().bind(column_->textProperty());
            label_->graphicProperty().bind(column_->graphicProperty());
            styleProperty().bind(column_->styleProperty());
            idProperty().bind(column_->idProperty());
            label_->setMaxSize(1e9, 1e9);
            sign_ = arrow_;
            sortNode_ = column_->sortNodeProperty().subscribe([this] { showSorting(place_, count_); });
            arrow_->setVisible(false);
            order_->setVisible(false);
            getChildren().addAll(label_, arrow_, order_);
            setCursor(nullptr);
        }
        [[nodiscard]] std::string_view getTypeSelector() const override { return "TableColumnHeader"; }
        [[nodiscard]] const TableColumnPtr& column() const { return column_; }
        [[nodiscard]] bool isLeaf() const { return leaf_; }
        /// @p place counts from 0; -1 if the table is not sorted by this column.
        void showSorting(int place, int count)
        {
            place_ = place;
            count_ = count;
            NodePtr sign = column_->getSortNode() ? column_->getSortNode() : std::static_pointer_cast<Node>(arrow_);
            if (sign != sign_)
            {
                getChildren().remove(sign_);
                sign_ = std::move(sign);
                getChildren().add(1, sign_);
            }
            sign_->setVisible(place >= 0);
            if (sign_ == arrow_)
                arrow_->setRotate(column_->sortDirection() == TableSortType::ASCENDING ? 180 : 0);
            order_->setVisible(place >= 0 && count > 1);
            order_->setText(place >= 0 ? std::to_string(place + 1) : "");
            requestLayout();
        }
        std::vector<ColumnHeader*> inner;
        /// The least height of the heading, as -fx-size of a TableColumnHeader of JavaFX: 2em in its style sheet, 18, 26
        /// and 40 at 9, 13 and 20 pixels (tools/javafx-probes/TableMinLab.java).
        css::StyleableProperty<double> size;

    protected:
        [[nodiscard]] double computePrefWidth(double) const override { return std::ceil(label_->prefWidth(-1)) + sortWidth() + getInsets().getLeft() + getInsets().getRight(); }
        [[nodiscard]] double computePrefHeight(double) const override
        {
            return std::max(size.get(), std::ceil(label_->prefHeight(-1)) + getInsets().getTop() + getInsets().getBottom());
        }
        [[nodiscard]] double computeMinWidth(double) const override { return 0; }
        void layoutChildren() override
        {
            const auto insets = getInsets();
            const double x = insets.getLeft(), y = insets.getTop(), w = std::max(0.0, getWidth() - x - insets.getRight()), h = std::max(0.0, getHeight() - y - insets.getBottom());
            const double sort = std::min(w, sortWidth());
            // As in JavaFX 21 (TableMinLab, ColumnWidthLab): the label keeps off the sides by the padding of the header,
            // whole pixels of it, and takes its whole height.
            const double left = snapSpaceX(insets.getLeft()), right = snapSpaceX(insets.getRight());
            label_->resizeRelocate(left, 0, std::max(0.0, getWidth() - left - right - sort), getHeight());
            if (sort <= 0)
                return;
            const double aw = sign_->prefWidth(-1), ah = sign_->prefHeight(-1);
            sign_->resizeRelocate(std::round(x + w - sort + 2), std::round(y + (h - ah) / 2), aw, ah);
            if (order_->isVisible())
                order_->resizeRelocate(std::round(x + w - sort + 4 + aw), y, order_->prefWidth(-1), h);
        }

    private:
        [[nodiscard]] double sortWidth() const
        {
            if (!sign_->isVisible())
                return 0;
            return sign_->prefWidth(-1) + 6 + (order_->isVisible() ? std::ceil(order_->prefWidth(-1)) + 2 : 0);
        }
        TableColumnPtr column_;
        bool leaf_;
        std::shared_ptr<Label> label_;
        std::shared_ptr<Region> arrow_;
        util::ScopedSubscription sortNode_;
        int place_ = -1, count_ = 0;
        NodePtr sign_; ///< the arrow or the sort node of the column
        std::shared_ptr<Label> order_;
    };

    /// All headers. Sorts by a click, moves columns, and changes their widths.
    class TableHeader final : public Region
    {
    public:
        TableHeader(TableControl& table, TableSkin& skin)
            : table_(table), skin_(skin), filler_(part("filler")), view_(std::make_shared<Free>()), clip_(std::make_shared<Region>()), button_(part<StackPane>("show-hide-columns-button")),
              dragged_(part<StackPane>("column-drag-header")), draggedLabel_(std::make_shared<Label>())
        {
            getStyleClass().setAll("column-header-background");
            view_->getStyleClass().setAll("nested-column-header"); // the name that JavaFX gives the row of headers
            view_->setClip(clip_);
            auto image = part("show-hide-column-image");
            image->setMaxSize(USE_PREF_SIZE, USE_PREF_SIZE);
            button_->getChildren().add(image);
            button_->addEventHandler(MouseEvent::MOUSE_PRESSED, [this](MouseEvent& event) {
                showMenu();
                event.consume();
            });
            dragged_->getChildren().add(draggedLabel_);
            dragged_->setVisible(false);
            dragged_->setMouseTransparent(true);
            getChildren().addAll(filler_, view_, button_, dragged_);
            addEventHandler(MouseEvent::MOUSE_MOVED, [this](MouseEvent& event) { setCursor(edgeAt(event.getX()) >= 0 ? scene::Cursor::H_RESIZE : scene::Cursor()); });
            addEventHandler(MouseEvent::MOUSE_PRESSED, [this](MouseEvent& event) { pressed(event); });
            addEventHandler(MouseEvent::MOUSE_DRAGGED, [this](MouseEvent& event) { dragged(event); });
            addEventHandler(MouseEvent::MOUSE_RELEASED, [this](MouseEvent& event) { released(event); });
        }
        [[nodiscard]] std::string_view getTypeSelector() const override { return "TableHeaderRow"; }

        void rebuild()
        {
            press_ = {};
            roots_.clear();
            headers_.clear();
            depth_ = 0;
            roots_ = build(table_.rootColumns(), 1);
            std::vector<NodePtr> nodes(headers_.begin(), headers_.end());
            view_->getChildren().setAll(std::move(nodes));
            for (const auto& header : headers_)
                header->pseudoClassStateChanged(pseudo("last-visible"), !table_.leaves().empty() && header->column() == table_.leaves().back());
            showSorting();
            showButton();
            requestLayout();
        }
        void showSorting()
        {
            const auto columns = table_.sortColumns();
            for (const auto& header : headers_)
            {
                const auto found = std::ranges::find(columns, header->column());
                header->showSorting(found == columns.end() ? -1 : static_cast<int>(found - columns.begin()), static_cast<int>(columns.size()));
            }
        }
        void showButton()
        {
            button_->setVisible(table_.isTableMenuButtonVisible());
            requestLayout();
        }
        void setOffset(double offset)
        {
            offset_ = offset;
            requestLayout();
        }
        [[nodiscard]] ColumnHeader* find(const TableColumnBase* column) const
        {
            for (const auto& header : headers_)
                if (header->column().get() == column)
                    return header.get();
            return nullptr;
        }

    protected:
        [[nodiscard]] double computePrefWidth(double) const override { return total(table_.leaves()); }
        [[nodiscard]] double computePrefHeight(double) const override
        {
            double height = 0;
            for (const double each : levels())
                height += each;
            if (headers_.empty())
                height = 24; // without columns, at every size of the font, as measured in JavaFX 21 (TableMinLab)
            return height + getInsets().getTop() + getInsets().getBottom();
        }
        // As measured in JavaFX 21 (TableMinLab): as narrow as the button for the columns, even while it is hidden, and as
        // high as it wants to be.
        [[nodiscard]] double computeMinWidth(double) const override { return std::ceil(button_->minWidth(-1)); }
        [[nodiscard]] double computeMinHeight(double width) const override { return computePrefHeight(width); }
        void layoutChildren() override
        {
            const double w = getWidth(), h = getHeight();
            filler_->resizeRelocate(0, 0, w, h);
            const double button = button_->isVisible() ? std::ceil(button_->prefWidth(-1)) : 0;
            button_->resizeRelocate(w - button, 0, button, h);
            view_->resizeRelocate(0, 0, std::max(0.0, w - button), h);
            clip_->resize(std::max(0.0, w - button), h);
            const auto heights = levels();
            const auto xs = edges(table_);
            for (auto* root : roots_)
                (void)place(*root, xs, heights, 0, 0, h);
        }

    private:
        /// Does not lay out its children.
        class Free final : public Region
        {
        public:
            using Region::getChildren;

        protected:
            void layoutChildren() override {}
        };

        std::vector<ColumnHeader*> build(const std::vector<TableColumnPtr>& columns, int depth)
        {
            std::vector<ColumnHeader*> result;
            for (const auto& column : columns)
            {
                if (!column->isVisible())
                    continue;
                const auto children = column->children();
                auto header = std::make_shared<ColumnHeader>(column, children.empty());
                depths_[header.get()] = depth;
                depth_ = std::max(depth_, depth);
                headers_.push_back(header);
                header->inner = build(children, depth + 1);
                result.push_back(header.get());
            }
            return result;
        }
        [[nodiscard]] std::vector<double> levels() const
        {
            std::vector<double> result(static_cast<std::size_t>(depth_));
            for (const auto& header : headers_)
            {
                auto& level = result[static_cast<std::size_t>(depths_.at(header.get()) - 1)];
                level = std::max(level, header->prefHeight(-1));
            }
            return result;
        }
        /// Returns the first and the last edge of the header.
        std::pair<double, double> place(ColumnHeader& header, const std::vector<double>& xs, const std::vector<double>& heights, std::size_t level, double y, double bottom)
        {
            double from = 1e9, to = -1e9;
            if (header.isLeaf())
            {
                const int leaf = table_.leafIndex(header.column().get());
                if (leaf >= 0)
                {
                    from = xs[static_cast<std::size_t>(leaf)];
                    to = xs[static_cast<std::size_t>(leaf) + 1];
                }
            }
            for (auto* inner : header.inner)
            {
                const auto [a, b] = place(*inner, xs, heights, level + 1, y + heights[level], bottom);
                from = std::min(from, a);
                to = std::max(to, b);
            }
            header.setVisible(to > from);
            if (to > from)
                header.resizeRelocate(from - offset_, y, to - from, header.isLeaf() ? bottom - y : heights[level]);
            return {from, to};
        }

        /// The column whose right edge is here and can be moved, or -1.
        [[nodiscard]] int edgeAt(double x) const
        {
            const auto xs = edges(table_);
            for (std::size_t i = xs.size() - 1; i > 0; --i)
                if (std::abs(xs[i] - offset_ - x) <= 4)
                    return table_.leaves()[i - 1]->isResizable() ? static_cast<int>(i) - 1 : -1;
            return -1;
        }
        [[nodiscard]] ColumnHeader* headerAt(double x, double y) const
        {
            for (const auto& header : headers_)
                if (header->isVisible() && header->getBoundsInParent().contains(geometry::Point2D(x, y)))
                    return header.get();
            return nullptr;
        }

        void pressed(MouseEvent& event)
        {
            event.consume();
            if (table_.isFocusTraversable())
                table_.requestFocus();
            press_ = {};
            if (event.getButton() == MouseButton::SECONDARY)
            {
                if (auto* header = headerAt(event.getX(), event.getY()); header != nullptr && header->column()->getContextMenu())
                    header->column()->getContextMenu()->show(*header, event.getScreenX(), event.getScreenY());
                return;
            }
            if (event.getButton() != MouseButton::PRIMARY)
                return;
            press_.x = event.getX();
            if (const int edge = edgeAt(event.getX()); edge >= 0)
            {
                press_.resizing = table_.leaves()[static_cast<std::size_t>(edge)];
                if (event.getClickCount() == 2)
                {
                    skin_.fit({press_.resizing});
                    press_ = {};
                }
                else
                    showResizing();
                return;
            }
            if (auto* header = headerAt(event.getX(), event.getY()))
                press_.column = header->column();
        }
        void showResizing()
        {
            const int leaf = table_.leafIndex(press_.resizing.get());
            skin_.showDrag(edges(table_)[static_cast<std::size_t>(leaf) + 1] - offset_);
        }
        void dragged(MouseEvent& event)
        {
            event.consume();
            const double x = event.getX();
            if (press_.resizing)
            {
                const double old = press_.resizing->getWidth();
                (void)table_.resizeBy(press_.resizing, x - press_.x);
                press_.x += press_.resizing->getWidth() - old; // the edge stays under the mouse
                showResizing();
                return;
            }
            if (!press_.column || (!press_.moving && (std::abs(x - press_.x) < 6 || !press_.column->isReorderable())))
                return;
            press_.moving = true;
            auto* header = find(press_.column.get());
            if (header == nullptr)
                return;
            const auto siblings = siblingsOf(*press_.column);
            press_.target = -1;
            double line = 0;
            int index = 0;
            for (const auto& sibling : siblings) // before which one?
            {
                if (const auto* each = find(sibling.get()); each != nullptr && each->isVisible())
                {
                    if (x < each->getLayoutX() + each->getWidth() / 2)
                    {
                        press_.target = index;
                        line = each->getLayoutX();
                        break;
                    }
                    line = each->getLayoutX() + each->getWidth();
                }
                ++index;
            }
            if (press_.target < 0)
                press_.target = index;
            draggedLabel_->setText(press_.column->getText());
            dragged_->setVisible(true);
            dragged_->resizeRelocate(std::round(header->getLayoutX() + x - press_.x), header->getLayoutY(), header->getWidth(), header->getHeight());
            skin_.showDrag(line, header->getLayoutX(), header->getLayoutX() + header->getWidth());
        }
        void released(MouseEvent& event)
        {
            event.consume();
            const auto press = std::exchange(press_, {});
            dragged_->setVisible(false);
            skin_.showDrag(std::nullopt);
            if (press.moving)
            {
                const auto siblings = siblingsOf(*press.column);
                const int from = static_cast<int>(std::ranges::find(siblings, press.column) - siblings.begin()), to = press.target > from ? press.target - 1 : press.target;
                if (from < static_cast<int>(siblings.size()) && to >= 0 && to != from)
                    press.column->parent() != nullptr ? press.column->parent()->moveChild(from, to) : table_.moveRootColumn(from, to);
            }
            else if (press.column && !press.resizing)
                sortBy(press.column, event.isShiftDown());
        }
        [[nodiscard]] std::vector<TableColumnPtr> siblingsOf(const TableColumnBase& column) const { return column.parent() != nullptr ? column.parent()->children() : table_.rootColumns(); }

        /// Ascending, descending, not at all, and so on.
        void sortBy(const TableColumnPtr& column, bool more)
        {
            if (!column->isSortable() || !column->children().empty())
                return;
            auto columns = table_.sortColumns();
            const auto found = std::ranges::find(columns, column);
            if (found == columns.end() || (!more && columns.size() > 1))
            {
                if (!more)
                    columns.clear();
                column->setSortDirection(TableSortType::ASCENDING);
                columns.push_back(column);
                table_.setSortColumns(columns);
            }
            else if (column->sortDirection() == TableSortType::ASCENDING)
                column->setSortDirection(TableSortType::DESCENDING);
            else
            {
                columns.erase(found);
                table_.setSortColumns(columns);
            }
        }
        void showMenu()
        {
            if (menu_ && menu_->isShowing())
                return menu_->hide();
            menu_ = std::make_shared<ContextMenu>();
            menu_->setConsumeAutoHidingEvents(true); // a click on the button closes its menu and does not open it again
            const std::function<void(const std::vector<TableColumnPtr>&)> add = [&](const auto& columns) {
                for (const auto& column : columns)
                {
                    if (const auto children = column->children(); !children.empty())
                    {
                        add(children);
                        continue;
                    }
                    auto item = std::make_shared<CheckMenuItem>(column->getText());
                    item->setMnemonicParsing(false);
                    item->setSelected(column->isVisible());
                    item->setOnAction([raw = item.get(), column] { column->setVisible(raw->isSelected()); });
                    menu_->getItems().add(item);
                }
            };
            add(table_.rootColumns());
            menu_->show(*button_, geometry::Side::BOTTOM, 0, 0);
        }

        struct Press
        {
            TableColumnPtr column, resizing;
            double x = 0;
            bool moving = false;
            int target = -1;
        };
        TableControl& table_;
        TableSkin& skin_;
        std::shared_ptr<Region> filler_;
        std::shared_ptr<Free> view_;
        std::shared_ptr<Region> clip_;
        std::shared_ptr<StackPane> button_, dragged_;
        std::shared_ptr<Label> draggedLabel_;
        std::shared_ptr<ContextMenu> menu_;
        std::vector<std::shared_ptr<ColumnHeader>> headers_;
        std::vector<ColumnHeader*> roots_;
        std::map<const ColumnHeader*, int> depths_;
        int depth_ = 0;
        double offset_ = 0;
        Press press_;
    };

    // ---- TableSkin ----------------------------------------------------------------------------

    TableSkin::TableSkin(TableControl& table)
        : SkinBase(table), header_(std::make_shared<TableHeader>(table, *this)), flow_(std::make_shared<skin::VirtualFlow>()), empty_(part<StackPane>("placeholder")),
          probe_(std::make_shared<StackPane>()), line_(part("column-resize-line")), overlay_(part("column-overlay"))
    {
        probe_->setVisible(false);
        probe_->setManaged(false);
        for (const auto& node : {line_, overlay_})
        {
            node->setVisible(false);
            node->setManaged(false);
            node->setMouseTransparent(true);
        }
        getChildren().setAll(flow_, header_, empty_, overlay_, line_, probe_);
        registerChangeListener(table.placeholderProperty(), [this] { updatePlaceholder(); });
        registerChangeListener(table.tableMenuButtonVisibleProperty(), [this] { header_->showButton(); });
        registerChangeListener(table.fixedCellSizeProperty(), [this] { flow_->setFixedCellSize(std::max(0.0, getSkinnable().getFixedCellSize())); });
        registerChangeListener(table.focusedProperty(), [this] { updateRows(); });
        keep(flow_->breadthBar().valueProperty().subscribe([this] { header_->setOffset(flow_->breadthOffset()); }));
        keep(flow_->breadthBar().visibleProperty().subscribe([this] {
            (void)flow_->breadthBar().isVisible();
            header_->setOffset(flow_->breadthOffset());
        }));
        keep(flow_->lengthBar().visibleProperty().subscribe([this] {
            (void)flow_->lengthBar().isVisible();
            getSkinnable().requestLayout();
        }));
        flow_->setFixedCellSize(std::max(0.0, table.getFixedCellSize()));
        flow_->setCellFactory([&table] { return table.makeRow(); });
        // The column first, so that the selection knows it.
        keep(flow_->addEventFilter(MouseEvent::MOUSE_PRESSED, [this](MouseEvent& event) {
            const double x = event.getX() + flow_->breadthOffset();
            const auto xs = edges(getSkinnable());
            for (std::size_t i = 0; i + 1 < xs.size(); ++i)
                if (x >= xs[i] && x < xs[i + 1])
                    return getSkinnable().setCurrentColumn(getSkinnable().leaves()[i], event.isShiftDown());
        }));
        keep(table.addEventHandler(KeyEvent::KEY_PRESSED, [this](KeyEvent& event) {
            if (getSkinnable().isFocused())
                keyPressed(event);
        }));
        behavior_ = std::make_unique<RowBehavior>(table, *flow_, table.rowOperations());
        header_->rebuild();
        updatePlaceholder();
        rowsChanged();
    }
    TableSkin::~TableSkin() = default;

    void TableSkin::keyPressed(KeyEvent& event)
    {
        auto& table = getSkinnable();
        const auto& m = event.modifiers();
        const KeyCode code = detail::logicalKey(table, event.getCode());
        const bool right = code == KeyCode::RIGHT, left = code == KeyCode::LEFT;
        if (m.alt)
            return;
        if (!table.cellSelection() && table.branchKey(event, *behavior_))
            return event.consume();
        if (!left && !right)
            return;
        event.consume();
        if (!table.cellSelection())
        {
            auto& bar = flow_->breadthBar();
            if (bar.isVisible())
                bar.setValue(std::clamp(bar.getValue() + (right ? 20 : -20), bar.getMin(), bar.getMax()));
            return;
        }
        const int now = table.leafIndex(table.currentColumn().get()), next = now < 0 ? 0 : now + (right ? 1 : -1);
        if (next < 0 || next >= static_cast<int>(table.leaves().size()))
            return;
        table.setCurrentColumn(table.leaves()[static_cast<std::size_t>(next)], m.shift);
        behavior_->moveTo(std::max(0, table.rowOperations()->focused()), m.shift, m.control || m.meta);
        scrollToColumn(next);
    }

    void TableSkin::updatePlaceholder()
    {
        NodePtr node = getSkinnable().getPlaceholder();
        if (!node)
            node = std::make_shared<Label>(getSkinnable().leaves().empty() ? "No columns in table" : "No content in table");
        empty_->getChildren().setAll(node);
    }
    void TableSkin::rowsChanged()
    {
        const int count = getSkinnable().rowCount();
        const bool nothing = count == 0 || getSkinnable().leaves().empty();
        flow_->setCellCount(count);
        flow_->reconfigureCells();
        flow_->setVisible(!nothing);
        empty_->setVisible(nothing);
        getSkinnable().requestLayout();
    }
    void TableSkin::updateRows()
    {
        for (const auto& row : std::vector<TableControl::CellPtr>(flow_->cells()))
            row->updateIndex(row->getIndex());
        header_->showSorting();
    }
    void TableSkin::columnsChanged()
    {
        header_->rebuild();
        flow_->recreateCells();
        if (!getSkinnable().getPlaceholder())
            updatePlaceholder();
        rowsChanged();
    }
    void TableSkin::widthsChanged()
    {
        header_->requestLayout();
        for (const auto& row : flow_->cells())
            row->requestLayout();
        flow_->requestLayout();
        getSkinnable().requestLayout();
    }
    void TableSkin::scrollToColumn(int leaf)
    {
        const auto xs = edges(getSkinnable());
        auto& bar = flow_->breadthBar();
        if (!bar.isVisible() || leaf + 1 >= static_cast<int>(xs.size()))
            return;
        const double from = xs[static_cast<std::size_t>(leaf)], to = xs[static_cast<std::size_t>(leaf) + 1], shown = getSkinnable().contentWidth();
        double value = bar.getValue();
        if (to > value + shown)
            value = to - shown;
        if (from < value)
            value = from;
        bar.setValue(std::clamp(value, bar.getMin(), bar.getMax()));
    }
    TableControl::CellPtr TableSkin::cellAt(int row, const TableColumnBase* column) const
    {
        const auto shown = flow_->getVisibleCell(row);
        const auto* skin = shown ? skinAs<TableRowSkin>(shown->getSkin()) : nullptr;
        return skin != nullptr ? skin->cell(getSkinnable().leafIndex(column)) : nullptr;
    }
    void TableSkin::showDrag(std::optional<double> line, double from, double to)
    {
        const double x = header_->getLayoutX(), y = header_->getLayoutY();
        line_->setVisible(line.has_value());
        overlay_->setVisible(line.has_value() && to > from);
        const double bottom = flow_->getLayoutY() + flow_->getHeight();
        if (line)
            line_->resizeRelocate(std::round(x + *line - 1), y, 1, bottom - y);
        if (to > from)
            overlay_->resizeRelocate(x + from, flow_->getLayoutY(), to - from, flow_->getHeight());
    }

    void TableSkin::fit(const std::vector<TableColumnPtr>& columns, bool first)
    {
        auto& table = getSkinnable();
        if (table.isEditingCell())
            return;
        // As measured in JavaFX 21 (ColumnFitLab, TwoColumnLab): a column is fitted once, at the first layout after it came
        // into the table, and only when the table has items then. It becomes as wide as the larger of its heading, measured
        // in the default font whatever the font of the header, and 20, and of its first 30 cells, each as wide as its
        // content (its insets with the border, in whole pixels) and 10. Nothing else is rounded.
        if (table.rowCount() == 0)
        {
            for (const auto& column : columns)
                column->setFitted();
            return;
        }
        std::vector<double> widths;
        for (const auto& column : columns)
        {
            const auto& heading = column->getText();
            widths.push_back((heading.empty() ? 0.0 : TextLayout(heading, scene::text::Font::getDefault()).width()) + 20);
        }
        // One row for measuring, which shows one item after the other.
        const auto row = table.makeRow();
        probe_->getStyleClass().setAll("sheet");
        static_cast<StackPane&>(*probe_).getChildren().setAll(row);
        for (int i = 0; i < std::min(30, table.rowCount()); ++i)
        {
            row->updateIndex(i);
            row->applyCss();
            const auto* skin = skinAs<TableRowSkin>(row->getSkin());
            if (skin == nullptr)
                break;
            for (std::size_t c = 0; c < columns.size(); ++c)
                if (const auto cell = skin->cell(table.leafIndex(columns[c].get())))
                    widths[c] = std::max(widths[c], cell->prefWidth(-1) + 10);
        }
        static_cast<StackPane&>(*probe_).getChildren().clear();
        const bool spread = first && table.getColumnResizePolicy().isConstrained();
        for (std::size_t c = 0; c < columns.size(); ++c)
        {
            columns[c]->setFitted();
            if (!columns[c]->isResizable())
                continue;
            if (spread)
                columns[c]->storeWidth(columns[c]->limitWidth(widths[c]));
            else
                (void)table.resizeBy(columns[c], widths[c] - columns[c]->getWidth());
        }
        if (spread)
            sharedWidth_ = -2; // to be shared at this layout
    }

    // As measured in JavaFX 21 (TablePrefWidthLab, TablePrefWidth2Lab): the preferred widths of the visible columns, each
    // bounded by its least and largest width, and the insets, but at least as wide as a list, whatever the rows make of
    // the columns.
    double TableSkin::computePrefWidth(double, double, double right, double, double left) const
    {
        double columns = 0;
        for (const auto& column : getSkinnable().leaves())
            columns += std::max(column->getMinWidth(), std::min(column->getPrefWidth(), column->getMaxWidth()));
        return std::max(cnaui::detail::LIST_WIDTH, left + columns + right);
    }
    double TableSkin::computePrefHeight(double, double, double, double, double) const { return 400; }
    // As measured in JavaFX 21 (TableMinLab): the header, and while the placeholder shows, that and a pixel more.
    double TableSkin::computeMinWidth(double, double, double right, double, double left) const
    {
        const double placeholder = empty_->isVisible() ? std::ceil(empty_->minWidth(-1)) + 1 : 0;
        return left + std::max(header_->minWidth(-1), placeholder) + right;
    }
    double TableSkin::computeMinHeight(double, double top, double, double bottom, double) const
    {
        const double placeholder = empty_->isVisible() ? std::ceil(empty_->minHeight(-1)) + 1 : 0;
        return top + header_->minHeight(-1) + placeholder + bottom;
    }

    void TableSkin::layoutChildren(double x, double y, double w, double h)
    {
        auto& table = getSkinnable();
        // As in JavaFX, columns fit their content at the first layout in a shown window whose scene has its size, not in
        // the layout that measures a scene without a size, when the table is still as narrow as it can be (Learn JavaFX 17's
        // NodeBoundsApp: a stage made wider before it is shown).
        const auto* scene = table.getScene();
        const auto* window = scene != nullptr ? scene->getWindow() : nullptr;
        if (window != nullptr && window->isShowing() && scene->getWidth() > 0)
        {
            std::vector<TableColumnPtr> open;
            for (const auto& column : table.leaves())
                if (column->wantsFit())
                    open.push_back(column);
            if (!open.empty())
                fit(open, true);
        }
        table.setContentWidth(std::max(0.0, w - (flow_->lengthBar().isVisible() ? flow_->lengthBar().prefWidth(-1) : 0)));
        const bool constrained = table.getColumnResizePolicy().isConstrained();
        flow_->setFitBreadth(constrained);
        if (constrained)
        {
            const auto& leaves = table.leaves();
            const auto sum = [&leaves] {
                double result = 0;
                for (const auto& column : leaves)
                    result += column->getWidth();
                return result;
            };
            if (sharedWidth_ == -2)
            {
                // As measured in JavaFX 21 (TableConstrainedLab, TableConstrained2Lab): when a table whose columns fill it is
                // first shown, its columns fit their content, then share the space left evenly, each rounded to a whole
                // pixel, though the sum may then miss the width by a pixel or two.
                std::vector<TableColumnPtr> resizable;
                for (const auto& column : leaves)
                    if (column->isResizable())
                        resizable.push_back(column);
                if (!resizable.empty())
                {
                    const double each = (table.contentWidth() - sum()) / static_cast<double>(resizable.size());
                    for (const auto& column : resizable)
                        column->storeWidth(column->limitWidth(std::round(column->getWidth() + each)));
                }
                sharedWidth_ = table.contentWidth();
                sharedSum_ = sum();
            }
            else if (sharedWidth_ != table.contentWidth() || sharedSum_ != sum())
            {
                sharedWidth_ = sharedSum_ = -1;
                (void)table.resizeBy(nullptr, 0);
            }
        }
        const double top = std::min(h, std::ceil(header_->prefHeight(-1)));
        header_->resizeRelocate(x, y, w, top);
        flow_->resizeRelocate(x, y + top, w, h - top);
        empty_->resizeRelocate(x, y + top, w, h - top);
    }

    // ---- Rows and cells -----------------------------------------------------------------------

    TableRowSkin::TableRowSkin(CellBase& row, TableControl* table) : SkinBase(row), indent(&row, &row, "indent", "-fx-indent", 13.0, [this] { update(); })
    {
        consumeMouseEvents(false);
        setTable(table);
    }
    void TableRowSkin::setTable(TableControl* table)
    {
        if (table_ == table)
            return;
        table_ = table;
        cells_.clear();
        getChildren().clear();
        if (table_ == nullptr)
            return;
        auto& row = getSkinnable();
        std::vector<NodePtr> nodes;
        for (const auto& column : table_->leaves())
        {
            cells_.push_back(column->makeCell(*table_, row));
            nodes.push_back(cells_.back());
        }
        if (!cells_.empty())
            cells_.back()->pseudoClassStateChanged(pseudo("last-visible"), true);
        getChildren().setAll(std::move(nodes));
        update();
    }
    void TableRowSkin::update()
    {
        const int index = getSkinnable().getIndex();
        const auto* tree = table_ != nullptr ? table_->branchColumn() : nullptr;
        for (std::size_t i = 0; i < cells_.size(); ++i)
        {
            cells_[i]->updateIndex(index);
            if (auto* skin = skinAs<TableCellSkin>(cells_[i]->getSkin()))
            {
                const bool branched = tree != nullptr && i < table_->leaves().size() && table_->leaves()[i].get() == tree && index >= 0 && index < table_->rowCount();
                const auto branch = branched ? table_->branch(index) : TableControl::Branch{};
                skin->setBranch(table_, branched ? &branch : nullptr, branched ? table_->disclosureNode(getSkinnable()) : nullptr, indent.get());
            }
        }
    }
    double TableRowSkin::computePrefWidth(double, double, double, double, double) const { return table_ != nullptr ? std::round(total(table_->leaves())) : 0; }
    double TableRowSkin::computePrefHeight(double, double top, double, double bottom, double) const
    {
        if (table_ != nullptr && table_->getFixedCellSize() > 0)
            return table_->getFixedCellSize();
        // As measured in JavaFX 21 (RowSizeLab): a row is as high as -fx-cell-size says when that is less than 24, else as
        // high as that or its highest cell.
        const double asked = std::as_const(getSkinnable()).cellSizeOfSkin();
        if (asked < 24.0)
            return asked;
        double height = 0;
        for (std::size_t i = 0; i < cells_.size() && i < table_->leaves().size(); ++i)
            height = std::max(height, cells_[i]->prefHeight(table_->leaves()[i]->getWidth()));
        return std::max(asked, top + std::ceil(height) + bottom);
    }
    void TableRowSkin::layoutChildren(double x, double y, double, double h)
    {
        if (table_ == nullptr)
            return;
        const auto xs = edges(*table_);
        for (std::size_t i = 0; i < cells_.size() && i + 1 < xs.size(); ++i)
            cells_[i]->resizeRelocate(x + xs[i], y, xs[i + 1] - xs[i], h);
    }

    TableCellSkin::TableCellSkin(CellBase& cell) : LabeledSkin(cell)
    {
        consumeMouseEvents(false);
        keep(cell.addEventFilter(MouseEvent::MOUSE_PRESSED, [this](MouseEvent& event) {
            if (!arrow_ || !arrow_->isVisible() || event.getButton() != MouseButton::PRIMARY || !arrow_->getBoundsInParent().contains(geometry::Point2D(event.getX(), event.getY())))
                return;
            event.consume();
            table_->requestFocus();
            table_->toggleBranch(static_cast<CellBase&>(control()).getIndex());
        }));
    }
    double TableCellSkin::before() const { return arrow_ ? level_ * indent_ + arrow_->prefWidth(-1) : 0; }
    void TableCellSkin::setBranch(TableControl* table, const TableControl::Branch* branch, const NodePtr& own, double indent)
    {
        table_ = table;
        indent_ = indent;
        if ((branch != nullptr) != (arrow_ != nullptr) || own != own_)
        {
            own_ = own;
            arrow_ = branch == nullptr ? nullptr : own ? own : makeDisclosureNode();
            extraChildren_.clear();
            if (arrow_)
                extraChildren_.push_back(arrow_);
            updateChildren();
        }
        if (branch == nullptr)
            return;
        level_ = branch->level;
        arrow_->setVisible(!branch->leaf);
        arrow_->setRotate(branch->expanded ? 90 : 0);
        control().requestLayout();
    }
    void TableCellSkin::layoutChildren(double x, double y, double w, double h)
    {
        const double indent = std::min(w, before());
        if (arrow_)
        {
            const double size = arrow_->prefWidth(-1);
            arrow_->resizeRelocate(x + before() - size, y, size, h);
        }
        layoutLabelInArea(x + indent, y, w - indent, h);
    }
    NodePtr makeDisclosureNode()
    {
        auto arrow = part("arrow");
        arrow->setMaxSize(Region::USE_PREF_SIZE, Region::USE_PREF_SIZE);
        auto node = part<StackPane>("tree-disclosure-node");
        node->getChildren().add(arrow);
        return node;
    }
}
