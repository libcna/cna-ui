// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/scene/control/ContextMenu.hpp"

namespace cnaui::scene::control::skin
{
    /// The skin of a ContextMenu: the box with the items.
    class ContextMenuSkin : public PopupSkin
    {
    public:
        explicit ContextMenuSkin(ContextMenu& control);
        [[nodiscard]] ContextMenu& getSkinnable() const { return static_cast<ContextMenu&>(PopupSkin::getSkinnable()); }
        [[nodiscard]] NodePtr getNode() const override { return node_; }

    private:
        NodePtr node_;
    };
}
