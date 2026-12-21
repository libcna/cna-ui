// SPDX-License-Identifier: MIT
#pragma once

#include <string_view>

#include "CNAUI/detail/render/Path2D.hpp"

namespace cnaui::detail
{
    /// Parses SVG path data. On an error the part before it is returned, as SVG viewers do.
    [[nodiscard]] Path2D parseSvgPath(std::string_view data);
}
