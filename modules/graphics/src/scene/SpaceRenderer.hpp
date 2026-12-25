// SPDX-License-Identifier: MIT
#pragma once

#include <optional>

#include "CNAUI/scene/Camera.hpp"
#include "CNAUI/scene/Parent.hpp"

namespace cnaui::scene
{
    /// Draws a scene or sub-scene through its camera, with its depth buffer: decision 18. What lies in one plane, a node
    /// whose descendants all stay in the plane of the node and a node with an effect or a clip (which JavaFX also draws
    /// flat), is painted into a picture in the coordinates of the node, and the picture is drawn in space as a
    /// rectangle, as the camera sees it; a parent with children out of its plane is gone through.
    class SpaceRenderer
    {
    public:
        /// Whether a scene with this camera and depth buffer is drawn through them; otherwise it is drawn flat, which
        /// is the same for a parallel camera without a depth buffer (but for what is too near or too far).
        [[nodiscard]] static bool needed(const Camera* camera, bool depthBuffer);
        /// Draws @p root, seen through @p camera, in the area of width × height at the origin of the painter.
        static void render(detail::Painter& painter, const Node& root, const Camera* camera, double width, double height, bool depthBuffer, bool smooth = false);

        /// What is under a point of the view, as JavaFX 21 picks (tools/javafx-probes/PickLab): along the ray through
        /// the point, the nearest of all, whatever their order and the depth buffer.
        struct Hit
        {
            Node* node = nullptr;
            geometry::Point3D local;   ///< in the coordinates of the node; of the scene when nothing is hit
            geometry::Point3D inScene; ///< where the ray meets it; the plane z = 0 of the scene when nothing is hit
            double distance = 0;       ///< from the eye
            int face = -1;
            std::optional<geometry::Point2D> texCoord;
        };
        /// Whether what is at @p root is picked along rays: when it is drawn through its camera or has anything out of
        /// its plane.
        [[nodiscard]] static bool picksInSpace(const Node& root, const Camera* camera, bool depthBuffer);
        [[nodiscard]] static Hit pick(Node& root, const Camera* camera, double width, double height, geometry::Point2D at);

    private:
        struct Context;
        struct Ray;
        static void pickVisit(Node& node, const transform::Matrix& toParentScene, const Ray& ray, Hit& best, const Node& root);
        /// @param depthTested whether the parent is depth-tested: what a node with DepthTest::INHERIT is
        static void visit(const Node& node, const transform::Matrix& toParentScene, Context& context, bool depthTested);
    };
}
