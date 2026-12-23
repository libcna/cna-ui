// SPDX-License-Identifier: MIT
#include "CNAUI/animation/Animation.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>

#include "CNAUI/animation/AnimationTimer.hpp"
#include "CNAUI/animation/Interpolator.hpp"
#include "CNAUI/animation/KeyFrame.hpp"
#include "CNAUI/animation/Timeline.hpp"
#include "CNAUI/detail/UiThread.hpp"

namespace cnaui::animation
{
    using util::Duration;

    // ---- Interpolator -------------------------------------------------------------------------

    namespace
    {
        template <typename Curve>
        class CurveInterpolator final : public Interpolator
        {
        public:
            explicit CurveInterpolator(Curve curve) : curve_(std::move(curve)) {}

        protected:
            [[nodiscard]] double curve(double t) const override { return t <= 0 ? 0 : t >= 1 ? 1 : curve_(t); }

        private:
            Curve curve_;
        };
        template <typename Curve>
        InterpolatorPtr make(Curve curve)
        {
            return std::make_shared<CurveInterpolator<Curve>>(std::move(curve));
        }

        class TangentInterpolator final : public Interpolator
        {
        public:
            struct Tangent
            {
                double millis, value;
            };
            TangentInterpolator(Tangent before, Tangent after) : in(before), out(after) {}
            Tangent in, out;

        protected:
            [[nodiscard]] double curve(double t) const override { return t; }
        };

        double bezier(double p1, double p2, double t) { return 3 * (1 - t) * (1 - t) * t * p1 + 3 * (1 - t) * t * t * p2 + t * t * t; }

        /// Constant acceleration for a fifth of the time, then constant speed.
        double easeIn(double t) { return t < 0.2 ? t * t * 25 / 9 : (10 * t - 1) / 9; }
        double easeBoth(double t) { return t < 0.2 ? t * t * 3.125 : t > 0.8 ? 1 - (1 - t) * (1 - t) * 3.125 : 1.25 * t - 0.125; }
    }

    const InterpolatorPtr Interpolator::DISCRETE = make([](double) { return 0.0; });
    const InterpolatorPtr Interpolator::LINEAR = make([](double t) { return t; });
    const InterpolatorPtr Interpolator::EASE_BOTH = make(easeBoth);
    const InterpolatorPtr Interpolator::EASE_IN = make(easeIn);
    const InterpolatorPtr Interpolator::EASE_OUT = make([](double t) { return 1 - easeIn(1 - t); });

    InterpolatorPtr Interpolator::SPLINE(double x1, double y1, double x2, double y2)
    {
        for (const double c : {x1, y1, x2, y2})
            if (!(c >= 0 && c <= 1))
                throw std::invalid_argument("Interpolator.SPLINE: the control points must be from 0 to 1");
        return make([=](double x) {
            // x grows with the parameter, so halving finds it.
            double low = 0, high = 1;
            for (int i = 0; i < 40; ++i)
            {
                const double middle = (low + high) / 2;
                (bezier(x1, x2, middle) < x ? low : high) = middle;
            }
            return bezier(y1, y2, (low + high) / 2);
        });
    }
    InterpolatorPtr Interpolator::TANGENT(Duration t1, double v1, Duration t2, double v2)
    {
        return std::make_shared<TangentInterpolator>(TangentInterpolator::Tangent{t1.toMillis(), v1}, TangentInterpolator::Tangent{t2.toMillis(), v2});
    }

    // ---- KeyFrame -----------------------------------------------------------------------------

    KeyFrame::KeyFrame(Duration time, std::string name, Handler onFinished, std::vector<KeyValue> values)
        : time_(time), name_(std::move(name)), onFinished_(std::move(onFinished)), values_(std::move(values))
    {
        if (time.isUnknown() || time.isIndefinite() || time < Duration::ZERO)
            throw std::invalid_argument("KeyFrame: the time must be known, finite and not negative");
    }

    // ---- Animation ----------------------------------------------------------------------------

    Animation::Animation(double targetFramerate)
        : rate_(this, "rate", 1.0, [this] { updateRate(); }), currentRate_(this, "currentRate", 0.0), cycleDuration_(this, "cycleDuration", Duration::ZERO), totalDuration_(this, "totalDuration", Duration::ZERO),
          currentTime_(this, "currentTime", Duration::ZERO), delay_(this, "delay", Duration::ZERO,
                                                                    [this] {
                                                                        if (getDelay() < Duration::ZERO || getDelay().isUnknown())
                                                                        {
                                                                            setDelay(Duration::ZERO);
                                                                            throw std::invalid_argument("Animation: the delay must not be negative");
                                                                        }
                                                                    }),
          cycleCount_(this, "cycleCount", 1, [this] { updateTotal(); }), autoReverse_(this, "autoReverse", false), status_(this, "status", Status::STOPPED), onFinished_(this, "onFinished", nullptr),
          targetFramerate_(targetFramerate)
    {
    }
    Animation::~Animation() = default;

    void Animation::setCycleDuration(Duration duration)
    {
        if (duration.isUnknown() || duration < Duration::ZERO)
            throw std::invalid_argument("Animation: the duration must be known and not negative");
        cycleDuration_.store(duration);
        offset_ = std::min(offset_, cycle());
        updateTotal();
    }
    void Animation::updateTotal() { totalDuration_.store(cycle() == 0 ? Duration::ZERO : endless() ? Duration::INDEFINITE : Duration(cycle() * std::max(1, getCycleCount()))); }
    void Animation::updateRate() { currentRate_.store(getStatus() == Status::RUNNING ? (reversed() ? -getRate() : getRate()) : 0.0); }

    double Animation::position() const { return (cycleIndex_ == 0 ? 0 : static_cast<double>(cycleIndex_) * cycle()) + offset_; }
    void Animation::setPosition(double position)
    {
        ++revision_;
        const double length = cycle();
        if (position >= total() && !std::isinf(total()))
            toEdge(true);
        else if (std::isinf(position)) // there is no end, so the end of a cycle has to do
        {
            cycleIndex_ = 0;
            offset_ = std::isinf(length) ? 0 : length;
        }
        else
        {
            // The moment between two cycles belongs to the first one.
            cycleIndex_ = std::isinf(length) || length == 0 ? 0 : std::max(0LL, static_cast<long long>(std::ceil(position / length)) - 1);
            offset_ = cycleIndex_ == 0 ? position : std::clamp(position - static_cast<double>(cycleIndex_) * length, 0.0, length);
        }
        currentTime_.store(Duration(timeOf(offset_)));
        updateRate();
        edge_ = offset_ == (getRate() < 0 ? length : 0) ? Edge::Start : Edge::None;
    }
    void Animation::toEdge(bool end)
    {
        cycleIndex_ = end && !endless() ? std::max(1, getCycleCount()) - 1 : 0;
        offset_ = end ? cycle() : 0;
        currentTime_.store(Duration(timeOf(offset_)));
        edge_ = Edge::Start;
        updateRate();
    }

    void Animation::setStatus(Status status)
    {
        if (status == getStatus())
            return;
        if (parent_ == nullptr && status == Status::RUNNING)
        {
            lastTick_ = -1;
            // The timer owns the animation while it runs.
            timer_ = detail::UiThread::instance().addTimer([this, self = weak_from_this().lock()](long long now) { tick(now); });
        }
        const auto self = weak_from_this().lock();
        if (status != Status::RUNNING)
            timer_ = {};
        status_.store(status);
        updateRate();
        statusChanged();
    }

    void Animation::checkFree() const
    {
        if (parent_ != nullptr)
            throw std::logic_error("Animation: it is part of another animation, which must be used instead");
    }

    void Animation::play()
    {
        checkFree();
        if (getStatus() == Status::RUNNING)
            return;
        if (getStatus() == Status::STOPPED)
        {
            if (cycle() == 0)
                return finish();
            if (finished_)
                toEdge(getRate() < 0);
            finished_ = false;
            prepare();
            if (!startable_) // a transition without its node stays stopped, as in JavaFX
                return;
            delayLeft_ = getDelay().toMillis();
            if (delayLeft_ == 0 && edge_ == Edge::None)
                showTime(timeOf(offset_));
        }
        setStatus(Status::RUNNING);
    }
    void Animation::pause()
    {
        checkFree();
        if (getStatus() != Status::RUNNING)
            return;
        ++revision_;
        setStatus(Status::PAUSED);
    }
    void Animation::stop()
    {
        checkFree();
        if (getStatus() == Status::STOPPED)
            return;
        const auto self = weak_from_this().lock();
        ++revision_;
        finished_ = true;
        setStatus(Status::STOPPED);
        toEdge(false);
    }
    void Animation::jumpTo(Duration time)
    {
        checkFree();
        if (time.isUnknown())
            throw std::invalid_argument("Animation.jumpTo: the time is unknown");
        finished_ = false;
        setPosition(std::clamp(time.toMillis(), 0.0, total()));
        if (getStatus() != Status::STOPPED)
            showTime(timeOf(offset_));
    }
    void Animation::jumpTo(const std::string& cuePoint)
    {
        if (cuePoint == "start")
            jumpTo(Duration::ZERO);
        else if (cuePoint == "end")
            jumpTo(getTotalDuration());
        else if (const auto* time = cuePoints_.get(cuePoint))
            jumpTo(*time);
    }
    void Animation::playFrom(Duration time)
    {
        jumpTo(time);
        play();
    }
    void Animation::playFrom(const std::string& cuePoint)
    {
        jumpTo(cuePoint);
        play();
    }
    void Animation::playFromStart()
    {
        stop();
        setRate(std::abs(getRate()));
        jumpTo(Duration::ZERO);
        play();
    }

    void Animation::tick(long long now)
    {
        double passed = lastTick_ < 0 ? 0 : static_cast<double>(now - lastTick_) / 1e6;
        if (lastTick_ >= 0 && targetFramerate_ > 0 && passed < 1000 / targetFramerate_)
            return;
        lastTick_ = now;
        const double wait = std::min(delayLeft_, passed);
        delayLeft_ -= wait;
        passed -= wait;
        if (delayLeft_ > 0)
            return;
        if (move(passed * std::abs(getRate()), getRate() >= 0))
            finish();
    }

    bool Animation::move(double left, bool forward)
    {
        const auto started = revision_;
        while (true)
        {
            const double room = forward ? cycle() - offset_ : offset_, step = std::min(left, room);
            if (step > 0 || edge_ == Edge::Start)
            {
                const double from = timeOf(offset_);
                offset_ = step == room ? (forward ? cycle() : 0) : forward ? offset_ + step : offset_ - step;
                const double to = timeOf(offset_);
                currentTime_.store(Duration(to));
                passTime(from, to, std::exchange(edge_, Edge::None));
                if (revision_ != started)
                    return false;
            }
            left -= step;
            if (step < room)
                return false;
            if (lastCycle(forward))
                return true;
            if (left <= 0)
                return false; // the next cycle begins in the next frame
            cycleIndex_ += forward ? 1 : -1;
            offset_ = forward ? 0 : cycle();
            edge_ = isAutoReverse() ? Edge::Turn : Edge::Start;
            updateRate();
        }
    }

    void Animation::finish()
    {
        const auto self = weak_from_this().lock();
        ++revision_;
        finished_ = true;
        setStatus(Status::STOPPED);
        event::ActionEvent event;
        if (const auto handler = getOnFinished())
            handler(event);
    }

    // ---- AnimationTimer -----------------------------------------------------------------------

    void AnimationTimer::start()
    {
        timer_ = detail::UiThread::instance().addTimer([this, self = weak_from_this().lock()](long long now) { handle(now); });
    }
    void AnimationTimer::stop()
    {
        const auto self = weak_from_this().lock();
        timer_ = {};
    }

    // ---- Timeline -----------------------------------------------------------------------------

    void Timeline::initialize(std::vector<KeyFrame> keyFrames)
    {
        changes_ = keyFrames_.addListener([this](const collections::ListChangeListener<KeyFrame>::Change&) {
            Duration end = Duration::ZERO;
            for (const auto& frame : keyFrames_)
            {
                end = std::max(end, frame.getTime(), [](Duration a, Duration b) { return a < b; });
                if (!frame.getName().empty())
                    getCuePoints().put(frame.getName(), frame.getTime());
            }
            setCycleDuration(end);
        });
        keyFrames_.setAll(std::move(keyFrames));
    }

    void Timeline::prepare()
    {
        tracks_.clear();
        moments_.clear();
        std::vector<KeyFrame> frames(keyFrames_.begin(), keyFrames_.end());
        std::ranges::stable_sort(frames, [](const KeyFrame& a, const KeyFrame& b) { return a.getTime() < b.getTime(); });
        for (const auto& frame : frames)
        {
            const double time = frame.getTime().toMillis();
            if (frame.getOnFinished())
                moments_.push_back({time, frame.getOnFinished()});
            for (const auto& value : frame.getValues())
            {
                const auto& target = value.target();
                if (target->property() == nullptr)
                    continue;
                auto track = std::ranges::find_if(tracks_, [&](const Track& t) { return t.keys.front().target->property() == target->property(); });
                if (track == tracks_.end())
                {
                    track = tracks_.insert(track, Track());
                    if (time > 0)
                        track->keys.push_back({0, target->current()});
                }
                if (!track->keys.empty() && track->keys.back().time == time)
                    track->keys.back().target = target; // the later one counts
                else
                    track->keys.push_back({time, target});
            }
        }
    }

    void Timeline::showTime(double time)
    {
        const auto started = revision();
        for (std::size_t i = 0; i < tracks_.size() && revision() == started; ++i)
        {
            const auto& keys = tracks_[i].keys;
            const auto next = std::ranges::find_if(keys, [&](const Track::Key& key) { return key.time > time; });
            // Targets are held here, for a listener may play the time line anew.
            const auto from = next == keys.begin() ? keys.front() : *std::prev(next);
            const auto to = next == keys.end() ? from : *next;
            if (to.target->property() == nullptr)
                continue;
            const double length = to.time - from.time;
            to.target->show(*from.target, length > 0 ? (time - from.time) / length : 1, length);
        }
    }

    void Timeline::passTime(double from, double to, Edge edge)
    {
        const bool forward = to > from || (to == from && getRate() >= 0);
        std::vector<Moment> passed;
        for (const auto& moment : moments_)
            if ((edge == Edge::Start && moment.time == from) || (forward ? moment.time > from && moment.time <= to : moment.time < from && moment.time >= to))
                passed.push_back(moment);
        if (!forward)
            std::ranges::reverse(passed);
        const auto started = revision();
        for (const auto& moment : passed)
        {
            showTime(moment.time);
            storeCurrentTime(moment.time);
            event::ActionEvent event;
            moment.handler.handle(event);
            if (revision() != started)
                return;
        }
        storeCurrentTime(to);
        showTime(to);
    }
}

namespace cnaui::detail
{
    bool interpolateTangents(const animation::Interpolator& start, double from, const animation::Interpolator& end, double to, double fraction, double millis, double& result)
    {
        const auto* out = dynamic_cast<const animation::TangentInterpolator*>(&start);
        const auto* in = dynamic_cast<const animation::TangentInterpolator*>(&end);
        if (out == nullptr && in == nullptr)
            return false;
        // The control points lie on the tangents at a third of the time; without a tangent the value rests.
        const double p1 = out != nullptr && out->out.millis > 0 ? from + (out->out.value - from) * millis / 3 / out->out.millis : from;
        const double p2 = in != nullptr && in->in.millis > 0 ? to + (in->in.value - to) * millis / 3 / in->in.millis : to;
        const double t = fraction, u = 1 - t;
        result = u * u * u * from + 3 * u * u * t * p1 + 3 * u * t * t * p2 + t * t * t * to;
        return true;
    }
}
