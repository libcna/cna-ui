// SPDX-License-Identifier: MIT
#pragma once

#include <memory>
#include <string>

#include "CNAUI/collections/ObservableMap.hpp"
#include "CNAUI/detail/PropertyMacros.hpp"
#include "CNAUI/event/ActionEvent.hpp"
#include "CNAUI/event/EventHandler.hpp"
#include "CNAUI/util/Duration.hpp"

namespace cnaui::animation
{
    /// Something that changes with time, advanced once per frame on the UI thread. An animation that
    /// is made with std::make_shared stays alive while it runs, even if nobody else holds it.
    class Animation : public std::enable_shared_from_this<Animation>
    {
    public:
        enum class Status { PAUSED, RUNNING, STOPPED };
        /// Cycle count of an animation that repeats until it is stopped.
        static constexpr int INDEFINITE = -1;

        Animation(const Animation&) = delete;
        Animation& operator=(const Animation&) = delete;
        virtual ~Animation();

        /// Speed and direction: 1 is normal, -1 backwards, 2 twice as fast.
        CNAUI_PROPERTY(double, Rate, rate)
        /// The rate at the moment: 0 if nothing moves, negative in a reversed cycle.
        CNAUI_READ_ONLY_PROPERTY(double, CurrentRate, currentRate)
        CNAUI_READ_ONLY_PROPERTY(util::Duration, CycleDuration, cycleDuration)
        /// The duration of all cycles, without the delay.
        CNAUI_READ_ONLY_PROPERTY(util::Duration, TotalDuration, totalDuration)
        /// The time within the cycle.
        CNAUI_READ_ONLY_PROPERTY(util::Duration, CurrentTime, currentTime)
        /// How long it waits after play(). A negative value throws std::invalid_argument and sets 0.
        CNAUI_PROPERTY(util::Duration, Delay, delay)
        CNAUI_PROPERTY(int, CycleCount, cycleCount)
        /// Whether every other cycle runs backwards.
        CNAUI_BOOL_PROPERTY(AutoReverse, autoReverse)
        CNAUI_READ_ONLY_PROPERTY(Status, Status, status)
        CNAUI_PROPERTY(event::EventHandler<event::ActionEvent>, OnFinished, onFinished)
        /// Named positions for jumpTo() and playFrom(). "start" and "end" always exist.
        [[nodiscard]] collections::ObservableMap<std::string, util::Duration>& getCuePoints() { return cuePoints_; }
        /// The number of steps per second, or 0 for one in each frame.
        [[nodiscard]] double getTargetFramerate() const { return targetFramerate_; }

        /// Moves to a time of the whole animation. Unless it is stopped, the values are shown.
        void jumpTo(util::Duration time);
        /// An unknown name does nothing.
        void jumpTo(const std::string& cuePoint);
        /// Runs from the current position, or from the start if it has run to the end or was stopped.
        void play();
        void playFrom(util::Duration time);
        void playFrom(const std::string& cuePoint);
        void playFromStart();
        void pause();
        /// Ends and goes back to the start. The animated values stay as they are.
        void stop();

    protected:
        explicit Animation(double targetFramerate = 0);
        void setCycleDuration(util::Duration duration);

        /// Where a stretch of time begins.
        enum class Edge
        {
            None,  ///< where the last one ended
            Start, ///< at the end of a cycle that nothing has been shown of
            Turn   ///< at the end of a cycle where the direction changes
        };
        /// Before the animation starts: remember the values that things have now.
        virtual void prepare() {}
        /// Set by prepare(): an animation that has nothing to act on does not start.
        bool startable_ = true;
        /// Shows the state at @p time milliseconds of the cycle.
        virtual void showTime(double time) = 0;
        /// Time passes from one moment of the cycle to another, which may be before the first.
        virtual void passTime(double, double to, Edge) { showTime(to); }
        virtual void statusChanged() {}
        /// Changes whenever the animation is stopped or moved, which a handler may do in passTime().
        [[nodiscard]] unsigned revision() const { return revision_; }
        /// Shows @p time as the current time, for handlers in the middle of a step.
        void storeCurrentTime(double time) { currentTime_.store(util::Duration(time)); }

    private:
        friend class ParentAnimation;
        [[nodiscard]] double cycle() const { return getCycleDuration().toMillis(); }
        [[nodiscard]] bool endless() const { return getCycleCount() == INDEFINITE; }
        [[nodiscard]] double total() const { return getTotalDuration().toMillis(); }
        [[nodiscard]] double position() const;
        [[nodiscard]] bool reversed() const { return isAutoReverse() && cycleIndex_ % 2 != 0; }
        [[nodiscard]] double timeOf(double offset) const { return reversed() ? cycle() - offset : offset; }
        [[nodiscard]] bool lastCycle(bool forward) const { return forward ? !endless() && cycleIndex_ + 1 >= getCycleCount() : cycleIndex_ == 0; }
        void setPosition(double position);
        void toEdge(bool end);
        void updateTotal();
        void updateRate();
        void setStatus(Status status);
        void checkFree() const;
        void tick(long long now);
        /// Moves by an amount of time; true if this was the end.
        bool move(double by, bool forward);
        void finish();

        css::OwnedProperty<double> rate_;
        css::StoredProperty<double> currentRate_;
        css::StoredProperty<util::Duration> cycleDuration_, totalDuration_, currentTime_;
        css::OwnedProperty<util::Duration> delay_;
        css::OwnedProperty<int> cycleCount_;
        css::OwnedProperty<bool> autoReverse_;
        css::StoredProperty<Status> status_;
        css::OwnedProperty<event::EventHandler<event::ActionEvent>> onFinished_;
        collections::ObservableMap<std::string, util::Duration> cuePoints_;
        double targetFramerate_;
        long long cycleIndex_ = 0;
        double offset_ = 0; ///< from the side where the cycle starts, 0 to cycle()
        double delayLeft_ = 0;
        long long lastTick_ = -1;
        Edge edge_ = Edge::Start;
        bool finished_ = false; ///< play() starts anew
        unsigned revision_ = 0;
        const Animation* parent_ = nullptr; ///< a SequentialTransition or ParallelTransition
        util::ScopedSubscription timer_;
    };
}
