// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/detail/SkinWithParts.hpp"
#include "CNAUI/scene/control/Slider.hpp"

namespace cnaui::scene::control::skin
{
    /// The skin of a Slider. Derive from it to change the layout or to add nodes.
    class SliderSkin : public cnaui::detail::PublicSkin<Slider>
    {
    public:
        explicit SliderSkin(Slider& control);
    };
}
