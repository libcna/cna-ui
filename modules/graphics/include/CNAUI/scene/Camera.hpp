// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/scene/Node.hpp"

namespace cnaui::scene
{
    /// Looks at a scene or sub-scene: Scene::setCamera(). A camera is a node, so that it can be moved and turned and be
    /// in the scene graph, but it shows nothing and is never picked; its bounds are a point at its origin. What is
    /// nearer than nearClip or farther than farClip is not drawn. The defaults are those of JavaFX 21
    /// (tools/javafx-probes/CameraLab).
    class Camera : public Node
    {
    public:
        CNAUI_PROPERTY(double, NearClip, nearClip)
        CNAUI_PROPERTY(double, FarClip, farClip)
        [[nodiscard]] Node* pick(Point2D) override { return nullptr; }

    protected:
        Camera() : nearClip_(this, "nearClip", 0.1, [this] { requestRepaint(); }), farClip_(this, "farClip", 100.0, [this] { requestRepaint(); }) {}
        [[nodiscard]] Bounds computeLayoutBounds() const override { return {0, 0, 0, 0}; }

    private:
        css::OwnedProperty<double> nearClip_, farClip_;
    };
}
