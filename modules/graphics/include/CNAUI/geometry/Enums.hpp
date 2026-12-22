// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/detail/EnumClass.hpp"

namespace cnaui::geometry
{
    enum class HPos { LEFT, CENTER, RIGHT };
    enum class VPos { TOP, CENTER, BASELINE, BOTTOM };
    enum class Orientation { HORIZONTAL, VERTICAL };
    /// Whether a node begins at the left or at the right, for languages written from right to left.
    enum class NodeOrientation { INHERIT, LEFT_TO_RIGHT, RIGHT_TO_LEFT };
    enum class HorizontalDirection { LEFT, RIGHT };
    enum class VerticalDirection { UP, DOWN };

    class Side
    {
    public:
        enum class Value { TOP, BOTTOM, LEFT, RIGHT };
        CNAUI_ENUM_CLASS(Side)
        static const Side TOP, BOTTOM, LEFT, RIGHT;
        /// The top and the bottom side are horizontal.
        [[nodiscard]] constexpr bool isHorizontal() const { return value_ == Value::TOP || value_ == Value::BOTTOM; }
        [[nodiscard]] constexpr bool isVertical() const { return !isHorizontal(); }
    };
    inline constexpr Side Side::TOP{Value::TOP}, Side::BOTTOM{Value::BOTTOM}, Side::LEFT{Value::LEFT}, Side::RIGHT{Value::RIGHT};

    /// A combination of a vertical and a horizontal position.
    class Pos
    {
    public:
        enum class Value
        {
            TOP_LEFT, TOP_CENTER, TOP_RIGHT,
            CENTER_LEFT, CENTER, CENTER_RIGHT,
            BOTTOM_LEFT, BOTTOM_CENTER, BOTTOM_RIGHT,
            BASELINE_LEFT, BASELINE_CENTER, BASELINE_RIGHT
        };
        CNAUI_ENUM_CLASS(Pos)
        static const Pos TOP_LEFT, TOP_CENTER, TOP_RIGHT, CENTER_LEFT, CENTER, CENTER_RIGHT, BOTTOM_LEFT, BOTTOM_CENTER, BOTTOM_RIGHT, BASELINE_LEFT, BASELINE_CENTER, BASELINE_RIGHT;
        [[nodiscard]] constexpr HPos getHpos() const { return static_cast<HPos>(ordinal() % 3); }
        [[nodiscard]] constexpr VPos getVpos() const
        {
            constexpr VPos rows[] = {VPos::TOP, VPos::CENTER, VPos::BOTTOM, VPos::BASELINE};
            return rows[ordinal() / 3];
        }
    };
    inline constexpr Pos Pos::TOP_LEFT{Value::TOP_LEFT}, Pos::TOP_CENTER{Value::TOP_CENTER}, Pos::TOP_RIGHT{Value::TOP_RIGHT}, Pos::CENTER_LEFT{Value::CENTER_LEFT}, Pos::CENTER{Value::CENTER}, Pos::CENTER_RIGHT{Value::CENTER_RIGHT}, Pos::BOTTOM_LEFT{Value::BOTTOM_LEFT}, Pos::BOTTOM_CENTER{Value::BOTTOM_CENTER}, Pos::BOTTOM_RIGHT{Value::BOTTOM_RIGHT}, Pos::BASELINE_LEFT{Value::BASELINE_LEFT}, Pos::BASELINE_CENTER{Value::BASELINE_CENTER}, Pos::BASELINE_RIGHT{Value::BASELINE_RIGHT};
}
