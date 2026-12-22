// SPDX-License-Identifier: MIT
#pragma once

#include <memory>

#include "CNAUI/geometry/Point2D.hpp"
#include "CNAUI/scene/input/PickResult.hpp"

namespace cnaui::scene::input
{
    /// One finger on a touch screen, as part of a TouchEvent.
    class TouchPoint
    {
    public:
        enum class State { PRESSED, MOVED, STATIONARY, RELEASED };
        /// @internal Who gets the events of a finger; shared by all its touch points.
        struct Grab
        {
            std::weak_ptr<Node> node;
            bool active = false;
        };
        TouchPoint(int id, State state, geometry::Point2D scene, geometry::Point2D screen, std::shared_ptr<Node> target, std::shared_ptr<Grab> grab = nullptr)
            : id_(id), state_(state), scene_(scene), screen_(screen), target_(std::move(target)), grab_(grab ? std::move(grab) : std::make_shared<Grab>())
        {
        }

        /// The same number from TOUCH_PRESSED to TOUCH_RELEASED; numbers begin with 1.
        [[nodiscard]] int getId() const { return id_; }
        [[nodiscard]] State getState() const { return state_; }
        /// In the coordinates of the source of the event.
        [[nodiscard]] double getX() const { return local().getX(); }
        [[nodiscard]] double getY() const { return local().getY(); }
        [[nodiscard]] double getSceneX() const { return scene_.getX(); }
        [[nodiscard]] double getSceneY() const { return scene_.getY(); }
        [[nodiscard]] double getScreenX() const { return screen_.getX(); }
        [[nodiscard]] double getScreenY() const { return screen_.getY(); }
        /// The node that gets the events of this finger, or nullptr for the scene.
        [[nodiscard]] Node* getTarget() const { return target_.get(); }
        /// Whether the target is @p node or inside it.
        [[nodiscard]] bool belongsTo(const Node* node) const;
        [[nodiscard]] PickResult getPickResult() const;

        /// The node that gets all events of this finger wherever it moves: at first the one that was touched.
        [[nodiscard]] Node* getGrabbed() const { return grab_->active ? grab_->node.lock().get() : nullptr; }
        /// From the next event on, everything goes to the source of the event, or to another node.
        void grab() const;
        void grab(Node* node) const;
        /// From the next event on, everything goes to the node under the finger.
        void ungrab() const { grab_->active = false; }

    private:
        friend class TouchEvent;
        [[nodiscard]] geometry::Point2D local() const;
        int id_;
        State state_;
        geometry::Point2D scene_, screen_;
        std::shared_ptr<Node> target_;
        std::shared_ptr<Grab> grab_;
        Node* source_ = nullptr;
    };
}
