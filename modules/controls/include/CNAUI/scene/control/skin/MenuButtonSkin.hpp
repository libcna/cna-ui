// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/detail/SkinWithParts.hpp"
#include "CNAUI/scene/control/MenuButton.hpp"

namespace cnaui::scene::control::skin
{
    /// The skin of a MenuButton. Derive from it to change the layout or to add nodes.
    class MenuButtonSkin : public cnaui::detail::PublicSkin<MenuButton>
    {
    public:
        explicit MenuButtonSkin(MenuButton& control);
    };
}
