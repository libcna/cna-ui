// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/scene/layout/Pane.hpp"

namespace cnaui::scene::layout
{
    /// Children at fixed distances from the edges. Anchors on opposite sides stretch the child.
    class AnchorPane : public Pane
    {
    public:
        AnchorPane() = default;
        CNAUI_PANE_CONSTRUCTORS(AnchorPane)
        static void setTopAnchor(NodeRef child, std::optional<double> distance);
        static void setRightAnchor(NodeRef child, std::optional<double> distance);
        static void setBottomAnchor(NodeRef child, std::optional<double> distance);
        static void setLeftAnchor(NodeRef child, std::optional<double> distance);
        [[nodiscard]] static std::optional<double> getTopAnchor(NodeRef child);
        [[nodiscard]] static std::optional<double> getRightAnchor(NodeRef child);
        [[nodiscard]] static std::optional<double> getBottomAnchor(NodeRef child);
        [[nodiscard]] static std::optional<double> getLeftAnchor(NodeRef child);
        static void clearConstraints(NodeRef child);

    protected:
        [[nodiscard]] double computeMinWidth(double) const override { return widthOf(true); }
        [[nodiscard]] double computeMinHeight(double) const override { return heightOf(true); }
        [[nodiscard]] double computePrefWidth(double) const override { return widthOf(false); }
        [[nodiscard]] double computePrefHeight(double) const override { return heightOf(false); }
        void layoutChildren() override;

    private:
        [[nodiscard]] double widthOf(bool minimum) const;
        [[nodiscard]] double heightOf(bool minimum) const;
    };
}
