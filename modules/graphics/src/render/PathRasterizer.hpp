// SPDX-License-Identifier: MIT
#pragma once

#include <cstdint>
#include <vector>

#include "CNAUI/detail/render/Painter.hpp"

namespace cnaui::detail
{
    /// Antialiased coverage of polygons in the pixel rectangle at (left, top).
    [[nodiscard]] std::vector<std::uint8_t> rasterizeFill(const std::vector<Path2D::Polyline>& lines, scene::shape::FillRule rule, int left, int top,
                                                          int width, int height);
    /// The same for the outline of polygons. @p scale converts the lengths of @p style to pixels.
    [[nodiscard]] std::vector<std::uint8_t> rasterizeStroke(const std::vector<Path2D::Polyline>& lines, const StrokeStyle& style, double scale, int left,
                                                            int top, int width, int height);
    /// The outline as polygons; what is inside of any of them belongs to it. For a centered stroke.
    [[nodiscard]] std::vector<Path2D::Polyline> strokeOutline(const std::vector<Path2D::Polyline>& lines, const StrokeStyle& style);
    [[nodiscard]] std::vector<Path2D::Polyline> applyDashes(const std::vector<Path2D::Polyline>& lines, const std::vector<double>& dashes, double offset);
}
