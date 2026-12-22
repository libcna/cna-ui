// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/detail/SkinWithParts.hpp"
#include "CNAUI/scene/control/SplitPane.hpp"

namespace cnaui::scene::control::skin
{
    /// The skin of a SplitPane. Derive from it to change the layout or to add nodes.
    class SplitPaneSkin : public cnaui::detail::PublicSkin<SplitPane>
    {
    public:
        explicit SplitPaneSkin(SplitPane& control);
    };
}
