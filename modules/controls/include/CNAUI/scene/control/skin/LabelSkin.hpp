// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/detail/SkinWithParts.hpp"
#include "CNAUI/scene/control/Label.hpp"

namespace cnaui::scene::control::skin
{
    /// The skin of a Label. Derive from it to change the layout or to add nodes.
    class LabelSkin : public cnaui::detail::PublicSkin<Label>
    {
    public:
        explicit LabelSkin(Label& control);
    };
}
