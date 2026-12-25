// SPDX-License-Identifier: MIT
#pragma once

#include <memory>
#include <optional>
#include <vector>

#include "CNAUI/detail/render/MeshGeometry.hpp"
#include "CNAUI/scene/Node.hpp"
#include "CNAUI/scene/paint/Material.hpp"
#include "CNAUI/scene/shape/CullFace.hpp"
#include "CNAUI/scene/shape/DrawMode.hpp"
#include "CNAUI/util/Subscription.hpp"

namespace cnaui::scene
{
    class LightBase;
}

namespace cnaui::scene::shape
{
    /// @internal Where a Shape3D is drawn and how it is lit.
    struct SpaceTarget
    {
        int view = -1;                 ///< of the painter
        transform::Matrix toView;      ///< from the shape to the coordinates of the view
        transform::Matrix toScene;     ///< from the shape to its scene or sub-scene, where the light is
        bool depthTest = false;
        geometry::Point3D eye;         ///< of the camera, in the scene; also where the light is when there is no light
        bool perspective = false;      ///< faces turn away from the eye; otherwise from the direction of the camera
        geometry::Point3D lookDirection{0, 0, 1};
        /// The lights of the scene or sub-scene in the order of its graph; none: the light from the eye.
        const std::vector<const LightBase*>* lights = nullptr;
    };

    /// A shape in space with a material, filled or drawn as lines, without the faces that turn away from the camera
    /// or those that turn to it. JavaFX 21's defaults (tools/javafx-probes/Shape3DLab): no material (drawn as a white
    /// PhongMaterial), FILL, BACK. Without lights in its scene a shape is lit from the eye of the camera, with no
    /// ambient light (DefaultLightLab, ParallelLightLab); see LightBase for lights. The light is computed per corner by
    /// JavaFX's formulas (LightLab), with large faces divided, and the highlight and the self-illumination map are
    /// added in further passes (decision 18). The bump map is not drawn.
    class Shape3D : public Node
    {
    public:
        CNAUI_PROPERTY(std::shared_ptr<paint::Material>, Material, material)
        CNAUI_PROPERTY(shape::DrawMode, DrawMode, drawMode)
        CNAUI_PROPERTY(shape::CullFace, CullFace, cullFace)

        /// @internal The triangles of the shape in its own coordinates; nullptr or empty when there are none.
        [[nodiscard]] virtual const detail::MeshGeometry* meshGeometry() const = 0;
        /// @internal Draws the shape in a view of the painter.
        void drawInSpace(detail::Painter& painter, const SpaceTarget& target) const;
        /// @internal Where a ray first meets the shape, in its coordinates: how far along the direction, the point, the
        /// face of a TriangleMesh (FACE_UNDEFINED for the others) and the texture coordinates.
        struct Intersection
        {
            double t;
            geometry::Point3D point;
            int face = -1;
            std::optional<geometry::Point2D> texCoord;
        };
        /// @internal As JavaFX 21 picks (tools/javafx-probes/PickLab): a mesh by its triangles that are not culled.
        [[nodiscard]] virtual std::optional<Intersection> intersect(geometry::Point3D origin, geometry::Point3D direction) const;
        /// @internal The lights at and below @p root, in the order of the graph, not into sub-scenes.
        [[nodiscard]] static std::vector<const LightBase*> lightsBelow(const Node& root);

    protected:
        Shape3D();
        /// Drawn in a scene that is drawn flat: through a parallel camera without a depth buffer.
        void paint(detail::Painter& painter) const override;
        /// The mesh changed: new bounds and a new picture.
        void meshChanged();
        /// What owns the geometry of meshGeometry(), kept alive by a draw list that refers to the geometry.
        [[nodiscard]] virtual std::shared_ptr<const void> geometryOwner() const { return weak_from_this().lock(); }

    private:
        css::OwnedProperty<std::shared_ptr<paint::Material>> material_;
        css::OwnedProperty<shape::DrawMode> drawMode_;
        css::OwnedProperty<shape::CullFace> cullFace_;
        util::ScopedSubscription materialWatch_;
    };
}
