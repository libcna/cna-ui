// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/detail/SkinWithParts.hpp"
#include "CNAUI/scene/control/TableView.hpp"

namespace cnaui::scene::control::skin
{
    template <typename S, typename T>
    class TableCellSkin : public cnaui::detail::PublicSkin<TableCell<S, T>>
    {
    public:
        explicit TableCellSkin(TableCell<S, T>& control)
            : cnaui::detail::PublicSkin<TableCell<S, T>>(control, [&control] { return std::make_shared<cnaui::detail::TableCellSkin>(control); })
        {
        }
        [[nodiscard]] const auto& tableColumnProperty() const { return this->getSkinnable().tableColumnProperty(); }
        [[nodiscard]] auto getTableColumn() const { return this->getSkinnable().getTableColumn(); }
    };
}
