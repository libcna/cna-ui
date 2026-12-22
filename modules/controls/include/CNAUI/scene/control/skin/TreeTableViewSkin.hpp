// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/detail/SkinWithParts.hpp"
#include "CNAUI/scene/control/TreeTableView.hpp"

namespace cnaui::scene::control::skin
{
    template <typename T>
    class TreeTableViewSkin : public cnaui::detail::PublicSkin<TreeTableView<T>>
    {
    public:
        explicit TreeTableViewSkin(TreeTableView<T>& control)
            : cnaui::detail::PublicSkin<TreeTableView<T>>(control, [&control] { return std::make_shared<cnaui::detail::TableSkin>(control); })
        {
        }
        [[nodiscard]] int getItemCount() const { return this->getSkinnable().getExpandedItemCount(); }
    };
}
