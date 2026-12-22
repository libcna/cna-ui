// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/scene/input/TouchPoint.hpp"

namespace cnaui::detail
{
    /// A finger as the platform sees it.
    struct TouchInput
    {
        int id;
        scene::input::TouchPoint::State state;
        geometry::Point2D position;
    };
}
