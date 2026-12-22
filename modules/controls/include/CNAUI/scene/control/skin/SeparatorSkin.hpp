// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/detail/SkinWithParts.hpp"
#include "CNAUI/scene/control/Separator.hpp"

namespace cnaui::scene::control::skin
{
    /// The skin of a Separator. Derive from it to change the layout or to add nodes.
    class SeparatorSkin : public cnaui::detail::PublicSkin<Separator>
    {
    public:
        explicit SeparatorSkin(Separator& control);
    };
}
