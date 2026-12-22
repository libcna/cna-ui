// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/detail/SkinWithParts.hpp"
#include "CNAUI/scene/control/ColorPicker.hpp"

namespace cnaui::scene::control::skin
{
    /// The skin of a ColorPicker. Derive from it to change the layout or to add nodes.
    class ColorPickerSkin : public cnaui::detail::PublicSkin<ColorPicker>
    {
    public:
        explicit ColorPickerSkin(ColorPicker& control);
    };
}
