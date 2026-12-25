// SPDX-License-Identifier: MIT
#pragma once

#include <memory>

#include "CNAUI/scene/shape/Shape3D.hpp"

namespace cnaui::scene::shape
{
    /// A cylinder around the y axis through its origin, divided as JavaFX 21 divides it (MeshShapeLab): as many sides
    /// as divisions, at least 3, a corner at the back. A texture wraps around the side as around a Sphere and lies flat
    /// on the ends (TexCoordLab).
    class Cylinder : public Shape3D
    {
    public:
        static constexpr int DEFAULT_DIVISIONS = 64;
        Cylinder() : Cylinder(1.0, 2.0) {}
        Cylinder(double radius, double height) : Cylinder(radius, height, DEFAULT_DIVISIONS) {}
        /// Fewer than three divisions count as three.
        Cylinder(double radius, double height, int divisions);

        CNAUI_PROPERTY(double, Radius, radius)
        CNAUI_PROPERTY(double, Height, height)
        [[nodiscard]] int getDivisions() const { return divisions_; }
        [[nodiscard]] std::string_view getTypeSelector() const override { return "Cylinder"; }
        [[nodiscard]] const detail::MeshGeometry* meshGeometry() const override;
        /// @internal A cylinder is picked as a cylinder: v grows evenly along the side, the ends are flat (PickLab).
        [[nodiscard]] std::optional<Intersection> intersect(geometry::Point3D origin, geometry::Point3D direction) const override;

    protected:
        [[nodiscard]] std::shared_ptr<const void> geometryOwner() const override { return geometry_; }
        [[nodiscard]] Bounds computeLayoutBounds() const override;

    private:
        css::OwnedProperty<double> radius_, height_;
        int divisions_;
        mutable std::shared_ptr<const detail::MeshGeometry> geometry_; ///< shared by equal shapes
        mutable bool dirty_ = true;
    };
}
