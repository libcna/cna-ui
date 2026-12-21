// SPDX-License-Identifier: MIT
#pragma once

namespace cnaui::scene::shape
{
    enum class FillRule { NON_ZERO, EVEN_ODD };
    enum class StrokeType { INSIDE, OUTSIDE, CENTERED };
    enum class StrokeLineCap { SQUARE, BUTT, ROUND };
    enum class StrokeLineJoin { MITER, BEVEL, ROUND };
    enum class ArcType { OPEN, CHORD, ROUND };
}
