// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/detail/SkinWithParts.hpp"
#include "CNAUI/scene/control/ProgressIndicator.hpp"

namespace cnaui::scene::control::skin
{
    /// The skin of a ProgressIndicator. Derive from it to change the layout or to add nodes.
    class ProgressIndicatorSkin : public cnaui::detail::PublicSkin<ProgressIndicator>
    {
    public:
        explicit ProgressIndicatorSkin(ProgressIndicator& control);
    };
}
