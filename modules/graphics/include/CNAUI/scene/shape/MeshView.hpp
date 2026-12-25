// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/scene/shape/Mesh.hpp"
#include "CNAUI/scene/shape/Shape3D.hpp"

namespace cnaui::scene::shape
{
    /// Shows a Mesh; drawn again whenever the mesh changes.
    class MeshView : public Shape3D
    {
    public:
        MeshView() : MeshView(nullptr) {}
        explicit MeshView(std::shared_ptr<Mesh> mesh);

        CNAUI_PROPERTY(std::shared_ptr<Mesh>, Mesh, mesh)
        [[nodiscard]] std::string_view getTypeSelector() const override { return "MeshView"; }
        [[nodiscard]] const detail::MeshGeometry* meshGeometry() const override;

    protected:
        [[nodiscard]] Bounds computeLayoutBounds() const override;
        [[nodiscard]] std::shared_ptr<const void> geometryOwner() const override { return getMesh(); }

    private:
        css::OwnedProperty<std::shared_ptr<Mesh>> mesh_;
        util::ScopedSubscription meshWatch_;
    };
}
