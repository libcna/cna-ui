// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/scene/control/Control.hpp"

namespace cnaui::scene::control
{
    /// Nodes beside each other, with dividers that the user can move.
    class SplitPane : public Control
    {
    public:
        /// The line between two items.
        class Divider
        {
        public:
            Divider() : position_(this, "position", 0.5) {}
            /// Where the middle of the divider is, from 0 to 1.
            CNAUI_PROPERTY(double, Position, position)

        private:
            css::OwnedProperty<double> position_;
        };
        SplitPane();
        template <typename... Nodes>
            requires(sizeof...(Nodes) > 0 && (std::is_convertible_v<Nodes, NodePtr> && ...))
        explicit SplitPane(Nodes... nodes) : SplitPane()
        {
            items_.addAll(std::vector<NodePtr>{NodePtr(std::move(nodes))...});
        }
        [[nodiscard]] collections::ObservableList<NodePtr>& getItems() { return items_; }
        [[nodiscard]] const collections::ObservableList<NodePtr>& getItems() const { return items_; }
        /// One less than there are items; made by the pane.
        [[nodiscard]] const collections::ObservableList<std::shared_ptr<Divider>>& getDividers() const { return dividers_; }
        void setDividerPosition(int divider, double position);
        void setDividerPositions(const std::vector<double>& positions);
        template <typename... Positions>
            requires(sizeof...(Positions) > 0 && (std::is_arithmetic_v<Positions> && ...))
        void setDividerPositions(Positions... positions)
        {
            setDividerPositions(std::vector<double>{static_cast<double>(positions)...});
        }
        [[nodiscard]] std::vector<double> getDividerPositions() const;
        CNAUI_PROPERTY(geometry::Orientation, Orientation, orientation)
        /// Whether the item gets a part of the space when the pane becomes larger or smaller; true by default.
        static void setResizableWithParent(Node& node, bool resizable);
        [[nodiscard]] static bool isResizableWithParent(const Node& node);
        [[nodiscard]] std::string_view getTypeSelector() const override { return "SplitPane"; }

    protected:
        [[nodiscard]] SkinPtr createDefaultSkin() override;

    private:
        collections::ObservableList<NodePtr> items_;
        collections::ObservableList<std::shared_ptr<Divider>> dividers_;
        css::StyleableProperty<geometry::Orientation> orientation_;
    };
}
