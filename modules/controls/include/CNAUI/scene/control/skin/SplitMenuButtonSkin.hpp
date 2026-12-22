// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/detail/SkinWithParts.hpp"
#include "CNAUI/scene/control/SplitMenuButton.hpp"

namespace cnaui::scene::control::skin
{
    /// The skin of a SplitMenuButton. Derive from it to change the layout or to add nodes.
    class SplitMenuButtonSkin : public cnaui::detail::PublicSkin<SplitMenuButton>
    {
    public:
        explicit SplitMenuButtonSkin(SplitMenuButton& control);
    };
}
