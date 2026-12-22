// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/detail/SkinWithParts.hpp"
#include "CNAUI/scene/control/TreeTableView.hpp"

namespace cnaui::scene::control::skin
{
    template <typename S, typename T>
    class TreeTableCellSkin : public cnaui::detail::PublicSkin<TreeTableCell<S, T>>
    {
    public:
        explicit TreeTableCellSkin(TreeTableCell<S, T>& control)
            : cnaui::detail::PublicSkin<TreeTableCell<S, T>>(control, [&control] { return std::make_shared<cnaui::detail::TableCellSkin>(control); })
        {
        }
        [[nodiscard]] const auto& tableColumnProperty() const { return this->getSkinnable().tableColumnProperty(); }
        [[nodiscard]] auto getTableColumn() const { return this->getSkinnable().getTableColumn(); }
    };
}
