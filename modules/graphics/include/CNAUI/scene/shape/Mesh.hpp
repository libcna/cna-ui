// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/beans/Observable.hpp"
#include "CNAUI/detail/render/MeshGeometry.hpp"
#include "CNAUI/geometry/Bounds.hpp"

namespace cnaui::scene::shape
{
    /// The geometry of a MeshView. It is invalidated whenever it changes.
    class Mesh : public beans::Observable
    {
    public:
        ~Mesh() override = default;
        /// @internal The triangles to draw.
        [[nodiscard]] virtual const detail::MeshGeometry& geometry() const = 0;
        /// @internal Around all points, also those that no face uses, as in JavaFX.
        [[nodiscard]] virtual geometry::Bounds bounds() const = 0;

    protected:
        Mesh() = default;
        using Observable::fireInvalidation;
    };
}
