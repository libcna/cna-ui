// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/scene/control/Hyperlink.hpp"
#include "CNAUI/scene/control/skin/ButtonSkin.hpp"

namespace cnaui::scene::control::skin
{
    class HyperlinkSkin : public ButtonSkin
    {
    public:
        explicit HyperlinkSkin(Hyperlink& control) : ButtonSkin(control) {}
        [[nodiscard]] Hyperlink& getSkinnable() const { return static_cast<Hyperlink&>(control()); }
    };
}
