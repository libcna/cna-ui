// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/scene/control/Cell.hpp"
#include "CNAUI/scene/control/skin/LabeledSkinBase.hpp"

namespace cnaui::scene::control::skin
{
    /// Skin of cells. Mouse events go on to the list or table.
    template <typename C>
    class CellSkinBase : public LabeledSkinBase<C>
    {
    public:
        explicit CellSkinBase(C& control) : LabeledSkinBase<C>(control) { this->consumeMouseEvents(false); }
    };
}
