// SPDX-License-Identifier: MIT
#include "TouchGestures.hpp"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace cnaui::scene::input
{
    geometry::Point2D TouchPoint::local() const { return source_ != nullptr ? source_->sceneToLocal(scene_, true) : scene_; }
    bool TouchPoint::belongsTo(const Node* node) const
    {
        for (const Node* n = target_.get(); n != nullptr; n = n->getParent())
            if (n == node)
                return true;
        return false;
    }
    PickResult TouchPoint::getPickResult() const
    {
        const Scene* scene = target_ ? target_->getScene() : nullptr;
        Node* node = scene != nullptr ? scene->pickNode(scene_) : nullptr;
        return {node, node != nullptr ? node->sceneToLocal(scene_, true) : scene_};
    }
    void TouchPoint::grab() const { grab(source_); }
    void TouchPoint::grab(Node* node) const
    {
        grab_->active = true;
        grab_->node = node != nullptr ? node->weak_from_this() : std::weak_ptr<Node>();
    }
    TouchPoint TouchEvent::here(TouchPoint point) const
    {
        point.source_ = dynamic_cast<Node*>(getSource());
        return point;
    }
}

namespace cnaui::detail
{
    using scene::input::RotateEvent;
    using scene::input::ScrollEvent;
    using scene::input::SwipeEvent;
    using scene::input::TouchEvent;
    using scene::input::TouchPoint;
    using scene::input::ZoomEvent;
    using State = TouchPoint::State;

    namespace
    {
        constexpr double SCROLL_BEGINS = 10;   // units; less is a finger that is not quite still
        constexpr double ZOOM_BEGINS = 0.1;    // of the distance
        constexpr double ROTATION_BEGINS = 5;  // degrees
        constexpr double SWIPE_LENGTH = 50;
        constexpr auto SWIPE_TIME = std::chrono::milliseconds(400);

        double angleOf(geometry::Point2D v) { return std::atan2(v.getY(), v.getX()) * 180 / std::numbers::pi; }
    }

    bool TouchGestures::fire(scene::Scene& scene, event::Event& event) const
    {
        const auto node = target_.lock();
        event::Event::fireEvent(node ? static_cast<event::EventTarget&>(*node) : scene, event);
        return event.isConsumed();
    }

    geometry::Point2D TouchGestures::center() const
    {
        Point2D sum;
        for (const auto& finger : fingers_)
            sum = sum + finger.position;
        return fingers_.empty() ? lastCenter_ : sum * (1.0 / static_cast<double>(fingers_.size()));
    }
    double TouchGestures::spread(Point2D center) const
    {
        double sum = 0;
        for (const auto& finger : fingers_)
            sum += finger.position.distance(center);
        return fingers_.empty() ? 0 : sum / static_cast<double>(fingers_.size());
    }

    bool TouchGestures::sendTouches(scene::Scene& scene, const std::vector<TouchInput>& inputs, const Modifiers& modifiers)
    {
        std::vector<TouchPoint> points;
        for (const auto& input : inputs)
        {
            auto known = std::ranges::find(fingers_, input.id, &Finger::id);
            if (known == fingers_.end())
            {
                int number = 1;
                while (std::ranges::find(fingers_, number, &Finger::number) != fingers_.end())
                    ++number;
                auto grab = std::make_shared<TouchPoint::Grab>();
                if (auto* node = scene.pickNode(input.position))
                    grab->node = node->weak_from_this();
                grab->active = true;
                known = fingers_.insert(fingers_.end(), {input.id, number, input.position, std::move(grab)});
            }
            known->position = input.position;
            std::shared_ptr<scene::Node> target;
            if (known->grab->active)
                target = known->grab->node.lock();
            else if (auto* node = scene.pickNode(input.position))
                target = node->shared_from_this();
            points.emplace_back(known->number, input.state, input.position, scene.sceneToScreen(input.position), std::move(target), known->grab);
        }
        const int set = ++lastSet_;
        bool used = false;
        for (const auto& point : points)
        {
            const auto& type = point.getState() == State::PRESSED    ? TouchEvent::TOUCH_PRESSED
                               : point.getState() == State::MOVED    ? TouchEvent::TOUCH_MOVED
                               : point.getState() == State::RELEASED ? TouchEvent::TOUCH_RELEASED
                                                                     : TouchEvent::TOUCH_STATIONARY;
            TouchEvent event(type, point, points, set, modifiers);
            auto* target = point.getTarget();
            event::Event::fireEvent(target != nullptr ? static_cast<event::EventTarget&>(*target) : scene, event);
            used = used || event.isConsumed();
        }
        return used;
    }

    void TouchGestures::restart(scene::Scene& scene)
    {
        before_.clear();
        for (const auto& finger : fingers_)
            before_[finger.number] = finger.position;
        lastCenter_ = center();
        scroll_ = {};
        zoom_ = {false, 1, 0};
        rotation_ = {};
        auto* node = scene.pickNode(lastCenter_);
        target_ = node != nullptr ? node->weak_from_this() : std::weak_ptr<scene::Node>();
    }

    bool TouchGestures::finish(scene::Scene& scene, const Modifiers& modifiers)
    {
        const Point2D p = lastCenter_, screen = scene.sceneToScreen(p);
        bool used = false;
        if (std::exchange(scroll_.running, false))
        {
            ScrollEvent event(ScrollEvent::SCROLL_FINISHED, p, screen, 0, 0, scroll_.x, scroll_.y, static_cast<int>(before_.size()), modifiers, true, false);
            used = fire(scene, event) || used;
        }
        if (std::exchange(zoom_.running, false))
        {
            ZoomEvent event(ZoomEvent::ZOOM_FINISHED, p, screen, 1, zoom_.x, modifiers);
            used = fire(scene, event) || used;
        }
        if (std::exchange(rotation_.running, false))
        {
            RotateEvent event(RotateEvent::ROTATION_FINISHED, p, screen, 0, rotation_.x, modifiers);
            used = fire(scene, event) || used;
        }
        return used;
    }

    bool TouchGestures::move(scene::Scene& scene, const Modifiers& modifiers)
    {
        const Point2D p = center(), screen = scene.sceneToScreen(p), by = p - lastCenter_;
        const int count = static_cast<int>(fingers_.size());
        bool used = false;

        // Each gesture begins after a small movement, which the first event includes.
        double factor = 1, angle = 0;
        if (count > 1)
        {
            double old = 0;
            for (const auto& finger : fingers_)
            {
                const Point2D was = before_[finger.number] - lastCenter_, is = finger.position - p;
                old += was.magnitude() / count;
                if (was.magnitude() > 1 && is.magnitude() > 1)
                    angle += std::remainder(angleOf(is) - angleOf(was), 360) / count;
            }
            if (const double now = spread(p); old > 1 && now > 1)
                factor = now / old;
        }
        travelled_ = travelled_ + by;
        lastCenter_ = p;
        for (const auto& finger : fingers_)
            before_[finger.number] = finger.position;

        scroll_.x += by.getX();
        scroll_.y += by.getY();
        const bool scrollBegins = !scroll_.running && std::hypot(scroll_.x, scroll_.y) > SCROLL_BEGINS;
        if (scrollBegins)
        {
            scroll_.running = true;
            ScrollEvent event(ScrollEvent::SCROLL_STARTED, p, screen, 0, 0, 0, 0, count, modifiers, true, false);
            used = fire(scene, event) || used;
        }
        if (scroll_.running && (by.getX() != 0 || by.getY() != 0))
        {
            const double dx = scrollBegins ? scroll_.x : by.getX(), dy = scrollBegins ? scroll_.y : by.getY();
            ScrollEvent event(ScrollEvent::SCROLL, p, screen, dx, dy, scroll_.x, scroll_.y, count, modifiers, true, false);
            used = fire(scene, event) || used;
        }

        zoom_.x *= factor;
        const bool zoomBegins = !zoom_.running && std::abs(zoom_.x - 1) > ZOOM_BEGINS;
        if (zoomBegins)
        {
            zoom_.running = true;
            ZoomEvent event(ZoomEvent::ZOOM_STARTED, p, screen, 1, 1, modifiers);
            used = fire(scene, event) || used;
        }
        if (zoom_.running && factor != 1)
        {
            ZoomEvent event(ZoomEvent::ZOOM, p, screen, zoomBegins ? zoom_.x : factor, zoom_.x, modifiers);
            used = fire(scene, event) || used;
        }

        rotation_.x += angle;
        const bool rotationBegins = !rotation_.running && std::abs(rotation_.x) > ROTATION_BEGINS;
        if (rotationBegins)
        {
            rotation_.running = true;
            RotateEvent event(RotateEvent::ROTATION_STARTED, p, screen, 0, 0, modifiers);
            used = fire(scene, event) || used;
        }
        if (rotation_.running && angle != 0)
        {
            RotateEvent event(RotateEvent::ROTATE, p, screen, rotationBegins ? rotation_.x : angle, rotation_.x, modifiers);
            used = fire(scene, event) || used;
        }
        return used;
    }

    bool TouchGestures::update(scene::Scene& scene, const std::vector<TouchInput>& inputs, const Modifiers& modifiers)
    {
        if (std::ranges::all_of(inputs, [](const TouchInput& input) { return input.state == State::STATIONARY; }))
            return false;
        const auto now = UiThread::instance().frameTime();
        if (fingers_.empty())
        {
            since_ = now;
            travelled_ = {};
            mostFingers_ = 0;
        }
        const auto numberBefore = fingers_.size();
        bool used = sendTouches(scene, inputs, modifiers);
        const bool came = fingers_.size() != numberBefore;
        mostFingers_ = std::max(mostFingers_, static_cast<int>(fingers_.size()));
        if (!came) // what a finger does while another one arrives is no gesture
            used = move(scene, modifiers) || used;
        const auto left = std::erase_if(fingers_, [&](const Finger& finger) {
            const auto input = std::ranges::find(inputs, finger.id, &TouchInput::id);
            return input == inputs.end() || input->state == State::RELEASED;
        });
        if (!came && left == 0)
            return used;
        used = finish(scene, modifiers) || used;
        if (fingers_.empty())
        {
            const double dx = travelled_.getX(), dy = travelled_.getY(), along = std::max(std::abs(dx), std::abs(dy)), across = std::min(std::abs(dx), std::abs(dy));
            if (now - since_ <= SWIPE_TIME && along >= SWIPE_LENGTH && across <= along / 2)
            {
                const bool sideways = std::abs(dx) > std::abs(dy);
                const auto& type = sideways ? (dx < 0 ? SwipeEvent::SWIPE_LEFT : SwipeEvent::SWIPE_RIGHT) : (dy < 0 ? SwipeEvent::SWIPE_UP : SwipeEvent::SWIPE_DOWN);
                SwipeEvent event(type, lastCenter_, scene.sceneToScreen(lastCenter_), mostFingers_, modifiers);
                used = fire(scene, event) || used;
            }
            target_.reset();
        }
        else
            restart(scene);
        return used;
    }
}
