// SPDX-License-Identifier: MIT
#pragma once

#include <memory>

#include "CNAUI/scene/shape/Shape3D.hpp"

namespace cnaui::scene::shape
{
    /// A sphere around its origin, divided as JavaFX 21 divides it (tools/javafx-probes/MeshShapeLab): as many
    /// meridians as divisions, one of them at the back, and half as many bands between the poles at -y and +y. A
    /// texture wraps around it from the back, its middle at the front, its top at -y (TexCoordLab).
    class Sphere : public Shape3D
    {
    public:
        static constexpr int DEFAULT_DIVISIONS = 64;
        Sphere() : Sphere(1.0) {}
        explicit Sphere(double radius) : Sphere(radius, DEFAULT_DIVISIONS) {}
        /// Fewer than one division count as one.
        Sphere(double radius, int divisions);

        CNAUI_PROPERTY(double, Radius, radius)
        [[nodiscard]] int getDivisions() const { return divisions_; }
        [[nodiscard]] std::string_view getTypeSelector() const override { return "Sphere"; }
        [[nodiscard]] const detail::MeshGeometry* meshGeometry() const override;
        /// @internal A sphere is picked as a sphere, its v growing evenly from -y to +y (PickLab).
        [[nodiscard]] std::optional<Intersection> intersect(geometry::Point3D origin, geometry::Point3D direction) const override;

    protected:
        [[nodiscard]] std::shared_ptr<const void> geometryOwner() const override { return geometry_; }
        [[nodiscard]] Bounds computeLayoutBounds() const override;

    private:
        css::OwnedProperty<double> radius_;
        int divisions_;
        mutable std::shared_ptr<const detail::MeshGeometry> geometry_; ///< shared by equal shapes
        mutable bool dirty_ = true;
    };
}
