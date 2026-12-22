// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/detail/SkinWithParts.hpp"
#include "CNAUI/scene/control/TabPane.hpp"

namespace cnaui::scene::control::skin
{
    /// The skin of a TabPane. Derive from it to change the layout or to add nodes.
    class TabPaneSkin : public cnaui::detail::PublicSkin<TabPane>
    {
    public:
        explicit TabPaneSkin(TabPane& control);
    };
}
