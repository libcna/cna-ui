// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/detail/SkinWithParts.hpp"
#include "CNAUI/scene/control/ScrollBar.hpp"
#include "CNAUI/scene/control/ScrollPane.hpp"

namespace cnaui::scene::control::skin
{
    /// The skin of a ScrollPane. Derive from it to change the layout or to add nodes.
    class ScrollPaneSkin : public cnaui::detail::PublicSkin<ScrollPane>
    {
    public:
        explicit ScrollPaneSkin(ScrollPane& control);
        [[nodiscard]] ScrollBar& getHorizontalScrollBar() const;
        [[nodiscard]] ScrollBar& getVerticalScrollBar() const;
    };
}
