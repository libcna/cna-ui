// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/detail/SkinWithParts.hpp"
#include "CNAUI/scene/control/TextArea.hpp"

namespace cnaui::scene::control::skin
{
    /// The skin of a TextArea. Derive from it to change the layout or to add nodes.
    class TextAreaSkin : public cnaui::detail::PublicSkin<TextArea>
    {
    public:
        explicit TextAreaSkin(TextArea& control);
    };
}
