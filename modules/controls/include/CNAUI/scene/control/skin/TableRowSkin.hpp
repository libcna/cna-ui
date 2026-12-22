// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/detail/SkinWithParts.hpp"
#include "CNAUI/scene/control/TableView.hpp"

namespace cnaui::scene::control::skin
{
    template <typename T>
    class TableRowSkin : public cnaui::detail::PublicSkin<TableRow<T>>
    {
    public:
        explicit TableRowSkin(TableRow<T>& control)
            : cnaui::detail::PublicSkin<TableRow<T>>(control, [&control] { return std::make_shared<cnaui::detail::TableRowSkin>(control, control.getTableView()); })
        {
        }
    };
}
