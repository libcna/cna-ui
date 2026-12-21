// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/animation/Animation.hpp"
#include "CNAUI/animation/KeyFrame.hpp"
#include "CNAUI/collections/ObservableList.hpp"

namespace cnaui::animation
{
    /// Changes properties from key frame to key frame. A property without a value at time 0 starts
    /// with the one it has when the time line is played.
    class Timeline final : public Animation
    {
    public:
        explicit Timeline(std::same_as<KeyFrame> auto... keyFrames) : Timeline(0.0, std::move(keyFrames)...) {}
        explicit Timeline(double targetFramerate, std::same_as<KeyFrame> auto... keyFrames) : Animation(targetFramerate)
        {
            initialize({std::move(keyFrames)...});
        }
        /// In any order. Changes take effect when the time line is played the next time.
        [[nodiscard]] collections::ObservableList<KeyFrame>& getKeyFrames() { return keyFrames_; }

    protected:
        void prepare() override;
        void showTime(double time) override;
        void passTime(double from, double to, Edge edge) override;

    private:
        struct Track
        {
            struct Key
            {
                double time;
                std::shared_ptr<const detail::KeyTarget> target;
            };
            std::vector<Key> keys; ///< one property, sorted by time, from time 0 on
        };
        struct Moment
        {
            double time;
            KeyFrame::Handler handler;
        };
        void initialize(std::vector<KeyFrame> keyFrames);
        collections::ObservableList<KeyFrame> keyFrames_;
        std::vector<Track> tracks_;
        std::vector<Moment> moments_;
        util::ScopedSubscription changes_;
    };
}
