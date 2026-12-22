// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/detail/SkinWithParts.hpp"
#include "CNAUI/scene/control/Accordion.hpp"

namespace cnaui::scene::control::skin
{
    /// The skin of a Accordion. Derive from it to change the layout or to add nodes.
    class AccordionSkin : public cnaui::detail::PublicSkin<Accordion>
    {
    public:
        explicit AccordionSkin(Accordion& control);
    };
}
