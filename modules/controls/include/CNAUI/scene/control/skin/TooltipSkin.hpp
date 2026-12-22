// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/scene/control/Tooltip.hpp"

namespace cnaui::scene::control::skin
{
    /// The skin of a Tooltip: a label.
    class TooltipSkin : public PopupSkin
    {
    public:
        explicit TooltipSkin(Tooltip& control);
        [[nodiscard]] Tooltip& getSkinnable() const { return static_cast<Tooltip&>(PopupSkin::getSkinnable()); }
        [[nodiscard]] NodePtr getNode() const override { return node_; }

    private:
        NodePtr node_;
    };
}
