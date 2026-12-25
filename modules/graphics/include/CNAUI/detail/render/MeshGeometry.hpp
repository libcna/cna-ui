// SPDX-License-Identifier: MIT
#pragma once

#include <cstdint>
#include <vector>

namespace cnaui::detail
{
    /// A corner of a triangle of a 3D shape, in the coordinates of the shape.
    struct MeshVertex
    {
        float x, y, z;
        float nx, ny, nz; ///< the normal, of length 1
        float u, v;
    };

    /// The triangles of a 3D shape: three corners each, front faces counter-clockwise on the screen, so that the
    /// normal of a face is (b - a) × (c - a) in the coordinates of JavaFX, whose y points down.
    struct MeshGeometry
    {
        std::vector<MeshVertex> vertices;
        std::vector<std::uint32_t> triangles;
        std::vector<int> faceOf; ///< for each triangle the face of a TriangleMesh it is; empty for the other shapes
        /// Different for every content the geometry has had, in any shape: a renderer that keeps the geometry uploaded
        /// uploads it again when this moves on (decision 19).
        std::uint64_t revision = 0;
    };

    /// A revision no geometry has had before.
    [[nodiscard]] std::uint64_t nextMeshRevision();
}
