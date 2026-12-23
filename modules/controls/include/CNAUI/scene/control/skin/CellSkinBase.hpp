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
        /// The size of the cell that a style sheet asks for with `-fx-cell-size`: the height of a cell of a vertical list
        /// and of the row of a table, the width of a cell of a horizontal list. 24 unless a style sheet says otherwise.
        [[nodiscard]] beans::property::ReadOnlyProperty<double>& cellSizeProperty() { return this->getSkinnable().cellSizeOfSkin(); }
        [[nodiscard]] double getCellSize() const { return std::as_const(this->getSkinnable()).cellSizeOfSkin(); }
    };
}
