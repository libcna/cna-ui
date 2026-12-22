// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/detail/SkinWithParts.hpp"
#include "CNAUI/scene/control/CheckBox.hpp"

namespace cnaui::scene::control::skin
{
    /// The skin of a CheckBox. Derive from it to change the layout or to add nodes.
    class CheckBoxSkin : public cnaui::detail::PublicSkin<CheckBox>
    {
    public:
        explicit CheckBoxSkin(CheckBox& control);
    };
}
