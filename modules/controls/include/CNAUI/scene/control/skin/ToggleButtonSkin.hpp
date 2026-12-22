// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/detail/SkinWithParts.hpp"
#include "CNAUI/scene/control/ToggleButton.hpp"

namespace cnaui::scene::control::skin
{
    /// The skin of a ToggleButton. Derive from it to change the layout or to add nodes.
    class ToggleButtonSkin : public cnaui::detail::PublicSkin<ToggleButton>
    {
    public:
        explicit ToggleButtonSkin(ToggleButton& control);
    };
}
