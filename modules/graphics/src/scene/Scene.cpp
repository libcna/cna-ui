// SPDX-License-Identifier: MIT
#include "CNAUI/detail/UiThread.hpp"
#include "CNAUI/scene/Scene.hpp"
#include "CNAUI/scene/SubScene.hpp"
#include "CNAUI/scene/Camera.hpp"

#include "SpaceRenderer.hpp"

#include "TouchGestures.hpp"

#include "CNAUI/detail/UiHost.hpp"

#include <algorithm>
#include <optional>
#include <cstdio>
#include <cmath>
#include <limits>
#include <stdexcept>

#include "../css/StyleEngine.hpp"
#include "DragGesture.hpp"
#include "CNAUI/stage/Window.hpp"

namespace cnaui::scene
{
    using geometry::Point2D;
    using input::KeyCode;
    using input::KeyEvent;
    using input::MouseButton;
    using input::MouseEvent;

    namespace
    {
        constexpr double clickSlop = 5;
        constexpr double dragSlop = 4;
        constexpr auto multiClickTime = std::chrono::milliseconds(500);
    }

    Scene::Scene(std::shared_ptr<Parent> root, double width, double height, const paint::Paint& fill)
        : styleEngine_(std::make_unique<detail::StyleEngine>(*this)), root_(this, "root", std::move(root), [this] { rootChanged(); }),
          fill_(this, "fill", fill, [this] { requestFrame(); }), cursor_(this, "cursor", Cursor()), width_(this, "width", std::max(0.0, width)),
          height_(this, "height", std::max(0.0, height)), window_(this, "window", nullptr), focusOwner_(this, "focusOwner", nullptr), requestedWidth_(width),
          requestedHeight_(height), userWidth_(width), userHeight_(height)
    {
        if (!getRoot())
            throw std::invalid_argument("Root cannot be null"); // NullPointerException in JavaFX
        stylesheets_.subscribe([this] { stylesheetsChanged(); });
        rootChanged();
    }

    Scene::Scene(std::shared_ptr<Parent> root, double width, double height, bool depthBuffer, SceneAntialiasing antiAliasing) : Scene(std::move(root), width, height)
    {
        depthBuffer_ = depthBuffer;
        antiAliasing_ = antiAliasing;
    }

    void Scene::stylesheetsChanged()
    {
        styleEngine_->sheetsChanged();
        if (attachedRoot_)
            attachedRoot_->reapplyCss();
    }

    void Scene::cameraChanged()
    {
        if (attachedCamera_)
            attachedCamera_->setViewer(nullptr);
        attachedCamera_ = getCamera();
        if (attachedCamera_)
            attachedCamera_->setViewer([this] { requestFrame(); });
        requestFrame();
    }

    Scene::~Scene()
    {
        if (attachedCamera_)
            attachedCamera_->setViewer(nullptr);
        // A root that has become the child of another parent since belongs to the scene of that parent now.
        if (attachedRoot_ && attachedRoot_->getParent() == nullptr && attachedRoot_->getScene() == this)
        {
            attachedRoot_->setSceneInternal(nullptr);
            attachedRoot_->updateOrientation();
        }
        changeFocus(nullptr);
        leavingOwner_.reset();
    }

    void Scene::setInheritedOrientation(geometry::NodeOrientation orientation)
    {
        inheritedOrientation_ = orientation;
        updateOrientation();
    }
    void Scene::updateOrientation()
    {
        const auto own = getNodeOrientation();
        effectiveNodeOrientation_.store(own == geometry::NodeOrientation::INHERIT ? inheritedOrientation_ : own);
        if (attachedRoot_)
            attachedRoot_->updateOrientation();
    }

    void Scene::rootChanged()
    {
        const auto root = getRoot();
        if (root && root == attachedRoot_)
            return;
        // The checks and messages of JavaFX 21 (tools/javafx-probes/SceneRootLab.java). Unlike JavaFX, which keeps the root
        // that it refused, the scene keeps its root, so that it and its root agree. A bound root is unbound, as in JavaFX,
        // and the refusal is written out rather than thrown at the one who changed what it is bound to.
        std::string problem;
        if (!root)
            problem = "Scene's root cannot be null";
        else if (root->getParent() != nullptr || !root->clipping_.empty())
            problem = root->toString() + "is already inside a scene-graph and cannot be set as root";
        else if (root->getScene() != nullptr && root->getScene() != this)
            problem = root->toString() + "is already set as root of another scene";
        if (!problem.empty())
        {
            const bool bound = root_.isBound();
            if (bound)
                root_.unbind();
            if (attachedRoot_)
                root_.set(attachedRoot_);
            if (!bound)
                throw std::invalid_argument(problem);
            std::fprintf(stderr, "Unbinding illegal root.\nCNAUI: %s\n", problem.c_str());
            return;
        }
        if (attachedRoot_ && attachedRoot_->getParent() == nullptr && attachedRoot_->getScene() == this)
        {
            attachedRoot_->getStyleClass().remove("root");
            attachedRoot_->setSceneInternal(nullptr);
            attachedRoot_->updateOrientation();
        }
        attachedRoot_ = root;
        root->pseudoClassStateChanged(css::PseudoClass::getPseudoClass("overlay"), overlay_);
        if (!root->getStyleClass().contains("root"))
            root->getStyleClass().add(0, "root");
        root->setSceneInternal(this);
        root->updateOrientation();
        if (root->isResizable() && getWidth() > 0)
            root->resizeRelocate(0, 0, getWidth(), getHeight());
        root->requestLayout();
        requestFrame();
    }

    void Scene::buildEventDispatchChain(event::EventDispatchChain& chain)
    {
        chain.prepend(*this, weak_from_this().lock());
        if (auto* window = getWindow())
            window->buildEventDispatchChain(chain);
    }

    Point2D Scene::sceneToScreen(Point2D p) const
    {
        if (getWindow() == nullptr)
            return p;
        const auto frame = detail::UiHost::frameInsets(*getWindow()); // the scene begins below the title bar
        return p.add(getWindow()->getX() + frame.getLeft(), getWindow()->getY() + frame.getTop());
    }

    bool Scene::hasParentStylesheets() const
    {
        const auto any = [](const auto& self, const Node& node) -> bool {
            if (const auto* parent = dynamic_cast<const Parent*>(&node); parent != nullptr && (!parent->getStylesheets().isEmpty() || !parent->getUserAgentStylesheet().empty()))
                return true;
            return std::ranges::any_of(node.childNodes(), [&](const NodePtr& child) { return self(self, *child); });
        };
        return any(any, *attachedRoot_);
    }

    // ---- Frame ------------------------------------------------------------------------------

    void Scene::initializeSize()
    {
        if (requestedWidth_ >= 0 && requestedHeight_ >= 0)
            return;
        auto& root = *attachedRoot_;
        styleEngine_->applyPending();
        root.layout();
        const auto fit = [](double pref, double low, double high) { return std::ceil(std::max(low, std::min(pref, high)) - 1e-6); };
        double w = requestedWidth_, h = requestedHeight_;
        // A root that cannot be resized is seen from 0, 0 to the far edges of its bounds in its parent, with its rotation and
        // effect, as in JavaFX 21 (GroupRootSizeLab).
        const auto reach = root.isResizable() ? std::optional<geometry::Bounds>() : std::optional(root.getBoundsInParent());
        if (w < 0)
            w = reach ? std::max(0.0, std::ceil(reach->getMaxX() - 1e-6)) : fit(root.prefWidth(-1), root.minWidth(-1), root.maxWidth(-1));
        if (h < 0)
            h = reach ? std::max(0.0, std::ceil(reach->getMaxY() - 1e-6)) : fit(root.prefHeight(root.getContentBias() ? w : -1), root.minHeight(-1), root.maxHeight(-1));
        requestedWidth_ = w;
        requestedHeight_ = h;
        resize(w, h);
    }

    void Scene::resize(double width, double height)
    {
        if (width == getWidth() && height == getHeight() && !attachedRoot_->isResizable())
            return;
        width_.store(width);
        height_.store(height);
        if (attachedRoot_->isResizable())
            attachedRoot_->resizeRelocate(0, 0, width, height);
        requestFrame();
    }

    void Scene::pulse()
    {
        preLayout_.fire();
        const auto root = attachedRoot_;
        // Layout may create nodes that need styles, and styles change sizes; this settles quickly.
        for (int i = 0; i < 4; ++i)
        {
            styleEngine_->applyPending();
            if (!root->needsLayout_.get() && !root->layoutBelow_)
                break;
            root->layout();
        }
        postLayout_.fire();
        if (focusCheckNeeded_)
        {
            focusCheckNeeded_ = false;
            // The order of JavaFX: a node that may not have the focus any more loses it, then the next one in the
            // order of Tab gets it; after a node that left the scene it is the first one. A node that left and came
            // back within the frame keeps the focus.
            const NodePtr leaving = std::move(leavingOwner_);
            leavingOwner_.reset();
            if (auto* owner = getFocusOwner(); owner == nullptr || owner->getScene() != this || !canFocus(*owner))
            {
                const bool here = owner != nullptr && owner->getScene() == this;
                changeFocus(nullptr);
                const bool moved = here && traverse(Direction::NEXT, owner) && getFocusOwner() != nullptr;
                if (!moved)
                {
                    const auto nodes = traversableNodes();
                    changeFocus(nodes.empty() || overlay_ ? nullptr : nodes.front());
                }
            }
            else
                updateFocusWithin(owner);
        }
        // Nodes may have moved below a resting pointer.
        if (frameNeeded_ && !hovered_.empty() && !buttons_.any())
            updateHover(mouse_, {});
    }

    void Scene::paint(detail::Painter& painter)
    {
        frameNeeded_ = false;
        const auto content = [this](detail::Painter& p) {
            if (!overlay_)
                p.fillRect({0, 0, getWidth(), getHeight()}, getFill());
            if (SpaceRenderer::needed(getCamera().get(), depthBuffer_))
                SpaceRenderer::render(p, *attachedRoot_, getCamera().get(), getWidth(), getHeight(), depthBuffer_, antiAliasing_ == SceneAntialiasing::BALANCED);
            else
                attachedRoot_->render(p);
        };
        // A graphics device cannot read the pixels that some blend modes need.
        if (attachedRoot_->needsBackdrop())
            painter.drawLayer({{0, 0, getWidth(), getHeight()}, nullptr, 0, {}}, content);
        else
            content(painter);
    }

    // ---- Mouse ------------------------------------------------------------------------------

    Node* Scene::pick(Point2D p) const
    {
        Node* node = SpaceRenderer::picksInSpace(*attachedRoot_, getCamera().get(), depthBuffer_)
                         ? SpaceRenderer::pick(*attachedRoot_, getCamera().get(), getWidth(), getHeight(), p).node
                         : attachedRoot_->pick(p);
        while (node != nullptr && node->isDisabled())
            node = node->getParent();
        return node;
    }

    input::PickResult Scene::pickResult(Point2D p) const
    {
        if (!SpaceRenderer::picksInSpace(*attachedRoot_, getCamera().get(), depthBuffer_))
        {
            Node* node = pick(p);
            return {node, node != nullptr ? node->sceneToLocal(p, true) : p};
        }
        const auto hit = SpaceRenderer::pick(*attachedRoot_, getCamera().get(), getWidth(), getHeight(), p);
        Node* node = hit.node;
        while (node != nullptr && node->isDisabled())
            node = node->getParent();
        if (node != hit.node && node != nullptr) // a disabled node gives its point to the parent that takes the event
        {
            const auto where = node->getLocalToSceneTransform();
            return {node, where.determinant() != 0 ? where.createInverse().transform(hit.inScene) : hit.inScene, hit.distance, input::PickResult::FACE_UNDEFINED, std::nullopt};
        }
        return {node, hit.local, hit.distance, hit.face, hit.texCoord};
    }

    std::optional<geometry::Point3D> Scene::pointInSpace(Point2D p) const
    {
        if (!SpaceRenderer::picksInSpace(*attachedRoot_, getCamera().get(), depthBuffer_))
            return std::nullopt;
        return SpaceRenderer::pick(*attachedRoot_, getCamera().get(), getWidth(), getHeight(), p).inScene;
    }

    bool Scene::isOverNode(Point2D p) const
    {
        // Picked as pick() picks, along rays where the scene is in space, so that what a game is told about the pointer
        // is what the scene does with it (the audit of 2026-12-25).
        const Node* hit = SpaceRenderer::picksInSpace(*attachedRoot_, getCamera().get(), depthBuffer_)
                              ? SpaceRenderer::pick(*attachedRoot_, getCamera().get(), getWidth(), getHeight(), p).node
                              : attachedRoot_->pick(p);
        for (const Node* node = hit; node != nullptr; node = node->getParent())
            if (node->blocksMouse())
                return true;
        return false;
    }

    void Scene::setOverlay(bool overlay)
    {
        overlay_ = overlay;
        attachedRoot_->pseudoClassStateChanged(css::PseudoClass::getPseudoClass("overlay"), overlay);
        requestFrame();
    }

    std::vector<Node*> Scene::chainOf(Node* node)
    {
        std::vector<Node*> chain;
        for (; node != nullptr; node = node->getParent())
            chain.push_back(node);
        std::ranges::reverse(chain);
        return chain;
    }

    MouseEvent Scene::mouseEvent(const event::EventType<MouseEvent>& type, Point2D p, MouseButton button, const Modifiers& modifiers) const
    {
        const bool counted = button != MouseButton::NONE || buttons_.any();
        return {type, p, sceneToScreen(p), button, counted ? clickCount_ : 0, modifiers, buttons_, counted && still_};
    }

    bool Scene::send(Node* target, event::Event& event)
    {
        event::EventTarget& to = target != nullptr ? static_cast<event::EventTarget&>(*target) : *this;
        const auto keep = target != nullptr ? target->weak_from_this().lock() : nullptr;
        event::Event::fireEvent(to, event);
        return event.isConsumed();
    }

    void Scene::updateHover(Point2D p, const Modifiers& modifiers)
    {
        std::vector<Node*> now = chainOf(pick(p));
        if (buttons_.any())
        {
            // While a button is held only the pressed node and its ancestors take part.
            std::size_t shared = 0;
            while (shared < now.size() && shared < pressedChain_.size() && pressedChain_[shared].lock().get() == now[shared])
                ++shared;
            now.resize(shared);
        }
        const std::vector<WeakNode> before = std::move(hovered_);
        hovered_.clear();
        for (Node* node : now)
            hovered_.push_back(node->weak_from_this());
        const std::vector<WeakNode> after = hovered_;

        std::size_t shared = 0;
        while (shared < before.size() && shared < after.size() && before[shared].lock() == after[shared].lock())
            ++shared;
        for (std::size_t i = shared; i < before.size(); ++i)
            if (const auto node = before[i].lock(); node && node->getScene() == this)
            {
                node->setStateFlag(node->hover_, false, "hover");
                auto event = mouseEvent(MouseEvent::MOUSE_EXITED, p, MouseButton::NONE, modifiers);
                send(node.get(), event);
            }
        for (std::size_t i = shared; i < after.size(); ++i)
            if (const auto node = after[i].lock(); node && node->getScene() == this)
            {
                node->setStateFlag(node->hover_, true, "hover");
                auto event = mouseEvent(MouseEvent::MOUSE_ENTERED, p, MouseButton::NONE, modifiers);
                send(node.get(), event);
            }
    }

    bool Scene::mouseMoved(Point2D p, const Modifiers& modifiers)
    {
        mouse_ = p;
        if (buttons_.any())
        {
            if (still_ && p.distance(pressPosition_) > clickSlop)
                still_ = false;
            updateHover(p, modifiers);
            const auto target = pressTarget_.lock();
            if (!target && !pressOnScene_)
                return true;
            auto dragged = mouseEvent(MouseEvent::MOUSE_DRAGGED, p, lastButton_, modifiers);
            dragged.setDragDetect(p.distance(pressPosition_) > dragSlop);
            send(target.get(), dragged);
            if (dragged.isDragDetect())
                detectDrag(target.get(), modifiers);
            return target != nullptr;
        }
        updateHover(p, modifiers);
        Node* target = pick(p);
        const bool over = isOverNode(p);
        auto moved = mouseEvent(MouseEvent::MOUSE_MOVED, p, MouseButton::NONE, modifiers);
        send(target, moved);
        return over;
    }

    void Scene::detectDrag(Node* target, const Modifiers& modifiers)
    {
        if (std::exchange(dragDetected_, true))
            return;
        auto detected = mouseEvent(MouseEvent::DRAG_DETECTED, pressPosition_, lastButton_, modifiers);
        detecting_ = true;
        try
        {
            send(target, detected);
        }
        catch (...)
        {
            detecting_ = false;
            gesture_.reset();
            throw;
        }
        detecting_ = false;
        if (!gesture_ || gesture_->isFullDrag())
            return;
        if (gesture_->board()->getContentTypes().empty())
        {
            gesture_.reset();
            return;
        }
        // From now on there are no mouse events. The source does not see the release of the button.
        for (const auto& weak : std::vector<WeakNode>(pressedChain_))
            if (const auto node = weak.lock())
                node->setStateFlag(node->pressed_, false, "pressed");
        buttons_ = {};
        pressTarget_.reset();
        pressedChain_.clear();
        pressOnScene_ = false;
        mouseLeft();
    }

    input::Dragboard& Scene::beginDrag(const std::shared_ptr<event::EventTarget>& source, std::optional<std::set<input::TransferMode>> modes)
    {
        if (!detecting_)
            throw std::logic_error("A drag gesture can only be started in a handler of DRAG_DETECTED");
        const bool full = !modes;
        gesture_ = std::make_shared<detail::DragGesture>(source, shared_from_this(), full ? nullptr : std::make_unique<input::Dragboard>(std::move(*modes)));
        static input::Dragboard none({});
        return full ? none : *gesture_->board();
    }
    void Scene::startFullDrag() { beginDrag(shared_from_this(), std::nullopt); }
    std::shared_ptr<detail::DragGesture> Scene::takeGesture() { return std::exchange(gesture_, nullptr); }

    void Scene::mouseLeft()
    {
        if (buttons_.any())
            return;
        updateHover({-1e9, -1e9}, {});
        hovered_.clear();
    }

    void Scene::setButton(MouseButton button, bool down)
    {
        if (button == MouseButton::PRIMARY)
            buttons_.primary = down;
        else if (button == MouseButton::SECONDARY)
            buttons_.secondary = down;
        else if (button == MouseButton::MIDDLE)
            buttons_.middle = down;
        else if (button == MouseButton::BACK)
            buttons_.back = down;
        else if (button == MouseButton::FORWARD)
            buttons_.forward = down;
    }

    bool Scene::mousePressed(Point2D p, MouseButton button, const Modifiers& modifiers)
    {
        if (!(p == mouse_) || hovered_.empty())
            mouseMoved(p, modifiers);
        const auto now = detail::UiThread::instance().frameTime();
        const bool repeated = button == lastButton_ && now - pressTime_ < multiClickTime && p.distance(pressPosition_) <= clickSlop;
        clickCount_ = repeated ? clickCount_ + 1 : 1;
        lastButton_ = button;
        pressTime_ = now;
        const bool first = !buttons_.any();
        const bool over = isOverNode(p);
        if (overlay_ && first && !over)
            changeFocus(nullptr);
        setButton(button, true);
        if (first)
        {
            pressPosition_ = p;
            still_ = true;
            dragDetected_ = false;
            Node* target = pick(p);
            pressTarget_ = target != nullptr ? target->weak_from_this() : WeakNode();
            pressOnScene_ = target == nullptr;
            pressedChain_.clear();
            for (Node* node : chainOf(target))
                pressedChain_.push_back(node->weak_from_this());
        }
        const auto target = pressTarget_.lock();
        if (button == MouseButton::PRIMARY)
            for (const auto& weak : std::vector<WeakNode>(pressedChain_))
                if (const auto node = weak.lock())
                    node->setStateFlag(node->pressed_, true, "pressed");
        auto pressed = mouseEvent(MouseEvent::MOUSE_PRESSED, p, button, modifiers);
        const bool consumed = send(target.get(), pressed);
        if (pressed.isDragDetect())
            detectDrag(target.get(), modifiers);
        if (button == MouseButton::SECONDARY && (!target || target->getScene() == this))
        {
            input::ContextMenuEvent request(p, sceneToScreen(p), false);
            send(target.get(), request);
        }
        return consumed || over;
    }

    bool Scene::mouseReleased(Point2D p, MouseButton button, const Modifiers& modifiers)
    {
        if (!(p == mouse_))
            mouseMoved(p, modifiers);
        setButton(button, false);
        const auto target = pressTarget_.lock();
        const bool hadTarget = target != nullptr;
        if (button == MouseButton::PRIMARY)
            for (const auto& weak : std::vector<WeakNode>(pressedChain_))
                if (const auto node = weak.lock())
                    node->setStateFlag(node->pressed_, false, "pressed");
        if (target ? target->getScene() == this : pressOnScene_)
        {
            auto released = mouseEvent(MouseEvent::MOUSE_RELEASED, p, button, modifiers);
            send(target.get(), released);
            // A click belongs to the innermost node that saw both the press and the release.
            const auto over = chainOf(pick(p));
            Node* clicked = nullptr;
            for (std::size_t i = 0; i < over.size() && i < pressedChain_.size() && pressedChain_[i].lock().get() == over[i]; ++i)
                clicked = over[i];
            if (clicked != nullptr || pressOnScene_)
            {
                auto click = mouseEvent(MouseEvent::MOUSE_CLICKED, p, button, modifiers);
                send(clicked, click);
            }
        }
        if (!buttons_.any())
        {
            pressTarget_.reset();
            pressedChain_.clear();
            pressOnScene_ = false;
            updateHover(p, modifiers);
        }
        return hadTarget;
    }

    bool Scene::touched(const std::vector<detail::TouchInput>& fingers, const Modifiers& modifiers)
    {
        if (!touches_)
            touches_ = std::make_shared<detail::TouchGestures>();
        const auto keep = touches_; // a handler may do anything
        return keep->update(*this, fingers, modifiers);
    }

    bool Scene::scrolled(Point2D p, double deltaX, double deltaY, const Modifiers& modifiers)
    {
        Node* target = pick(p);
        const bool over = isOverNode(p);
        // Shift turns a plain wheel sideways.
        if (modifiers.shift && deltaX == 0)
            std::swap(deltaX, deltaY);
        input::ScrollEvent event(p, sceneToScreen(p), deltaX, deltaY, modifiers);
        return send(target, event) || over;
    }

    Cursor Scene::currentCursor() const
    {
        const auto& chain = buttons_.any() ? pressedChain_ : hovered_;
        for (auto it = chain.rbegin(); it != chain.rend(); ++it)
            if (const auto node = it->lock(); node && node->getCursor() != nullptr)
                return node->getCursor();
        return getCursor();
    }

    // ---- Keyboard and focus -------------------------------------------------------------------

    bool Scene::keyPressed(KeyCode code, const Modifiers& modifiers)
    {
        KeyEvent event(KeyEvent::KEY_PRESSED, {}, detail::keyText(code, modifiers), code, modifiers.shift, modifiers.control, modifiers.alt, modifiers.meta);
        if (send(getFocusOwner(), event))
            return true;
        // A copy: an action may change the accelerators.
        for (const auto& [combination, action] : std::vector<std::pair<input::KeyCombination, std::function<void()>>>(accelerators_.begin(), accelerators_.end()))
            if (combination.match(event) && action)
            {
                action();
                return true;
            }
        if (fireMnemonic(event))
            return true;
        if (code == KeyCode::CONTEXT_MENU || (code == KeyCode::F10 && modifiers == Modifiers{.shift = true}))
        {
            requestContextMenu();
            return true;
        }
        if (code == KeyCode::TAB && (!overlay_ || getFocusOwner() != nullptr) && !modifiers.control && !modifiers.alt && !modifiers.meta)
            return traverse(modifiers.shift ? Direction::PREVIOUS : Direction::NEXT);
        // Arrow keys that no control used go to the neighbour in that direction.
        if (code.isArrowKey() && getFocusOwner() != nullptr && !modifiers.shift && !modifiers.control && !modifiers.alt && !modifiers.meta)
            switch (code)
            {
            case KeyCode::LEFT:
            case KeyCode::KP_LEFT: return traverse(Direction::LEFT);
            case KeyCode::RIGHT:
            case KeyCode::KP_RIGHT: return traverse(Direction::RIGHT);
            case KeyCode::UP:
            case KeyCode::KP_UP: return traverse(Direction::UP);
            default: return traverse(Direction::DOWN);
            }
        return false;
    }

    void Scene::addMnemonic(MnemonicPtr mnemonic)
    {
        auto& list = mnemonics_[mnemonic->getKeyCombination()];
        if (std::ranges::find(list, mnemonic) == list.end())
            list.push_back(std::move(mnemonic));
    }
    void Scene::removeMnemonic(const MnemonicPtr& mnemonic)
    {
        // The keys may have been changed since it was added.
        for (auto it = mnemonics_.begin(); it != mnemonics_.end();)
        {
            std::erase(it->second, mnemonic);
            it = it->second.empty() ? mnemonics_.erase(it) : std::next(it);
        }
    }
    void Scene::setMnemonicsShown(bool shown) { attachedRoot_->pseudoClassStateChanged(css::PseudoClass::getPseudoClass("show-mnemonics"), shown); }

    bool Scene::fireMnemonic(const input::KeyEvent& event)
    {
        std::vector<MnemonicPtr> found;
        for (const auto& [keys, list] : mnemonics_)
            if (keys.match(event))
                for (const auto& mnemonic : list)
                    if (const auto node = mnemonic->getNode(); node && node->getScene() == this && canFocus(*node))
                        found.push_back(mnemonic);
        if (found.empty())
            return false;
        const auto focused = std::ranges::find_if(found, [this](const auto& m) { return m->getNode().get() == getFocusOwner(); });
        const auto chosen = focused == found.end() || focused + 1 == found.end() ? found.front() : *(focused + 1);
        if (const auto node = chosen->getNode(); node->isFocusTraversable())
        {
            traversing_ = true; // show the focus, the user works with the keyboard
            requestFocus(node.get());
            traversing_ = false;
        }
        if (found.size() == 1)
            chosen->fire();
        return true;
    }

    void Scene::requestContextMenu()
    {
        Node* node = getFocusOwner();
        const auto bounds = node != nullptr ? node->localToScene(node->getLayoutBounds(), true) : geometry::Bounds(0, 0, getWidth(), getHeight());
        const Point2D p(bounds.getCenterX(), bounds.getCenterY());
        input::ContextMenuEvent request(p, sceneToScreen(p), true);
        send(node, request);
    }

    bool Scene::keyReleased(KeyCode code, const Modifiers& modifiers)
    {
        KeyEvent event(KeyEvent::KEY_RELEASED, {}, detail::keyText(code, modifiers), code, modifiers.shift, modifiers.control, modifiers.alt, modifiers.meta);
        return send(getFocusOwner(), event);
    }

    bool Scene::keyTyped(const std::string& text, const Modifiers& modifiers)
    {
        KeyEvent event(KeyEvent::KEY_TYPED, text, KeyCode::UNDEFINED, modifiers);
        return send(getFocusOwner(), event);
    }

    bool Scene::textComposed(const std::string& text, int caret, int selected)
    {
        using input::InputMethodHighlight;
        const auto from = static_cast<std::size_t>(std::clamp(caret, 0, static_cast<int>(text.size())));
        const auto length = std::min(static_cast<std::size_t>(std::max(0, selected)), text.size() - from);
        std::vector<input::InputMethodTextRun> runs;
        const auto add = [&](std::size_t at, std::size_t count, InputMethodHighlight highlight) {
            if (count > 0)
                runs.emplace_back(text.substr(at, count), highlight);
        };
        if (length == 0)
            add(0, text.size(), InputMethodHighlight::UNSELECTED_RAW);
        else
        {
            add(0, from, InputMethodHighlight::UNSELECTED_RAW);
            add(from, length, InputMethodHighlight::SELECTED_RAW);
            add(from + length, text.size() - from - length, InputMethodHighlight::UNSELECTED_RAW);
        }
        input::InputMethodEvent event(input::InputMethodEvent::INPUT_METHOD_TEXT_CHANGED, std::move(runs), {}, caret);
        return send(getFocusOwner(), event);
    }

    bool Scene::canFocus(const Node& node)
    {
        if (node.isDisabled())
            return false;
        for (const Node* at = &node; at != nullptr; at = at->getParent())
            if (!at->isVisible())
                return false;
        return node.getScene() != nullptr;
    }

    void Scene::requestFocus(Node* node)
    {
        if (node != nullptr && node->getScene() == this && canFocus(*node))
            changeFocus(node);
    }

    void Scene::changeFocus(Node* node)
    {
        Node* old = currentOwner_;
        if (old == node)
            return;
        const auto keepOld = old != nullptr ? old->weak_from_this().lock() : nullptr;
        const auto keepNew = node != nullptr ? node->weak_from_this().lock() : nullptr;
        // As in JavaFX the scene knows its new focus owner before anybody is told, the node that lost the focus is
        // told first, then the one that got it, and the listeners of focusOwnerProperty() last. A listener that asks
        // for the focus to go on wins: what was begun here is not finished then.
        currentOwner_ = node;
        const int change = ++focusChange_;
        if (old != nullptr && (old->getScene() == this || old->getScene() == nullptr))
        {
            old->setStateFlag(old->focused_, false, "focused");
            old->setStateFlag(old->focusVisible_, false, "focus-visible");
            for (Node* at = old; at != nullptr && change == focusChange_; at = at->getParent())
            {
                bool stays = false; // an ancestor of the new owner as well
                for (const Node* other = node; other != nullptr && !stays; other = other->getParent())
                    stays = other == at;
                if (!stays)
                    at->setStateFlag(at->focusWithin_, false, "focus-within");
            }
        }
        if (change != focusChange_)
            return;
        updateFocusWithin(node);
        if (node != nullptr && change == focusChange_)
        {
            node->setStateFlag(node->focused_, windowFocused_ || getWindow() == nullptr, "focused");
            if (change == focusChange_)
                node->setStateFlag(node->focusVisible_, traversing_, "focus-visible");
        }
        if (change == focusChange_)
            focusOwner_.store(currentOwner_);
    }

    // The nodes from the owner up to the root have the focus within them, and nothing else in the scene has.
    void Scene::updateFocusWithin(Node* owner)
    {
        std::vector<Node*> chain;
        for (Node* at = owner; at != nullptr; at = at->getParent())
            chain.push_back(at);
        const auto clear = [&](const auto& self, Node& node) -> void {
            if (!node.isFocusWithin())
                return;
            for (const auto& child : std::vector<NodePtr>(node.childNodes()))
                self(self, *child);
            if (std::ranges::find(chain, &node) == chain.end())
                node.setStateFlag(node.focusWithin_, false, "focus-within");
        };
        if (attachedRoot_)
            clear(clear, *attachedRoot_);
        for (Node* at : chain)
            at->setStateFlag(at->focusWithin_, true, "focus-within");
    }

    void Scene::setWindowFocused(bool focused)
    {
        windowFocused_ = focused;
        if (auto* owner = getFocusOwner())
            owner->setStateFlag(owner->focused_, focused, "focused");
        else if (focused)
            checkFocusOwner();
    }

    void Scene::forget(Node& node)
    {
        if (getFocusOwner() == &node)
        {
            // Not now: a node that is put elsewhere in the scene within this frame keeps the focus, as in JavaFX.
            leavingOwner_ = node.weak_from_this().lock();
            if (!leavingOwner_)
                changeFocus(nullptr);
            checkFocusOwner();
        }
        if (node.isHover())
            node.setStateFlag(node.hover_, false, "hover");
        if (node.isPressed())
            node.setStateFlag(node.pressed_, false, "pressed");
        requestFrame();
    }

    std::vector<Node*> Scene::traversableNodes(Node* within) const
    {
        std::vector<Node*> result;
        Node& top = within != nullptr ? *within : *attachedRoot_;
        const auto visit = [&](const auto& self, Node& node) -> void {
            if (!node.isVisible() || node.isDisabled())
                return;
            if (node.isFocusTraversable())
                result.push_back(&node);
            if (dynamic_cast<const SubScene*>(&node) != nullptr && &node != &top)
                return;
            for (const auto& child : node.childNodes())
                self(self, *child);
        };
        visit(visit, top);
        return result;
    }

    bool Scene::traverse(Direction direction, Node* from)
    {
        if (from == nullptr)
            from = getFocusOwner();
        // Inside a sub scene the focus goes round the nodes of that sub scene only.
        Node* within = nullptr;
        if (from != nullptr)
        {
            Node* top = from;
            while (top->getParent() != nullptr)
                top = top->getParent();
            if (const auto* root = dynamic_cast<const Parent*>(top); root != nullptr && root->getSubSceneHost() != nullptr)
                within = top;
        }
        auto nodes = traversableNodes(within);
        if (direction == Direction::NEXT || direction == Direction::PREVIOUS)
            // A node may stay out of the order of Tab while the arrow keys still reach it, as a toggle of a group
            // in which another one is selected.
            std::erase_if(nodes, [](Node* node) {
                const auto found = node->getProperties().find("cnaui.in-tab-order");
                const auto* asked = found != node->getProperties().end() ? std::any_cast<std::function<bool()>>(&found->second) : nullptr;
                return asked != nullptr && *asked && !(*asked)();
            });
        if (nodes.empty())
            return false;
        struct Reset
        {
            bool& flag;
            ~Reset() { flag = false; }
        } reset{traversing_};
        traversing_ = true;
        if (direction == Direction::NEXT || direction == Direction::PREVIOUS)
        {
            const auto it = std::ranges::find(nodes, from);
            const auto count = static_cast<std::ptrdiff_t>(nodes.size());
            std::ptrdiff_t at = it - nodes.begin();
            if (it != nodes.end())
                at = (at + (direction == Direction::NEXT ? 1 : count - 1)) % count;
            else if (from != nullptr)
            {
                // Not traversable itself, for example just disabled: go on from its place in the tree.
                std::vector<Node*> all;
                const auto visit = [&](const auto& self, Node& node) -> void {
                    all.push_back(&node);
                    for (const auto& child : node.childNodes())
                        self(self, *child);
                };
                visit(visit, within != nullptr ? *within : *attachedRoot_);
                const auto place = std::ranges::find(all, from);
                at = 0;
                for (std::ptrdiff_t i = 0; i < count; ++i)
                    if (std::ranges::find(all, nodes[static_cast<std::size_t>(i)]) > place)
                    {
                        at = i;
                        break;
                    }
            }
            else
                at = direction == Direction::NEXT ? 0 : count - 1;
            changeFocus(nodes[static_cast<std::size_t>(at)]);
            return true;
        }
        if (from == nullptr)
            return false;
        // The nearest node in the direction; overlap across the direction counts more than distance.
        const auto start = from->localToScene(from->getLayoutBounds(), true);
        Node* best = nullptr;
        double bestScore = std::numeric_limits<double>::infinity();
        for (Node* node : nodes)
        {
            if (node == from)
                continue;
            const auto b = node->localToScene(node->getLayoutBounds(), true);
            const bool horizontal = direction == Direction::LEFT || direction == Direction::RIGHT;
            double ahead = 0;
            switch (direction)
            {
            case Direction::LEFT:
                ahead = start.getMinX() - b.getMaxX();
                break;
            case Direction::RIGHT:
                ahead = b.getMinX() - start.getMaxX();
                break;
            case Direction::UP:
                ahead = start.getMinY() - b.getMaxY();
                break;
            default:
                ahead = b.getMinY() - start.getMaxY();
            }
            if (ahead < -0.5)
                continue;
            const double gap = horizontal ? std::max({0.0, b.getMinY() - start.getMaxY(), start.getMinY() - b.getMaxY()})
                                          : std::max({0.0, b.getMinX() - start.getMaxX(), start.getMinX() - b.getMaxX()});
            const double offset = horizontal ? std::abs(b.getCenterY() - start.getCenterY()) : std::abs(b.getCenterX() - start.getCenterX());
            const double score = ahead + gap * 10 + offset * 0.1;
            if (score < bestScore)
            {
                bestScore = score;
                best = node;
            }
        }
        if (best == nullptr)
            return false;
        changeFocus(best);
        return true;
    }
}
