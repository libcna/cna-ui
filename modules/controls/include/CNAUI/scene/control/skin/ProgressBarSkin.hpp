// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/detail/SkinWithParts.hpp"
#include "CNAUI/scene/control/ProgressBar.hpp"

namespace cnaui::scene::control::skin
{
    /// The skin of a ProgressBar. Derive from it to change the layout or to add nodes.
    class ProgressBarSkin : public cnaui::detail::PublicSkin<ProgressBar>
    {
    public:
        explicit ProgressBarSkin(ProgressBar& control);
    };
}
