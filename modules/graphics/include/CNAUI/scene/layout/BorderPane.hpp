// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/scene/layout/Pane.hpp"

namespace cnaui::scene::layout
{
    /// Up to five children: top and bottom over the whole width, left and right between them, and
    /// the center in the rest.
    class BorderPane : public Pane
    {
    public:
        BorderPane();
        explicit BorderPane(NodePtr center) : BorderPane() { setCenter(std::move(center)); }
        BorderPane(NodePtr center, NodePtr top, NodePtr right, NodePtr bottom, NodePtr left);
        ~BorderPane() override;
        CNAUI_PROPERTY(NodePtr, Center, center)
        CNAUI_PROPERTY(NodePtr, Top, top)
        CNAUI_PROPERTY(NodePtr, Right, right)
        CNAUI_PROPERTY(NodePtr, Bottom, bottom)
        CNAUI_PROPERTY(NodePtr, Left, left)
        static void setAlignment(NodeRef child, std::optional<geometry::Pos> alignment);
        [[nodiscard]] static std::optional<geometry::Pos> getAlignment(NodeRef child);
        static void setMargin(NodeRef child, std::optional<geometry::Insets> margin);
        [[nodiscard]] static std::optional<geometry::Insets> getMargin(NodeRef child);
        static void clearConstraints(NodeRef child);
        [[nodiscard]] std::string_view getTypeSelector() const override { return "BorderPane"; }
        [[nodiscard]] std::optional<geometry::Orientation> getContentBias() const override;

    protected:
        [[nodiscard]] double computeMinWidth(double height) const override { return widthOf(height, true); }
        [[nodiscard]] double computeMinHeight(double width) const override { return heightOf(width, true); }
        [[nodiscard]] double computePrefWidth(double height) const override { return widthOf(height, false); }
        [[nodiscard]] double computePrefHeight(double width) const override { return heightOf(width, false); }
        void layoutChildren() override;
        void childrenChanged() override;

    private:
        /// Puts the node into the children and takes the previous one out.
        class Place final : public beans::property::Property<NodePtr>
        {
        public:
            Place(BorderPane& pane, std::string_view name) : Property(&pane, name), pane_(pane) {}
            [[nodiscard]] Node* node() const { return get() && get()->isManaged() ? get().get() : nullptr; }

        protected:
            void invalidated() override;

        private:
            BorderPane& pane_;
            NodePtr current_;
        };
        [[nodiscard]] double widthOf(double height, bool minimum) const;
        [[nodiscard]] double heightOf(double width, bool minimum) const;
        Place center_, top_, right_, bottom_, left_;
        bool replacing_ = false;
    };
}
