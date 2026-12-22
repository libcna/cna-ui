// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/detail/SkinWithParts.hpp"
#include "CNAUI/scene/control/Pagination.hpp"

namespace cnaui::scene::control::skin
{
    /// The skin of a Pagination. Derive from it to change the layout or to add nodes.
    class PaginationSkin : public cnaui::detail::PublicSkin<Pagination>
    {
    public:
        explicit PaginationSkin(Pagination& control);
    };
}
