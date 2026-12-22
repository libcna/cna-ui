// SPDX-License-Identifier: MIT
#pragma once

#include <vector>

#include "CNAUI/detail/render/Path2D.hpp"

namespace cnaui::detail
{
    enum class AreaOperation { Union, Intersection, Difference };

    /// Polygons and the rule that says what is inside.
    struct Area
    {
        std::vector<Path2D::Polyline> lines;
        bool evenOdd = false;
    };

    /// Combines two areas. The resulting polygons do not cross each other and run around the
    /// inside in one direction and around holes in the other, so any rule fits them.
    [[nodiscard]] Area combine(const Area& a, const Area& b, AreaOperation operation);
}
