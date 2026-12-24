// SPDX-License-Identifier: MIT
#pragma once

namespace cnaui::scene::shape
{
    /// How a Shape3D is drawn: its edges as lines a pixel wide, or its faces filled.
    enum class DrawMode
    {
        LINE,
        FILL,
    };
}
