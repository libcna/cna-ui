// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/scene/Camera.hpp"

namespace cnaui::scene
{
    /// Looks along z without perspective: a unit is a pixel at every depth, and the origin of the scene is at its
    /// top left corner. What a scene without a camera of its own uses.
    class ParallelCamera : public Camera
    {
    public:
        ParallelCamera() = default;
        [[nodiscard]] std::string_view getTypeSelector() const override { return "ParallelCamera"; }
    };
}
