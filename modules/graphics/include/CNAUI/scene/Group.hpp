// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/scene/Parent.hpp"

namespace cnaui::scene
{
    /// Children without a layout. The group is as large as its children and cannot be resized.
    class Group : public Parent
    {
    public:
        Group() : autoSizeChildren_(this, "autoSizeChildren", true, [this] { requestLayout(); }) {}
        explicit Group(std::vector<NodePtr> children) : Group() { getChildren().addAll(std::move(children)); }
        template <typename... Children>
            requires(sizeof...(Children) >= 1 && (std::is_convertible_v<Children, NodePtr> && ...))
        explicit Group(Children... children) : Group(std::vector<NodePtr>{std::move(children)...})
        {
        }
        using Parent::getChildren;
        /// Whether resizable children get their preferred size.
        CNAUI_BOOL_PROPERTY(AutoSizeChildren, autoSizeChildren)
        [[nodiscard]] std::string_view getTypeSelector() const override { return "Group"; }
        /// As large as its children; 0 without any.
        [[nodiscard]] double minWidth(double) const override { return std::max(0.0, getLayoutBounds().getWidth()); }
        [[nodiscard]] double minHeight(double) const override { return std::max(0.0, getLayoutBounds().getHeight()); }
        [[nodiscard]] double prefWidth(double) const override { return std::max(0.0, getLayoutBounds().getWidth()); }
        [[nodiscard]] double prefHeight(double) const override { return std::max(0.0, getLayoutBounds().getHeight()); }

    protected:
        void layoutChildren() override
        {
            if (isAutoSizeChildren())
                Parent::layoutChildren();
        }

    private:
        css::OwnedProperty<bool> autoSizeChildren_;
    };
}
