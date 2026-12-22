// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/detail/SkinWithParts.hpp"
#include "CNAUI/scene/control/MenuBar.hpp"

namespace cnaui::scene::control::skin
{
    /// The skin of a MenuBar. Derive from it to change the layout or to add nodes.
    class MenuBarSkin : public cnaui::detail::PublicSkin<MenuBar>
    {
    public:
        explicit MenuBarSkin(MenuBar& control);
    };
}
