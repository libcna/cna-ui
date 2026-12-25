// SPDX-License-Identifier: MIT
#pragma once

#include <memory>

#include "CNAUI/scene/shape/Shape3D.hpp"

namespace cnaui::scene::shape
{
    /// A box around its origin. Each face shows the whole of a texture, upright as seen from outside
    /// (tools/javafx-probes/TexCoordLab). A negative size leaves it empty.
    class Box : public Shape3D
    {
    public:
        /// The size of a box made without one (deprecated in JavaFX).
        static constexpr double DEFAULT_SIZE = 2;
        Box() : Box(DEFAULT_SIZE, DEFAULT_SIZE, DEFAULT_SIZE) {}
        Box(double width, double height, double depth);

        CNAUI_PROPERTY(double, Width, width)
        CNAUI_PROPERTY(double, Height, height)
        CNAUI_PROPERTY(double, Depth, depth)
        [[nodiscard]] std::string_view getTypeSelector() const override { return "Box"; }
        [[nodiscard]] const detail::MeshGeometry* meshGeometry() const override;

    protected:
        [[nodiscard]] std::shared_ptr<const void> geometryOwner() const override { return geometry_; }
        [[nodiscard]] Bounds computeLayoutBounds() const override;

    private:
        css::OwnedProperty<double> width_, height_, depth_;
        mutable std::shared_ptr<const detail::MeshGeometry> geometry_; ///< shared by equal shapes
        mutable bool dirty_ = true;
    };
}
