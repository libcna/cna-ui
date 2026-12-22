// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/detail/SkinWithParts.hpp"
#include "CNAUI/scene/control/TableView.hpp"

namespace cnaui::scene::control::skin
{
    template <typename T>
    class TableViewSkin : public cnaui::detail::PublicSkin<TableView<T>>
    {
    public:
        explicit TableViewSkin(TableView<T>& control)
            : cnaui::detail::PublicSkin<TableView<T>>(control, [&control] { return std::make_shared<cnaui::detail::TableSkin>(control); })
        {
        }
        [[nodiscard]] int getItemCount() const { return this->getSkinnable().getItems().size(); }
    };
}
