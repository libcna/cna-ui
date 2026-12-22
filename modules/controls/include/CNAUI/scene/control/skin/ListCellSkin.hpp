// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/scene/control/ListView.hpp"
#include "CNAUI/scene/control/skin/CellSkinBase.hpp"

namespace cnaui::scene::control::skin
{
    template <typename T>
    class ListCellSkin : public CellSkinBase<ListCell<T>>
    {
    public:
        explicit ListCellSkin(ListCell<T>& control) : CellSkinBase<ListCell<T>>(control) {}
    };
}
