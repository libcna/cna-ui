// SPDX-License-Identifier: MIT
#pragma once

#include <map>
#include <optional>

#include "CNAUI/detail/UiThread.hpp"
#include "CNAUI/scene/Scene.hpp"

namespace cnaui::detail
{
    /// Turns the fingers on a scene into touch events and recognizes gestures: scrolling with any number of
    /// fingers, zooming and rotating with at least two, and swiping.
    class TouchGestures
    {
    public:
        using Modifiers = scene::input::Modifiers;
        using Point2D = geometry::Point2D;
        /// @return whether a handler used one of the events.
        bool update(scene::Scene& scene, const std::vector<TouchInput>& fingers, const Modifiers& modifiers);

    private:
        struct Finger
        {
            int id; ///< of the platform
            int number;
            Point2D position;
            std::shared_ptr<scene::input::TouchPoint::Grab> grab;
        };
        /// Scrolling, zooming or rotating.
        struct Gesture
        {
            bool running = false;
            double x = 0, y = 0; ///< since it began: the movement, the factor or the angle
        };
        bool sendTouches(scene::Scene& scene, const std::vector<TouchInput>& fingers, const Modifiers& modifiers);
        bool fire(scene::Scene& scene, event::Event& event) const;
        /// Begins to measure anew, because a finger came or left.
        void restart(scene::Scene& scene);
        bool finish(scene::Scene& scene, const Modifiers& modifiers);
        bool move(scene::Scene& scene, const Modifiers& modifiers);
        [[nodiscard]] Point2D center() const;
        [[nodiscard]] double spread(Point2D center) const;

        std::vector<Finger> fingers_;
        int lastSet_ = 0;
        std::weak_ptr<scene::Node> target_;
        Gesture scroll_, zoom_, rotation_;
        std::map<int, Point2D> before_; ///< positions at the last step
        Point2D lastCenter_;
        UiThread::Clock::time_point since_;
        Point2D travelled_; ///< of the center, since the first finger
        int mostFingers_ = 0;
    };
}
