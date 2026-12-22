// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/detail/SkinWithParts.hpp"
#include "CNAUI/scene/control/RadioButton.hpp"

namespace cnaui::scene::control::skin
{
    /// The skin of a RadioButton. Derive from it to change the layout or to add nodes.
    class RadioButtonSkin : public cnaui::detail::PublicSkin<RadioButton>
    {
    public:
        explicit RadioButtonSkin(RadioButton& control);
    };
}
