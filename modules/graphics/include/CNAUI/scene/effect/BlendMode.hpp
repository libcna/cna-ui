// SPDX-License-Identifier: MIT
#pragma once

namespace cnaui::scene::effect
{
    /// How the colors of something are combined with those behind it.
    enum class BlendMode
    {
        SRC_OVER, SRC_ATOP, ADD, MULTIPLY, SCREEN, OVERLAY, DARKEN, LIGHTEN, COLOR_DODGE, COLOR_BURN, HARD_LIGHT, SOFT_LIGHT, DIFFERENCE, EXCLUSION, RED, GREEN, BLUE
    };
}
