// SPDX-License-Identifier: MIT
#include "DragGesture.hpp"

#include <algorithm>
#include <stdexcept>

namespace cnaui::scene::input
{
    void DragEvent::accept(std::span<const TransferMode> modes)
    {
        const auto& offered = dragboard_->getTransferModes();
        accepted_.reset();
        acceptingObject_ = nullptr;
        if (mode_ && std::ranges::find(modes, *mode_) != modes.end())
            accepted_ = mode_;
        for (const TransferMode mode : modes)
            if (!accepted_ && offered.contains(mode))
                accepted_ = mode;
        if (accepted_)
            acceptingObject_ = getSource();
    }
}

namespace cnaui::detail
{
    using scene::Node;
    using scene::Scene;
    using scene::input::DragEvent;
    using scene::input::MouseDragEvent;
    using scene::input::MouseEvent;

    namespace
    {
        /// Keeps the owner of a target alive as long as the weak pointer to it.
        std::weak_ptr<event::EventTarget> weakTarget(event::EventTarget* target)
        {
            if (auto* node = dynamic_cast<Node*>(target))
                return node->weak_from_this();
            if (auto* scene = dynamic_cast<Scene*>(target))
                return scene->weak_from_this();
            return {};
        }
    }

    DragEvent DragGesture::event(const event::EventType<DragEvent>& type, const Modifiers& modifiers) const
    {
        const auto scene = scene_.lock();
        return {type, *board_, point_, scene ? scene->sceneToScreen(point_) : point_, modifiers, mode_, source_.lock().get(), target_.lock().get()};
    }

    MouseDragEvent DragGesture::mouseEvent(const event::EventType<MouseDragEvent>& type, const Modifiers& modifiers) const
    {
        const auto scene = scene_.lock(), source = sourceScene_.lock();
        const Scene& buttons = source ? *source : *scene;
        const MouseEvent base(MouseEvent::MOUSE_DRAGGED, point_, scene->sceneToScreen(point_), buttons.lastButton_, buttons.clickCount_, modifiers, buttons.buttons_, buttons.still_);
        return {type, base, source_.lock().get()};
    }

    void DragGesture::updateEntered(const std::vector<Node*>& now, const Modifiers& modifiers)
    {
        const auto scene = scene_.lock();
        const auto before = std::move(entered_);
        entered_.clear();
        for (Node* node : now)
            entered_.push_back(node->weak_from_this());
        const auto after = entered_;
        std::size_t shared = 0;
        while (shared < before.size() && shared < after.size() && before[shared].lock() == after[shared].lock())
            ++shared;
        const auto send = [&](const WeakNode& weak, bool entered) {
            const auto node = weak.lock();
            if (!node || !scene || node->getScene() != scene.get())
                return;
            if (board_)
            {
                auto e = event(entered ? DragEvent::DRAG_ENTERED : DragEvent::DRAG_EXITED, modifiers);
                scene->send(node.get(), e);
            }
            else
            {
                auto e = mouseEvent(entered ? MouseDragEvent::MOUSE_DRAG_ENTERED : MouseDragEvent::MOUSE_DRAG_EXITED, modifiers);
                scene->send(node.get(), e);
            }
        };
        for (std::size_t i = shared; i < before.size(); ++i)
            send(before[i], false);
        for (std::size_t i = shared; i < after.size(); ++i)
            send(after[i], true);
    }

    void DragGesture::moved(const ScenePtr& scene, Point2D p, const Modifiers& modifiers)
    {
        if (scene_.lock() != scene)
        {
            updateEntered({}, modifiers);
            scene_ = scene;
        }
        point_ = p;
        if (board_)
        {
            // Ctrl copies, Shift moves, both link; otherwise the first mode that is offered.
            const auto& offered = board_->getTransferModes();
            mode_ = modifiers.control ? (modifiers.shift ? TransferMode::LINK : TransferMode::COPY) : TransferMode::MOVE;
            if ((!modifiers.control && !modifiers.shift) || !offered.contains(*mode_))
                mode_ = offered.empty() ? std::nullopt : std::optional(*offered.begin());
        }
        if (!scene)
        {
            accepted_.reset();
            target_.reset();
            return;
        }
        Node* node = scene->pick(p);
        const auto keep = node != nullptr ? node->weak_from_this().lock() : nullptr;
        updateEntered(Scene::chainOf(node), modifiers);
        if (node != nullptr && node->getScene() != scene.get())
            return;
        if (!board_)
        {
            auto over = mouseEvent(MouseDragEvent::MOUSE_DRAG_OVER, modifiers);
            scene->send(node, over);
            return;
        }
        auto over = event(DragEvent::DRAG_OVER, modifiers);
        scene->send(node, over);
        accepted_ = over.getAcceptedTransferMode();
        target_ = weakTarget(over.getAcceptingObject());
    }

    bool DragGesture::dropped(const Modifiers& modifiers)
    {
        bool completed = false;
        const auto scene = scene_.lock();
        mode_ = accepted_;
        if (scene && accepted_)
        {
            Node* node = scene->pick(point_);
            auto drop = event(DragEvent::DRAG_DROPPED, modifiers);
            drop.acceptTransferModes(*accepted_); // the handler can ask which mode was agreed on, as in JavaFX
            scene->send(node, drop);
            completed = drop.isDropCompleted();
        }
        updateEntered({}, modifiers);
        done(modifiers, completed);
        return completed;
    }

    void DragGesture::cancelled()
    {
        mode_.reset();
        accepted_.reset();
        target_.reset();
        updateEntered({}, {});
        if (board_)
            done({}, false);
    }

    void DragGesture::done(const Modifiers& modifiers, bool completed)
    {
        if (!completed)
            mode_.reset();
        const auto source = source_.lock();
        const auto scene = sourceScene_.lock();
        if (!source || !scene)
            return;
        auto e = event(DragEvent::DRAG_DONE, modifiers);
        event::Event::fireEvent(*source, e);
    }

    void DragGesture::released(const Modifiers& modifiers)
    {
        const auto scene = scene_.lock();
        if (!scene)
            return;
        auto e = mouseEvent(MouseDragEvent::MOUSE_DRAG_RELEASED, modifiers);
        scene->send(scene->pick(point_), e);
    }
    void DragGesture::leave(const Modifiers& modifiers) { updateEntered({}, modifiers); }
}
