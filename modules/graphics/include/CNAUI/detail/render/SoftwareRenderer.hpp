// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/detail/render/DrawList.hpp"

namespace cnaui::detail
{
    /// Draws a list into premultiplied pixels in memory, over what is there. For snapshots, which
    /// must work without a graphics device; @p pixels has width * height elements.
    void drawSoftware(const DrawList& list, std::vector<Pixel>& pixels, int width, int height);
}
