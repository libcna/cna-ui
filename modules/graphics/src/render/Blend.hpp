// SPDX-License-Identifier: MIT
#pragma once

#include <algorithm>
#include <array>
#include <cmath>

#include "CNAUI/scene/effect/BlendMode.hpp"

namespace cnaui::detail
{
    /// One color channel of the blending function, for opaque colors. Values are from 0 to 1.
    inline float blendChannel(scene::effect::BlendMode mode, float top, float bottom)
    {
        using scene::effect::BlendMode;
        switch (mode)
        {
        case BlendMode::ADD: return std::min(1.0f, top + bottom);
        case BlendMode::MULTIPLY: return top * bottom;
        case BlendMode::SCREEN: return top + bottom - top * bottom;
        case BlendMode::OVERLAY: return blendChannel(BlendMode::HARD_LIGHT, bottom, top);
        case BlendMode::DARKEN: return std::min(top, bottom);
        case BlendMode::LIGHTEN: return std::max(top, bottom);
        case BlendMode::COLOR_DODGE: return bottom <= 0 ? 0 : top >= 1 ? 1 : std::min(1.0f, bottom / (1 - top));
        case BlendMode::COLOR_BURN: return bottom >= 1 ? 1 : top <= 0 ? 0 : 1 - std::min(1.0f, (1 - bottom) / top);
        case BlendMode::HARD_LIGHT: return top <= 0.5f ? 2 * top * bottom : 1 - 2 * (1 - top) * (1 - bottom);
        case BlendMode::SOFT_LIGHT:
        {
            if (top <= 0.5f)
                return bottom - (1 - 2 * top) * bottom * (1 - bottom);
            const float d = bottom <= 0.25f ? ((16 * bottom - 12) * bottom + 4) * bottom : std::sqrt(bottom);
            return bottom + (2 * top - 1) * (d - bottom);
        }
        case BlendMode::DIFFERENCE: return std::abs(top - bottom);
        case BlendMode::EXCLUSION: return top + bottom - 2 * top * bottom;
        default: return top;
        }
    }

    /// Red, green, blue and opacity, premultiplied, from 0 to 1.
    inline std::array<float, 4> blendColors(scene::effect::BlendMode mode, const std::array<float, 4>& t, const std::array<float, 4>& b)
    {
        using scene::effect::BlendMode;
        const float at = t[3], ab = b[3];
        std::array<float, 4> result;
        result[3] = mode == BlendMode::SRC_ATOP ? ab : at + ab - at * ab;
        for (std::size_t i = 0; i < 3; ++i)
            if (mode == BlendMode::SRC_ATOP)
                result[i] = t[i] * ab + b[i] * (1 - at);
            else if (mode == BlendMode::SRC_OVER)
                result[i] = t[i] + b[i] * (1 - at);
            else if (mode >= BlendMode::RED)
                result[i] = static_cast<std::size_t>(mode) - static_cast<std::size_t>(BlendMode::RED) == i ? t[i] + b[i] * (1 - at) : b[i];
            else
                result[i] = t[i] * (1 - ab) + b[i] * (1 - at) + (at > 0 && ab > 0 ? at * ab * blendChannel(mode, t[i] / at, b[i] / ab) : 0);
        return result;
    }
}
