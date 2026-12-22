// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/detail/SkinWithParts.hpp"
#include "CNAUI/scene/control/TreeTableView.hpp"

namespace cnaui::scene::control::skin
{
    template <typename T>
    class TreeTableRowSkin : public cnaui::detail::PublicSkin<TreeTableRow<T>>
    {
    public:
        explicit TreeTableRowSkin(TreeTableRow<T>& control)
            : cnaui::detail::PublicSkin<TreeTableRow<T>>(control, [&control] { return std::make_shared<cnaui::detail::TableRowSkin>(control, control.getTreeTableView()); })
        {
        }
    };
}
