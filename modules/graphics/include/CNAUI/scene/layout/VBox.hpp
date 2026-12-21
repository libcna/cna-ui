// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/scene/layout/HBox.hpp"

namespace cnaui::scene::layout
{
    /// Children in a column.
    class VBox : public detail_layout::LinePane
    {
    public:
        VBox() : LinePane(false, "fillWidth", "-fx-fill-width") {} // leaves the spacing to style sheets
        explicit VBox(double spacing) : LinePane(false, "fillWidth", "-fx-fill-width") { setSpacing(spacing); }
        template <typename... Children>
            requires(sizeof...(Children) >= 1 && (std::convertible_to<Children, NodePtr> && ...))
        explicit VBox(double spacing, Children... children) : VBox(spacing)
        {
            getChildren().addAll(std::vector<NodePtr>{std::move(children)...});
        }
        CNAUI_PANE_CONSTRUCTORS(VBox)
        /// Whether resizable children become as wide as the column.
        CNAUI_BOOL_PROPERTY(FillWidth, fill)
        [[nodiscard]] beans::property::Property<bool>& fillWidthProperty() { return fill_; }

        /// Whether @p child takes part of the free height.
        static void setVgrow(NodeRef child, std::optional<Priority> priority);
        [[nodiscard]] static std::optional<Priority> getVgrow(NodeRef child);
        static void setMargin(NodeRef child, std::optional<geometry::Insets> margin);
        [[nodiscard]] static std::optional<geometry::Insets> getMargin(NodeRef child);
        static void clearConstraints(NodeRef child);
    };
}
