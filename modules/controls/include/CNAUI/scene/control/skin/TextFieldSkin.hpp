// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/detail/SkinWithParts.hpp"
#include "CNAUI/scene/control/TextField.hpp"

namespace cnaui::scene::control::skin
{
    /// The skin of a TextField. Derive from it to change the layout or to add nodes.
    class TextFieldSkin : public cnaui::detail::PublicSkin<TextField>
    {
    public:
        explicit TextFieldSkin(TextField& control);
    };
}
