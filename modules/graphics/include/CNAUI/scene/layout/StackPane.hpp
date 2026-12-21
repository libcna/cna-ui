// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/scene/layout/Pane.hpp"

namespace cnaui::scene::layout
{
    /// Children on top of each other, each as large as the pane if it can be.
    class StackPane : public Pane
    {
    public:
        StackPane();
        CNAUI_PANE_CONSTRUCTORS(StackPane)
        CNAUI_PROPERTY(geometry::Pos, Alignment, alignment)
        static void setAlignment(NodeRef child, std::optional<geometry::Pos> alignment);
        [[nodiscard]] static std::optional<geometry::Pos> getAlignment(NodeRef child);
        static void setMargin(NodeRef child, std::optional<geometry::Insets> margin);
        [[nodiscard]] static std::optional<geometry::Insets> getMargin(NodeRef child);
        static void clearConstraints(NodeRef child);
        [[nodiscard]] std::optional<geometry::Orientation> getContentBias() const override;

    protected:
        [[nodiscard]] double computeMinWidth(double height) const override;
        [[nodiscard]] double computeMinHeight(double width) const override;
        [[nodiscard]] double computePrefWidth(double height) const override;
        [[nodiscard]] double computePrefHeight(double width) const override;
        void layoutChildren() override;

    private:
        css::StyleableProperty<geometry::Pos> alignment_;
    };
}
