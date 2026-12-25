// SPDX-License-Identifier: MIT
#include "SpaceRenderer.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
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
        template <typename Context, typename Paint>
        void drawFlat(const Bounds& bounds, const Matrix& toScene, Context& context, bool depth, const Paint& paint)
        {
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
            const auto picture = context.painter.paintImage(width, height, toImage, paint);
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
            return drawFlat(node.getBoundsInLocal(), toScene, context, depth, [&node](detail::Painter& p) { node.renderInPlace(p); });
        const detail::Painter::Scope scope(context.painter);
        context.painter.multiplyOpacity(node.getOpacity());
        // Its own background and border lie in its plane under its children, as in JavaFX (the audit of 2026-12-25: a
        // Pane with a blue background keeps it when a Box is added), and grid lines over them.
        const bool own = parent->paintsItself();
        if (own)
            drawFlat(parent->getLayoutBounds(), toScene, context, depth, [parent](detail::Painter& p) { parent->paintUnder(p); });
        for (const Node* child : parent->paintOrder())
            visit(*child, toScene, context, depthTested);
        if (own)
            drawFlat(parent->getLayoutBounds(), toScene, context, depth, [parent](detail::Painter& p) { parent->paintOver(p); });
    }

    void SpaceRenderer::render(detail::Painter& painter, const Node& root, const Camera* camera, double width, double height, bool depthBuffer, bool smooth)
    {
        Context context{painter, detail::projectionFor(camera, width, height), 0, depthBuffer, detail::eyeOf(camera, width, height), shape::Shape3D::lightsBelow(root)};
        context.view = painter.addView(context.projection.matrix, Bounds(0, 0, width, height), smooth);
        visit(root, Matrix(), context, true);
    }

    struct SpaceRenderer::Ray
    {
        geometry::Point3D origin, direction, eye;
    };

    bool SpaceRenderer::picksInSpace(const Node& root, const Camera* camera, bool depthBuffer) { return needed(camera, depthBuffer) || !flat(root); }

    void SpaceRenderer::pickVisit(Node& node, const Matrix& toParentScene, const Ray& ray, Hit& best, const Node& root)
    {
        if (!node.isVisible() || node.isMouseTransparent())
            return;
        const Matrix toScene = toParentScene * node.getLocalToParentTransform();
        auto* parent = dynamic_cast<Parent*>(&node);
        auto* shape = dynamic_cast<shape::Shape3D*>(&node);
        // A parent with children in space is picked in its own plane where it paints itself (the audit of 2026-12-25:
        // OpenJFX picks a Pane with a background where its Box is not), before its children, which win where as near.
        const bool deep = parent != nullptr && shape == nullptr && !flat(node);
        if (deep)
        {
            if ((parent->paintsItself() || node.isPickOnBounds()) && toScene.determinant() != 0)
            {
                const Matrix toLocal = toScene.createInverse();
                const geometry::Point3D o = toLocal.transform(ray.origin), d = toLocal.deltaTransform(ray.direction);
                const double t = std::abs(d.getZ()) < 1e-12 ? -1 : -o.getZ() / d.getZ();
                const geometry::Point3D local(o.getX() + d.getX() * t, o.getY() + d.getY() * t, 0);
                if (t >= 0 && t <= 1 && node.Node::pickLocal(geometry::Point2D(local.getX(), local.getY())) == &node)
                {
                    const geometry::Point3D inScene = toScene.transform(local);
                    if (const double distance = inScene.distance(ray.eye); distance <= best.distance)
                        best = {&node, local, inScene, distance, -1, std::nullopt};
                }
            }
            for (Node* child : parent->paintOrder())
                pickVisit(*child, toScene, ray, best, root);
            return;
        }
        if (toScene.determinant() == 0)
            return;
        const Matrix toLocal = toScene.createInverse();
        const geometry::Point3D o = toLocal.transform(ray.origin), d = toLocal.deltaTransform(ray.direction);
        // Later in the order of painting wins where two are as near, as the one in front of the other in a plane.
        const auto offer = [&](Node* found, geometry::Point3D local, geometry::Point3D inScene, int face, std::optional<geometry::Point2D> texCoord) {
            const double distance = inScene.distance(ray.eye);
            if (distance <= best.distance)
                best = {found, local, inScene, distance, face, texCoord};
        };
        // The ray runs from the near clipping plane (0) to the far one (1): what lies beyond is not seen, nor picked,
        // as in JavaFX (the audit of 2026-12-25: a Box beyond farClip leaves the Pane below it to be picked).
        const auto seen = [&](geometry::Point3D local) {
            const double along = (local.getX() - o.getX()) * d.getX() + (local.getY() - o.getY()) * d.getY() + (local.getZ() - o.getZ()) * d.getZ();
            const double length = d.getX() * d.getX() + d.getY() * d.getY() + d.getZ() * d.getZ();
            return length > 0 && along >= 0 && along <= length;
        };
        if (shape != nullptr)
        {
            if (const auto hit = shape->intersect(o, d); hit && seen(hit->point))
                offer(shape, hit->point, toScene.transform(hit->point), hit->face, hit->texCoord);
            return;
        }
        // What lies in one plane: where the ray meets the plane, picked as in 2D.
        if (std::abs(d.getZ()) < 1e-12)
            return;
        const double t = -o.getZ() / d.getZ();
        if (t < 0 || t > 1)
            return;
        const geometry::Point2D q(o.getX() + d.getX() * t, o.getY() + d.getY() * t);
        Node* found = node.pickLocal(q);
        if (found == nullptr)
            return;
        const geometry::Point3D inScene = toScene.transform(geometry::Point3D(q.getX(), q.getY(), 0));
        geometry::Point3D local(q.getX(), q.getY(), 0);
        if (found != &node)
        {
            const Node* top = found;
            while (top->getParent() != nullptr)
                top = top->getParent();
            const Matrix where = found->getLocalToSceneTransform(); // up to the root of its scene or sub-scene
            if (top == &root && where.determinant() != 0)
                local = where.createInverse().transform(inScene);
        }
        offer(found, local, inScene, -1, std::nullopt);
    }

    SpaceRenderer::Hit SpaceRenderer::pick(Node& root, const Camera* camera, double width, double height, geometry::Point2D at)
    {
        Hit best;
        const auto projection = detail::projectionFor(camera, width, height);
        const auto inverse = projection.matrix.inverse();
        if (!inverse)
            return best;
        const auto unproject = [&](double depth) {
            const auto h = inverse->transform(at.getX(), at.getY(), depth, 1);
            return geometry::Point3D(h[0] / h[3], h[1] / h[3], h[2] / h[3]);
        };
        const geometry::Point3D nearest = unproject(0), farthest = unproject(1);
        const Ray ray{nearest, farthest.subtract(nearest), detail::eyeOf(camera, width, height).position};
        best.distance = std::numeric_limits<double>::infinity();
        pickVisit(root, Matrix(), ray, best, root);
        if (best.node == nullptr)
        {
            // Nothing: the point where the ray meets the plane z = 0 of the scene (PickLab).
            const double dz = ray.direction.getZ();
            best.inScene = dz != 0 ? ray.origin.add(ray.direction.multiply(-ray.origin.getZ() / dz)) : ray.origin;
            best.local = best.inScene;
            best.distance = best.inScene.distance(ray.eye);
        }
        return best;
    }
}
