// SPDX-License-Identifier: MIT
#pragma once

#include <vector>

#include "CNAUI/detail/render/DrawList.hpp"
#include "CNAUI/scene/transform/Transform.hpp"

namespace cnaui::detail
{
    /// Premultiplied pixels in memory, with their place in a larger plane that is transparent elsewhere.
    struct Raster
    {
        int x = 0, y = 0, width = 0, height = 0;
        std::vector<Pixel> pixels;

        Raster() = default;
        Raster(int left, int top, int w, int h);
        [[nodiscard]] bool empty() const { return width <= 0 || height <= 0; }
        /// Transparent outside.
        [[nodiscard]] Pixel at(int px, int py) const
        {
            return px < x || py < y || px >= x + width || py >= y + height ? 0 : pixels[index(px, py)];
        }
        [[nodiscard]] Pixel& operator()(int px, int py) { return pixels[index(px, py)]; }
        /// The same pixels in another area.
        [[nodiscard]] Raster cropped(int left, int top, int w, int h) const;

    private:
        [[nodiscard]] std::size_t index(int px, int py) const
        {
            return static_cast<std::size_t>(py - y) * static_cast<std::size_t>(width) + static_cast<std::size_t>(px - x);
        }
    };

    /// Where the pixels that an effect works on come from.
    struct EffectContext
    {
        scene::transform::Matrix toPixels;  ///< from the node's coordinates: a uniform scale and a translation
        double scale = 1;            ///< its scale
        geometry::Bounds content;   ///< of the node without effects, in its own coordinates
    };
}
