// SPDX-License-Identifier: MIT
#pragma once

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
        static void render(detail::Painter& painter, const Node& root, const Camera* camera, double width, double height, bool depthBuffer);

    private:
        struct Context;
        /// @param depthTested whether the parent is depth-tested: what a node with DepthTest::INHERIT is
        static void visit(const Node& node, const transform::Matrix& toParentScene, Context& context, bool depthTested);
    };
}
