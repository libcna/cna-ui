// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/detail/SkinWithParts.hpp"
#include "CNAUI/scene/control/ToolBar.hpp"

namespace cnaui::scene::control::skin
{
    /// The skin of a ToolBar. Derive from it to change the layout or to add nodes.
    class ToolBarSkin : public cnaui::detail::PublicSkin<ToolBar>
    {
    public:
        explicit ToolBarSkin(ToolBar& control);
    };
}
