// SPDX-License-Identifier: MIT
#pragma once

namespace cnaui::geometry
{
    enum class HPos { LEFT, CENTER, RIGHT };
    enum class VPos { TOP, CENTER, BASELINE, BOTTOM };
    enum class Orientation { HORIZONTAL, VERTICAL };
    enum class Side { TOP, BOTTOM, LEFT, RIGHT };
    enum class HorizontalDirection { LEFT, RIGHT };
    enum class VerticalDirection { UP, DOWN };

    /// JavaFX: side.isHorizontal(). The top and the bottom side are horizontal.
    [[nodiscard]] constexpr bool isHorizontal(Side side) { return side == Side::TOP || side == Side::BOTTOM; }
    [[nodiscard]] constexpr bool isVertical(Side side) { return !isHorizontal(side); }

    /// A combination of a vertical and a horizontal position.
    enum class Pos
    {
        TOP_LEFT, TOP_CENTER, TOP_RIGHT,
        CENTER_LEFT, CENTER, CENTER_RIGHT,
        BOTTOM_LEFT, BOTTOM_CENTER, BOTTOM_RIGHT,
        BASELINE_LEFT, BASELINE_CENTER, BASELINE_RIGHT
    };

    [[nodiscard]] constexpr HPos getHpos(Pos pos) { return static_cast<HPos>(static_cast<int>(pos) % 3); }
    [[nodiscard]] constexpr VPos getVpos(Pos pos)
    {
        constexpr VPos rows[] = {VPos::TOP, VPos::CENTER, VPos::BOTTOM, VPos::BASELINE};
        return rows[static_cast<int>(pos) / 3];
    }
}
