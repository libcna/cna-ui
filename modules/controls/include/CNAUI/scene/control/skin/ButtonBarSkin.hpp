// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/detail/SkinWithParts.hpp"
#include "CNAUI/scene/control/ButtonBar.hpp"

namespace cnaui::scene::control::skin
{
    /// The skin of a ButtonBar. Derive from it to change the layout or to add nodes.
    class ButtonBarSkin : public cnaui::detail::PublicSkin<ButtonBar>
    {
    public:
        explicit ButtonBarSkin(ButtonBar& control);
    };
}
