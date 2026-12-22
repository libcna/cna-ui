// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/detail/SkinWithParts.hpp"
#include "CNAUI/scene/control/ScrollBar.hpp"

namespace cnaui::scene::control::skin
{
    /// The skin of a ScrollBar. Derive from it to change the layout or to add nodes.
    class ScrollBarSkin : public cnaui::detail::PublicSkin<ScrollBar>
    {
    public:
        explicit ScrollBarSkin(ScrollBar& control);
    };
}
