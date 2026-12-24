// SPDX-License-Identifier: MIT
#include "SpaceRenderer.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <optional>

#include "CNAUI/detail/render/Painter.hpp"
#include "CNAUI/detail/render/Projection.hpp"
#include "CNAUI/scene/PerspectiveCamera.hpp"
#include "CNAUI/scene/shape/Shape3D.hpp"

namespace cnaui::scene
{
    namespace
    {
        using transform::Matrix;
        using geometry::Bounds;

        /// Whether a transform keeps the plane z = 0 of the node in the plane of its parent.
        bool inPlane(const Matrix& m) { return m.getMzx() == 0 && m.getMzy() == 0 && m.getTz() == 0; }


        bool flat(const Node& node)
        {
            if (dynamic_cast<const shape::Shape3D*>(&node) != nullptr)
                return false;
            if (node.getEffect() || node.getClip())
                return true;
            const auto* parent = dynamic_cast<const Parent*>(&node);
            if (parent == nullptr)
                return true;
            for (const auto& child : parent->getChildrenUnmodifiable())
                if (child->isVisible() && (!inPlane(child->getLocalToParentTransform()) || !flat(*child)))
                    return false;
            return true;
        }
    }

    struct SpaceRenderer::Context
    {
        detail::Painter& painter;
        detail::Projection projection;
        int view;
        bool depth;
        detail::Eye eye;
        std::vector<const LightBase*> lights;
    };

    bool SpaceRenderer::needed(const Camera* camera, bool depthBuffer) { return depthBuffer || dynamic_cast<const PerspectiveCamera*>(camera) != nullptr; }

    namespace
    {
        template <typename Context>
        void drawFlat(const Node& node, const Matrix& toScene, Context& context, bool depth)
        {
            const Bounds bounds = node.getBoundsInLocal();
            if (bounds.isEmpty() || toScene.determinant() == 0)
                return;
            // As many pixels as the picture covers where it is largest, within limits.
            const std::array<geometry::Point3D, 4> corners{geometry::Point3D(bounds.getMinX(), bounds.getMinY(), 0), geometry::Point3D(bounds.getMaxX(), bounds.getMinY(), 0),
                                                           geometry::Point3D(bounds.getMaxX(), bounds.getMaxY(), 0), geometry::Point3D(bounds.getMinX(), bounds.getMaxY(), 0)};
            std::array<std::optional<geometry::Point3D>, 4> seen;
            for (std::size_t i = 0; i < 4; ++i)
                seen[i] = context.projection.project(toScene.transform(corners[i]));
            double scale = 0;
            for (std::size_t i = 0; i < 4; ++i)
            {
                const auto &a = seen[i], &b = seen[(i + 1) % 4];
                if (a && b)
                {
                    const double along = std::hypot(b->getX() - a->getX(), b->getY() - a->getY());
                    scale = std::max(scale, along / (i % 2 == 0 ? bounds.getWidth() : bounds.getHeight()));
                }
            }
            if (scale == 0)
                scale = 1;
            scale = std::clamp(scale * context.painter.deviceScale(), 1.0 / 16, 8.0);
            constexpr double limit = 4096;
            scale = std::min({scale, limit / std::max(1.0, bounds.getWidth()), limit / std::max(1.0, bounds.getHeight())});
            const Bounds area = bounds.expanded(1 / scale); // room for smooth edges
            const int width = static_cast<int>(std::ceil(area.getWidth() * scale)), height = static_cast<int>(std::ceil(area.getHeight() * scale));
            const Matrix toImage = Matrix::scaling(scale, scale) * Matrix::translation(-area.getMinX(), -area.getMinY());
            const auto picture = context.painter.paintImage(width, height, toImage, [&node](detail::Painter& p) { node.renderInPlace(p); });
            if (!picture)
                return;
            const double right = area.getMinX() + width / scale, bottom = area.getMinY() + height / scale;
            const auto corner = [&](double x, double y, float u, float v) {
                const auto p = toScene.transform(geometry::Point3D(x, y, 0));
                return detail::Vertex3D{static_cast<float>(p.getX()), static_cast<float>(p.getY()), static_cast<float>(p.getZ()), u, v, 0xffffffffU};
            };
            const detail::Vertex3D quad[] = {corner(area.getMinX(), area.getMinY(), 0, 0), corner(right, area.getMinY(), 1, 0), corner(right, bottom, 1, 1),
                                             corner(area.getMinX(), bottom, 0, 1)};
            context.painter.drawPolygon3D(picture, quad, 4, context.view, depth);
        }

    }

    void SpaceRenderer::visit(const Node& node, const Matrix& toParentScene, Context& context, bool depthTested)
    {
        if (!node.isVisible() || node.getOpacity() <= 0)
            return;
        // DISABLE: neither tested nor written, as in JavaFX (tools/javafx-probes/DepthTestLab).
        if (node.getDepthTest() != DepthTest::INHERIT)
            depthTested = node.getDepthTest() == DepthTest::ENABLE;
        const bool depth = context.depth && depthTested;
        const Matrix toScene = toParentScene * node.getLocalToParentTransform();
        if (const auto* shape = dynamic_cast<const shape::Shape3D*>(&node))
        {
            const detail::Painter::Scope scope(context.painter);
            context.painter.multiplyOpacity(node.getOpacity());
            shape::SpaceTarget target;
            target.view = context.view;
            target.toView = toScene;
            target.toScene = toScene;
            target.depthTest = depth;
            target.eye = context.eye.position;
            target.perspective = context.eye.perspective;
            target.lookDirection = context.eye.look;
            target.lights = &context.lights;
            shape->drawInSpace(context.painter, target);
            return;
        }
        const auto* parent = dynamic_cast<const Parent*>(&node);
        if (parent == nullptr || flat(node))
            return drawFlat(node, toScene, context, depth);
        const detail::Painter::Scope scope(context.painter);
        context.painter.multiplyOpacity(node.getOpacity());
        for (const Node* child : parent->paintOrder())
            visit(*child, toScene, context, depthTested);
    }

    void SpaceRenderer::render(detail::Painter& painter, const Node& root, const Camera* camera, double width, double height, bool depthBuffer)
    {
        Context context{painter, detail::projectionFor(camera, width, height), 0, depthBuffer, detail::eyeOf(camera, width, height), shape::Shape3D::lightsBelow(root)};
        context.view = painter.addView(context.projection.matrix, Bounds(0, 0, width, height));
        visit(root, Matrix(), context, true);
    }
}
