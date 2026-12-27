// SPDX-License-Identifier: MIT
#pragma once

#include <memory>
#include <vector>

#include "CNAUI/scene/Camera.hpp"
#include "CNAUI/scene/Parent.hpp"
#include "CNAUI/scene/SceneAntialiasing.hpp"
#include "CNAUI/scene/paint/Paint.hpp"

namespace cnaui::scene
{
    /// A scene inside a scene, with a root, a size, a fill and a camera of its own, and its own depth buffer. As in
    /// JavaFX 21 (tools/javafx-probes/SubSceneLab): a resizable root takes the size of the sub-scene and the style class
    /// "root"; the style sheets of the scene apply inside; the root has no parent, so localToScene() of the nodes inside
    /// ends at the sub-scene unless rootScene is asked for; events go on through the sub-scene to the scene, with the
    /// coordinates of the scene.
    class SubScene : public Node
    {
    public:
        SubScene(std::shared_ptr<Parent> root, double width, double height);
        SubScene(std::shared_ptr<Parent> root, double width, double height, bool depthBuffer, SceneAntialiasing antiAliasing);
        ~SubScene() override;
        SubScene(const SubScene&) = delete;
        SubScene& operator=(const SubScene&) = delete;

        /// Throws std::invalid_argument for no root and for a root that is somewhere else already.
        CNAUI_PROPERTY(std::shared_ptr<Parent>, Root, root)
        CNAUI_PROPERTY(double, Width, width)
        CNAUI_PROPERTY(double, Height, height)
        /// What is behind the root; null at first: nothing.
        CNAUI_PROPERTY(paint::Paint, Fill, fill)
        /// None: a ParallelCamera.
        CNAUI_PROPERTY(std::shared_ptr<Camera>, Camera, camera)
        /// The style sheet with the default look of the nodes inside, in place of the application's; empty: the application's.
        /// As in JavaFX 21 (tools/javafx-probes/SubSceneStyleLab), the user agent style sheet of the scene does not reach inside,
        /// while the scene's own style sheets do.
        CNAUI_PROPERTY(std::string, UserAgentStylesheet, userAgentStylesheet)
        [[nodiscard]] bool isDepthBuffer() const { return depthBuffer_; }
        [[nodiscard]] SceneAntialiasing getAntiAliasing() const { return antiAliasing_; }
        [[nodiscard]] std::string_view getTypeSelector() const override { return "SubScene"; }
        /// Its size, which only width and height change.
        [[nodiscard]] double minWidth(double) const override { return getWidth(); }
        [[nodiscard]] double minHeight(double) const override { return getHeight(); }
        [[nodiscard]] double prefWidth(double) const override { return getWidth(); }
        [[nodiscard]] double prefHeight(double) const override { return getHeight(); }
        [[nodiscard]] double maxWidth(double) const override { return getWidth(); }
        [[nodiscard]] double maxHeight(double) const override { return getHeight(); }

        /// @internal Through its camera when it is drawn through it, otherwise flat.
        [[nodiscard]] Node* pickLocal(Point2D local) override;
        [[nodiscard]] const std::vector<NodePtr>& childNodes() const override { return contents_; }
        void layoutHosted() override;
        void hostedLayoutNeeded() override;

    protected:
        void paint(detail::Painter& painter) const override;
        [[nodiscard]] Bounds computeLayoutBounds() const override { return {0, 0, getWidth(), getHeight()}; }
        void setSceneInternal(Scene* scene) override;

    private:
        void rootChanged();
        void sizeChanged();
        css::OwnedProperty<std::shared_ptr<Parent>> root_;
        css::OwnedProperty<double> width_, height_;
        css::OwnedProperty<paint::Paint> fill_;
        css::OwnedProperty<std::shared_ptr<Camera>> camera_;
        css::OwnedProperty<std::string> userAgentStylesheet_;
        std::shared_ptr<Parent> attachedRoot_;
        std::shared_ptr<Camera> attachedCamera_;
        std::vector<NodePtr> contents_; ///< the root, for styles and the scene
        bool depthBuffer_ = false;
        SceneAntialiasing antiAliasing_ = SceneAntialiasing::DISABLED;
    };
}
