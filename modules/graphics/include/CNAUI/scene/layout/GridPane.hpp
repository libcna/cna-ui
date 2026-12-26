// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/scene/layout/Pane.hpp"

namespace cnaui::scene
{
    class Group;
}

namespace cnaui::scene::layout
{
    /// Size and behaviour of a column or a row; see ColumnConstraints and RowConstraints.
    class ConstraintsBase : public beans::Observable
    {
    public:
        ~ConstraintsBase() override = default;
        /// For a minimum or maximum: the preferred size.
        static constexpr double CONSTRAIN_TO_PREF = Region::USE_PREF_SIZE;

    protected:
        ConstraintsBase() = default;
        void changed() { fireInvalidation(); }
    };

    class ColumnConstraints : public ConstraintsBase
    {
    public:
        /// Without a width the column is as wide as its content; with one it has exactly that width.
        explicit ColumnConstraints(double width = Region::USE_COMPUTED_SIZE)
            : ColumnConstraints(width == Region::USE_COMPUTED_SIZE ? Region::USE_COMPUTED_SIZE : Region::USE_PREF_SIZE, width, width == Region::USE_COMPUTED_SIZE ? Region::USE_COMPUTED_SIZE : Region::USE_PREF_SIZE)
        {
        }
        ColumnConstraints(double minWidth, double prefWidth, double maxWidth, std::optional<Priority> hgrow = std::nullopt, std::optional<geometry::HPos> halignment = std::nullopt,
                          bool fillWidth = true);
        CNAUI_PROPERTY(double, MinWidth, minWidth)
        CNAUI_PROPERTY(double, PrefWidth, prefWidth)
        CNAUI_PROPERTY(double, MaxWidth, maxWidth)
        /// Share of the grid's width in percent; negative: not used.
        CNAUI_PROPERTY(double, PercentWidth, percentWidth)
        CNAUI_PROPERTY(std::optional<Priority>, Hgrow, hgrow)
        CNAUI_PROPERTY(std::optional<geometry::HPos>, Halignment, halignment)
        CNAUI_BOOL_PROPERTY(FillWidth, fillWidth)

    private:
        css::OwnedProperty<double> minWidth_, prefWidth_, maxWidth_, percentWidth_;
        css::OwnedProperty<std::optional<Priority>> hgrow_;
        css::OwnedProperty<std::optional<geometry::HPos>> halignment_;
        css::OwnedProperty<bool> fillWidth_;
    };

    class RowConstraints : public ConstraintsBase
    {
    public:
        /// Without a height the row is as high as its content; with one it has exactly that height.
        explicit RowConstraints(double height = Region::USE_COMPUTED_SIZE)
            : RowConstraints(height == Region::USE_COMPUTED_SIZE ? Region::USE_COMPUTED_SIZE : Region::USE_PREF_SIZE, height, height == Region::USE_COMPUTED_SIZE ? Region::USE_COMPUTED_SIZE : Region::USE_PREF_SIZE)
        {
        }
        RowConstraints(double minHeight, double prefHeight, double maxHeight, std::optional<Priority> vgrow = std::nullopt, std::optional<geometry::VPos> valignment = std::nullopt,
                       bool fillHeight = true);
        CNAUI_PROPERTY(double, MinHeight, minHeight)
        CNAUI_PROPERTY(double, PrefHeight, prefHeight)
        CNAUI_PROPERTY(double, MaxHeight, maxHeight)
        CNAUI_PROPERTY(double, PercentHeight, percentHeight)
        CNAUI_PROPERTY(std::optional<Priority>, Vgrow, vgrow)
        CNAUI_PROPERTY(std::optional<geometry::VPos>, Valignment, valignment)
        CNAUI_BOOL_PROPERTY(FillHeight, fillHeight)

    private:
        css::OwnedProperty<double> minHeight_, prefHeight_, maxHeight_, percentHeight_;
        css::OwnedProperty<std::optional<Priority>> vgrow_;
        css::OwnedProperty<std::optional<geometry::VPos>> valignment_;
        css::OwnedProperty<bool> fillHeight_;
    };

    /// Children in the cells of a grid whose rows and columns fit their content.
    class GridPane : public Pane
    {
    public:
        GridPane();
        GridPane(double hgap, double vgap);
        /// Span that reaches to the last column or row.
        static constexpr int REMAINING = 2147483647;

        using Pane::getChildren;
        void add(NodePtr child, int columnIndex, int rowIndex, int columnSpan = 1, int rowSpan = 1);
        /// Adds children side by side at the end of a row, or below each other in a column.
        void addRow(int rowIndex, const std::vector<NodePtr>& children);
        template <typename... Nodes>
            requires(sizeof...(Nodes) > 0 && (std::is_convertible_v<Nodes, NodePtr> && ...))
        void addRow(int rowIndex, Nodes... nodes)
        {
            addRow(rowIndex, std::vector<NodePtr>{NodePtr(std::move(nodes))...});
        }
        void addColumn(int columnIndex, const std::vector<NodePtr>& children);
        template <typename... Nodes>
            requires(sizeof...(Nodes) > 0 && (std::is_convertible_v<Nodes, NodePtr> && ...))
        void addColumn(int columnIndex, Nodes... nodes)
        {
            addColumn(columnIndex, std::vector<NodePtr>{NodePtr(std::move(nodes))...});
        }

        CNAUI_PROPERTY(double, Hgap, hgap)
        CNAUI_PROPERTY(double, Vgap, vgap)
        CNAUI_PROPERTY(geometry::Pos, Alignment, alignment)
        /// Shows the lines between cells, to find mistakes. As in JavaFX they are lines in a group that is not managed,
        /// which is among the children while they are shown: put at their end when they are shown, taken away when they
        /// are hidden.
        CNAUI_BOOL_PROPERTY(GridLinesVisible, gridLinesVisible)
        [[nodiscard]] collections::ObservableList<std::shared_ptr<ColumnConstraints>>& getColumnConstraints() { return columns_; }
        [[nodiscard]] collections::ObservableList<std::shared_ptr<RowConstraints>>& getRowConstraints() { return rows_; }
        [[nodiscard]] int getColumnCount() const;
        [[nodiscard]] int getRowCount() const;
        [[nodiscard]] geometry::Bounds getCellBounds(int columnIndex, int rowIndex) const;

        static void setColumnIndex(NodeRef child, std::optional<int> value);
        static void setRowIndex(NodeRef child, std::optional<int> value);
        static void setColumnSpan(NodeRef child, std::optional<int> value);
        static void setRowSpan(NodeRef child, std::optional<int> value);
        static void setConstraints(NodeRef child, int columnIndex, int rowIndex, int columnSpan = 1, int rowSpan = 1);
        static void setConstraints(NodeRef child, int columnIndex, int rowIndex, int columnSpan, int rowSpan, std::optional<geometry::HPos> halignment, std::optional<geometry::VPos> valignment,
                                   std::optional<Priority> hgrow = std::nullopt, std::optional<Priority> vgrow = std::nullopt, std::optional<geometry::Insets> margin = std::nullopt)
        {
            setConstraints(child, columnIndex, rowIndex, columnSpan, rowSpan);
            setHalignment(child, halignment);
            setValignment(child, valignment);
            setHgrow(child, hgrow);
            setVgrow(child, vgrow);
            setMargin(child, margin);
        }
        static void setHgrow(NodeRef child, std::optional<Priority> value);
        static void setVgrow(NodeRef child, std::optional<Priority> value);
        static void setHalignment(NodeRef child, std::optional<geometry::HPos> value);
        static void setValignment(NodeRef child, std::optional<geometry::VPos> value);
        static void setFillWidth(NodeRef child, std::optional<bool> value);
        static void setFillHeight(NodeRef child, std::optional<bool> value);
        static void setMargin(NodeRef child, std::optional<geometry::Insets> margin);
        [[nodiscard]] static std::optional<int> getColumnIndex(NodeRef child);
        [[nodiscard]] static std::optional<int> getRowIndex(NodeRef child);
        [[nodiscard]] static std::optional<int> getColumnSpan(NodeRef child);
        [[nodiscard]] static std::optional<int> getRowSpan(NodeRef child);
        [[nodiscard]] static std::optional<Priority> getHgrow(NodeRef child);
        [[nodiscard]] static std::optional<Priority> getVgrow(NodeRef child);
        [[nodiscard]] static std::optional<geometry::HPos> getHalignment(NodeRef child);
        [[nodiscard]] static std::optional<geometry::VPos> getValignment(NodeRef child);
        [[nodiscard]] static std::optional<bool> isFillWidth(NodeRef child);
        [[nodiscard]] static std::optional<bool> isFillHeight(NodeRef child);
        [[nodiscard]] static std::optional<geometry::Insets> getMargin(NodeRef child);
        static void clearConstraints(NodeRef child);

        [[nodiscard]] std::string_view getTypeSelector() const override { return "GridPane"; }
        [[nodiscard]] std::optional<geometry::Orientation> getContentBias() const override;

    protected:
        [[nodiscard]] double computeMinWidth(double height) const override;
        [[nodiscard]] double computeMinHeight(double width) const override;
        [[nodiscard]] double computePrefWidth(double height) const override;
        [[nodiscard]] double computePrefHeight(double width) const override;
        void layoutChildren() override;

    private:
        struct Track
        {
            double min = 0, pref = 0, max = MAX_VALUE, percent = -1;
            double ownMin = 0, ownPref = 0; ///< without the children that reach over several tracks
            Priority grow = Priority::NEVER;
        };
        struct Cell
        {
            Node* node;
            int column, row, columnSpan, rowSpan;
            geometry::Insets margin;
        };
        [[nodiscard]] std::vector<Cell> cells() const;
        /// @param widths of the columns when the rows are measured; empty when unknown.
        [[nodiscard]] std::vector<Track> tracks(const std::vector<Cell>& cells, bool columns, const std::vector<double>& widths) const;
        [[nodiscard]] std::vector<double> sizes(const std::vector<Track>& tracks, double available, double gap) const;
        [[nodiscard]] double total(const std::vector<Track>& tracks, double gap, bool minimum) const;
        [[nodiscard]] std::vector<double> columnWidths(const std::vector<Cell>& cells, double width) const;
        css::StyleableProperty<double> hgap_, vgap_;
        css::StyleableProperty<geometry::Pos> alignment_;
        css::StyleableProperty<bool> gridLinesVisible_;
        collections::ObservableList<std::shared_ptr<ColumnConstraints>> columns_;
        collections::ObservableList<std::shared_ptr<RowConstraints>> rows_;
        std::vector<util::ScopedSubscription> columnListeners_, rowListeners_;
        std::vector<double> columnX_, columnSize_, rowY_, rowSize_; ///< result of the last layout
        void gridLinesChanged();
        void placeGridLines();
        std::shared_ptr<Group> gridLines_;
        std::vector<double> gridLinesAt_; ///< where the lines were placed
    };
}
