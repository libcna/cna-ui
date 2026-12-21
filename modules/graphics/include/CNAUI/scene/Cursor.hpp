// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/css/StyleConverter.hpp"

namespace cnaui::scene
{
    /// Shape of the mouse pointer. DEFAULT leaves the choice to the parent.
    enum class Cursor { DEFAULT, CROSSHAIR, TEXT, WAIT, SW_RESIZE, SE_RESIZE, NW_RESIZE, NE_RESIZE, N_RESIZE, S_RESIZE, W_RESIZE, E_RESIZE, OPEN_HAND, CLOSED_HAND, HAND, MOVE, DISAPPEAR, H_RESIZE, V_RESIZE, NONE };
}
namespace cnaui::css
{
    CNAUI_STYLE_ENUM(scene::Cursor, {"default", E::DEFAULT}, {"null", E::DEFAULT}, {"crosshair", E::CROSSHAIR}, {"text", E::TEXT}, {"wait", E::WAIT}, {"sw-resize", E::SW_RESIZE},
                     {"se-resize", E::SE_RESIZE}, {"nw-resize", E::NW_RESIZE}, {"ne-resize", E::NE_RESIZE}, {"n-resize", E::N_RESIZE}, {"s-resize", E::S_RESIZE}, {"w-resize", E::W_RESIZE},
                     {"e-resize", E::E_RESIZE}, {"open-hand", E::OPEN_HAND}, {"closed-hand", E::CLOSED_HAND}, {"hand", E::HAND}, {"move", E::MOVE}, {"disappear", E::DISAPPEAR},
                     {"h-resize", E::H_RESIZE}, {"v-resize", E::V_RESIZE}, {"none", E::NONE})
}
