// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/collections/ObservableFloatArray.hpp"
#include "CNAUI/collections/ObservableIntegerArray.hpp"
#include "CNAUI/css/StyleableProperty.hpp"
#include "CNAUI/detail/PropertyMacros.hpp"
#include "CNAUI/scene/shape/Mesh.hpp"
#include "CNAUI/scene/shape/ObservableFaceArray.hpp"
#include "CNAUI/scene/shape/VertexFormat.hpp"

namespace cnaui::scene::shape
{
    /// A mesh of triangles: points (x, y, z), normals (x, y, z), texture coordinates (u, v) and faces whose corners
    /// refer to them by index, as its vertex format says. A face with an index outside its array is not drawn. Without
    /// normals, the normal of a corner is that of its face, averaged with the faces at the same point whose smoothing
    /// groups share a bit with its own; without smoothing groups every face is smooth with every other. A face turned
    /// the other way, as the back of a two-sided face, is not averaged in.
    class TriangleMesh : public Mesh
    {
    public:
        TriangleMesh() : TriangleMesh(VertexFormat::POINT_TEXCOORD) {}
        explicit TriangleMesh(VertexFormat format);

        CNAUI_PROPERTY(VertexFormat, VertexFormat, vertexFormat)
        [[nodiscard]] int getPointElementSize() const { return 3; }
        [[nodiscard]] int getNormalElementSize() const { return 3; }
        [[nodiscard]] int getTexCoordElementSize() const { return 2; }
        /// The indices of a face: three corners of the vertex format.
        [[nodiscard]] int getFaceElementSize() const { return 3 * getVertexFormat().getVertexIndexSize(); }
        [[nodiscard]] collections::ObservableFloatArray& getPoints() { return points_; }
        [[nodiscard]] const collections::ObservableFloatArray& getPoints() const { return points_; }
        [[nodiscard]] collections::ObservableFloatArray& getNormals() { return normals_; }
        [[nodiscard]] const collections::ObservableFloatArray& getNormals() const { return normals_; }
        [[nodiscard]] collections::ObservableFloatArray& getTexCoords() { return texCoords_; }
        [[nodiscard]] const collections::ObservableFloatArray& getTexCoords() const { return texCoords_; }
        [[nodiscard]] ObservableFaceArray& getFaces() { return faces_; }
        [[nodiscard]] const ObservableFaceArray& getFaces() const { return faces_; }
        [[nodiscard]] collections::ObservableIntegerArray& getFaceSmoothingGroups() { return faceSmoothingGroups_; }
        [[nodiscard]] const collections::ObservableIntegerArray& getFaceSmoothingGroups() const { return faceSmoothingGroups_; }

        [[nodiscard]] const detail::MeshGeometry& geometry() const override;
        [[nodiscard]] geometry::Bounds bounds() const override;

    private:
        void changed();
        css::OwnedProperty<VertexFormat> vertexFormat_;
        collections::ObservableFloatArray points_, normals_, texCoords_;
        ObservableFaceArray faces_;
        collections::ObservableIntegerArray faceSmoothingGroups_;
        std::vector<util::Subscription> subscriptions_;
        mutable detail::MeshGeometry geometry_;
        mutable bool dirty_ = true;
    };
}
