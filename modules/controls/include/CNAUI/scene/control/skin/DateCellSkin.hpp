// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/scene/control/DateCell.hpp"
#include "CNAUI/scene/control/skin/CellSkinBase.hpp"

namespace cnaui::scene::control::skin
{
    class DateCellSkin : public CellSkinBase<DateCell>
    {
    public:
        explicit DateCellSkin(DateCell& control) : CellSkinBase(control) {}
    };
}
