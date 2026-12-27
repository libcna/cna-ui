// SPDX-License-Identifier: MIT
#include "CNAUI/scene/SubScene.hpp"

#include <stdexcept>

#include "CNAUI/detail/render/Painter.hpp"
#include "CNAUI/scene/Scene.hpp"
#include "SpaceRenderer.hpp"

namespace cnaui::scene
{
    SubScene::SubScene(std::shared_ptr<Parent> root, double width, double height)
        : root_(this, "root", nullptr, [this] { rootChanged(); }), width_(this, "width", width, [this] { sizeChanged(); }),
          height_(this, "height", height, [this] { sizeChanged(); }), fill_(this, "fill", paint::Paint(), [this] { requestRepaint(); }),
          camera_(this, "camera", nullptr, [this] {
              if (attachedCamera_)
                  attachedCamera_->setViewer(nullptr);
              attachedCamera_ = getCamera();
              if (attachedCamera_)
                  attachedCamera_->setViewer([this] { requestRepaint(); });
              requestRepaint();
          }),
          userAgentStylesheet_(this, "userAgentStylesheet", "", [this] {
              if (attachedRoot_)
                  attachedRoot_->reapplyCss();
          })
    {
        setRoot(std::move(root));
    }

    SubScene::SubScene(std::shared_ptr<Parent> root, double width, double height, bool depthBuffer, SceneAntialiasing antiAliasing)
        : SubScene(std::move(root), width, height)
    {
        depthBuffer_ = depthBuffer;
        antiAliasing_ = antiAliasing;
    }

    SubScene::~SubScene()
    {
        if (attachedCamera_)
            attachedCamera_->setViewer(nullptr);
        if (attachedRoot_ && attachedRoot_->subSceneHost_ == this)
            attachedRoot_->subSceneHost_ = nullptr;
    }

    void SubScene::rootChanged()
    {
        const auto root = getRoot();
        if (root && root == attachedRoot_)
            return;
        std::string problem;
        if (!root)
            problem = "Root cannot be null"; // a NullPointerException in JavaFX
        else if (root->getParent() != nullptr || (root->subSceneHost_ != nullptr && root->subSceneHost_ != this))
            problem = root->toString() + "is already inside a scene-graph and cannot be set as root";
        else if (root->getScene() != nullptr && root->getScene()->getRoot() == root)
            problem = root->toString() + "is already set as root of another scene";
        if (!problem.empty())
        {
            if (attachedRoot_)
                root_.set(attachedRoot_);
            throw std::invalid_argument(problem);
        }
        if (attachedRoot_)
        {
            attachedRoot_->subSceneHost_ = nullptr;
            attachedRoot_->getStyleClass().remove("root");
            attachedRoot_->setSceneInternal(nullptr);
        }
        attachedRoot_ = root;
        contents_ = {root};
        root->subSceneHost_ = this;
        if (!root->getStyleClass().contains("root"))
            root->getStyleClass().add(0, "root");
        root->setSceneInternal(getScene());
        root->updateOrientation();
        sizeChanged();
        root->requestLayout();
    }

    void SubScene::sizeChanged()
    {
        geometryChanged();
        // As in JavaFX 21 (SubSceneLab): a resizable root is as large as the sub-scene.
        if (attachedRoot_ && attachedRoot_->isResizable())
            attachedRoot_->resizeRelocate(attachedRoot_->getLayoutX(), attachedRoot_->getLayoutY(), getWidth(), getHeight());
        requestRepaint();
    }

    void SubScene::layoutHosted()
    {
        if (attachedRoot_ && (attachedRoot_->needsLayout_.get() || attachedRoot_->layoutBelow_))
            attachedRoot_->layout();
    }

    void SubScene::hostedLayoutNeeded()
    {
        if (Parent* parent = getParent())
            parent->markBranchForLayout();
    }

    void SubScene::setSceneInternal(Scene* scene)
    {
        Node::setSceneInternal(scene);
        if (attachedRoot_)
            attachedRoot_->setSceneInternal(scene);
    }

    void SubScene::paint(detail::Painter& painter) const
    {
        const Bounds area(0, 0, getWidth(), getHeight());
        detail::Painter::Scope scope(painter);
        painter.clip(area);
        if (const auto& fill = getFill(); !fill.isNull())
            painter.fillRect(area, fill);
        if (!attachedRoot_ || !attachedRoot_->isVisible())
            return;
        if (SpaceRenderer::needed(getCamera().get(), depthBuffer_))
            SpaceRenderer::render(painter, *attachedRoot_, getCamera().get(), getWidth(), getHeight(), depthBuffer_, antiAliasing_ == SceneAntialiasing::BALANCED);
        else
            attachedRoot_->render(painter);
    }

    Node* SubScene::pickLocal(Point2D local)
    {
        if (!Bounds(0, 0, getWidth(), getHeight()).contains(local))
            return nullptr;
        if (attachedRoot_ && SpaceRenderer::picksInSpace(*attachedRoot_, getCamera().get(), depthBuffer_))
        {
            if (Node* hit = SpaceRenderer::pick(*attachedRoot_, getCamera().get(), getWidth(), getHeight(), local).node)
                return hit;
        }
        else if (attachedRoot_)
            if (Node* hit = attachedRoot_->pick(local))
                return hit;
        return getFill().isNull() ? nullptr : this;
    }
}
