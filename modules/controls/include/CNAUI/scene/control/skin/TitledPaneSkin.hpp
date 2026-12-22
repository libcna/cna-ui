// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/detail/SkinWithParts.hpp"
#include "CNAUI/scene/control/TitledPane.hpp"

namespace cnaui::scene::control::skin
{
    /// The skin of a TitledPane. Derive from it to change the layout or to add nodes.
    class TitledPaneSkin : public cnaui::detail::PublicSkin<TitledPane>
    {
    public:
        explicit TitledPaneSkin(TitledPane& control);
    };
}
