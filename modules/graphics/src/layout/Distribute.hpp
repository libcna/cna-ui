// SPDX-License-Identifier: MIT
#pragma once

#include <algorithm>
#include <cmath>
#include <vector>

namespace cnaui::scene::layout
{
    /// Adds @p extra (negative: takes it away) to the sizes at @p indices in equal whole-pixel
    /// shares, never beyond limit(index). Returns what is left over.
    template <typename Limit>
    double distribute(std::vector<double>& sizes, std::vector<std::size_t> indices, double extra, Limit limit)
    {
        while (std::abs(extra) >= 1 && !indices.empty())
        {
            double portion = std::trunc(extra / static_cast<double>(indices.size()));
            if (portion == 0)
                portion = extra > 0 ? 1 : -1;
            std::vector<std::size_t> open;
            for (const std::size_t i : indices)
            {
                if (std::abs(extra) < 1)
                    break;
                const double room = limit(i) - sizes[i];
                const double change = extra > 0 ? std::clamp(room, 0.0, portion) : std::clamp(room, portion, 0.0);
                sizes[i] += change;
                extra -= change;
                if (change == portion)
                    open.push_back(i);
            }
            indices = std::move(open);
        }
        return extra;
    }
}
