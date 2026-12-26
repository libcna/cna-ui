// SPDX-License-Identifier: MIT
#include <algorithm>
#include <cmath>
#include <limits>
#include <numbers>
#include <stdexcept>

#include "CNAUI/animation/FadeTransition.hpp"
#include "CNAUI/animation/FillTransition.hpp"
#include "CNAUI/animation/ParallelTransition.hpp"
#include "CNAUI/animation/PathTransition.hpp"
#include "CNAUI/animation/PauseTransition.hpp"
#include "CNAUI/animation/RotateTransition.hpp"
#include "CNAUI/animation/ScaleTransition.hpp"
#include "CNAUI/animation/SequentialTransition.hpp"
#include "CNAUI/animation/StrokeTransition.hpp"
#include "CNAUI/animation/TranslateTransition.hpp"

namespace cnaui::animation
{
    using scene::NodePtr;
    using scene::shape::Shape;
    using util::Duration;

    namespace
    {
        constexpr double NONE = std::numeric_limits<double>::quiet_NaN();
        double startOf(double from, double current) { return std::isnan(from) ? current : from; }
        double endOf(double start, double to, double by) { return std::isnan(to) ? start + by : to; }
        double between(double start, double end, double fraction) { return start + (end - start) * fraction; }
    }

    void Transition::showTime(double time)
    {
        const double length = getCycleDuration().toMillis();
        const double fraction = length > 0 && !std::isinf(length) ? time / length : 0;
        interpolate((getInterpolator() ? getInterpolator() : Interpolator::LINEAR)->interpolate(0.0, 1.0, fraction));
    }

    // ---- transitions of one node --------------------------------------------------------------

    PauseTransition::PauseTransition(Duration duration) : duration_(this, "duration", duration, [this] { setCycleDuration(getDuration()); }) { setCycleDuration(duration); }

    FadeTransition::FadeTransition(Duration duration, NodePtr node)
        : node_(this, "node", std::move(node)), duration_(this, "duration", duration, [this] { setCycleDuration(getDuration()); }), fromValue_(this, "fromValue", NONE), toValue_(this, "toValue", NONE),
          byValue_(this, "byValue", 0, [this] {
              if (std::isnan(getByValue())) // no number is no step, as in JavaFX
                  setByValue(0);
          })
    {
        setCycleDuration(duration);
    }
    void FadeTransition::prepare()
    {
        target_ = getNode() ? getNode() : getParentTargetNode(); startable_ = target_ != nullptr;
        if (!target_)
            return;
        start_ = std::clamp(startOf(getFromValue(), target_->getOpacity()), 0.0, 1.0);
        end_ = std::clamp(endOf(start_, getToValue(), getByValue()), 0.0, 1.0);
    }
    void FadeTransition::interpolate(double fraction)
    {
        if (target_)
            target_->setOpacity(std::clamp(between(start_, end_, fraction), 0.0, 1.0));
    }

    RotateTransition::RotateTransition(Duration duration, NodePtr node)
        : node_(this, "node", std::move(node)), duration_(this, "duration", duration, [this] { setCycleDuration(getDuration()); }), fromAngle_(this, "fromAngle", NONE), toAngle_(this, "toAngle", NONE),
          byAngle_(this, "byAngle", 0, [this] {
              if (std::isnan(getByAngle())) // no number is no step, as in JavaFX
                  setByAngle(0);
          }),
          axis_(this, "axis", std::nullopt)
    {
        setCycleDuration(duration);
    }
    void RotateTransition::prepare()
    {
        target_ = getNode() ? getNode() : getParentTargetNode(); startable_ = target_ != nullptr;
        if (!target_)
            return;
        start_ = startOf(getFromAngle(), target_->getRotate());
        end_ = endOf(start_, getToAngle(), getByAngle());
    }
    void RotateTransition::interpolate(double fraction)
    {
        if (!target_)
            return;
        if (const auto& axis = getAxis()) // as JavaFX 21 does (tools/javafx-probes/DepthTestLab)
            target_->setRotationAxis(*axis);
        target_->setRotate(between(start_, end_, fraction));
    }

#define CNAUI_XYZ_TRANSITION(Name, X, Y, Z)                                                                                                                                       \
    Name##Transition::Name##Transition(Duration duration, NodePtr node)                                                                                                            \
        : node_(this, "node", std::move(node)), duration_(this, "duration", duration, [this] { setCycleDuration(getDuration()); }), fromX_(this, "fromX", NONE), fromY_(this, "fromY", NONE), \
          toX_(this, "toX", NONE), toY_(this, "toY", NONE), byX_(this, "byX", 0, [this] { if (std::isnan(getByX())) setByX(0); }), byY_(this, "byY", 0, [this] { if (std::isnan(getByY())) setByY(0); }), \
          fromZ_(this, "fromZ", NONE), toZ_(this, "toZ", NONE), byZ_(this, "byZ", 0, [this] { if (std::isnan(getByZ())) setByZ(0); })                                              \
    {                                                                                                                                                                              \
        setCycleDuration(duration);                                                                                                                                                \
    }                                                                                                                                                                              \
    void Name##Transition::prepare()                                                                                                                                               \
    {                                                                                                                                                                              \
        target_ = getNode() ? getNode() : getParentTargetNode(); startable_ = target_ != nullptr;                                                                                  \
        if (!target_)                                                                                                                                                              \
            return;                                                                                                                                                                \
        startX_ = startOf(getFromX(), target_->get##X());                                                                                                                          \
        startY_ = startOf(getFromY(), target_->get##Y());                                                                                                                          \
        startZ_ = startOf(getFromZ(), target_->get##Z());                                                                                                                          \
        endX_ = endOf(startX_, getToX(), getByX());                                                                                                                                \
        endY_ = endOf(startY_, getToY(), getByY());                                                                                                                                \
        endZ_ = endOf(startZ_, getToZ(), getByZ());                                                                                                                                \
    }                                                                                                                                                                              \
    void Name##Transition::interpolate(double fraction)                                                                                                                            \
    {                                                                                                                                                                              \
        if (!target_)                                                                                                                                                              \
            return;                                                                                                                                                                \
        if (startX_ != endX_ || !std::isnan(getFromX()))                                                                                                                           \
            target_->set##X(between(startX_, endX_, fraction));                                                                                                                    \
        if (startY_ != endY_ || !std::isnan(getFromY()))                                                                                                                           \
            target_->set##Y(between(startY_, endY_, fraction));                                                                                                                    \
        if (startZ_ != endZ_ || !std::isnan(getFromZ()))                                                                                                                           \
            target_->set##Z(between(startZ_, endZ_, fraction));                                                                                                                    \
    }
    CNAUI_XYZ_TRANSITION(Translate, TranslateX, TranslateY, TranslateZ)
    CNAUI_XYZ_TRANSITION(Scale, ScaleX, ScaleY, ScaleZ)
#undef CNAUI_XYZ_TRANSITION

#define CNAUI_COLOR_TRANSITION(Name)                                                                                                                                       \
    Name##Transition::Name##Transition(Duration duration, ShapePtr shape, std::optional<Color> fromValue, std::optional<Color> toValue)                                    \
        : shape_(this, "shape", std::move(shape)), duration_(this, "duration", duration, [this] { setCycleDuration(getDuration()); }), fromValue_(this, "fromValue", fromValue), \
          toValue_(this, "toValue", toValue)                                                                                                                               \
    {                                                                                                                                                                      \
        setCycleDuration(duration);                                                                                                                                        \
    }                                                                                                                                                                      \
    void Name##Transition::prepare()                                                                                                                                       \
    {                                                                                                                                                                      \
        target_ = getShape() ? getShape() : std::dynamic_pointer_cast<Shape>(getParentTargetNode()); startable_ = target_ != nullptr;                                                                       \
        start_ = getFromValue();                                                                                                                                           \
        end_ = getToValue();                                                                                                                                               \
        const auto* present = target_ ? target_->get##Name().asColor() : nullptr;                                                                                          \
        if (present != nullptr && !start_)                                                                                                                                 \
            start_ = *present;                                                                                                                                             \
        if (!end_)                                                                                                                                                         \
            end_ = start_;                                                                                                                                                 \
    }                                                                                                                                                                      \
    void Name##Transition::interpolate(double fraction)                                                                                                                    \
    {                                                                                                                                                                      \
        if (target_ && start_)                                                                                                                                             \
            target_->set##Name(start_->interpolate(*end_, fraction));                                                                                                      \
    }
    CNAUI_COLOR_TRANSITION(Fill)
    CNAUI_COLOR_TRANSITION(Stroke)
#undef CNAUI_COLOR_TRANSITION

    PathTransition::PathTransition(Duration duration, ShapePtr path, NodePtr node)
        : node_(this, "node", std::move(node)), duration_(this, "duration", duration, [this] { setCycleDuration(getDuration()); }), path_(this, "path", std::move(path)),
          orientation_(this, "orientation", OrientationType::NONE)
    {
        setCycleDuration(duration);
    }
    void PathTransition::prepare()
    {
        target_ = getNode() ? getNode() : getParentTargetNode(); startable_ = target_ != nullptr;
        segments_.clear();
        if (!getPath())
            return;
        double length = 0;
        const auto add = [&](geometry::Point2D from, geometry::Point2D to) {
            if (const double step = from.distance(to); step > 0)
                segments_.push_back({from, to, length += step});
        };
        for (const auto& line : getPath()->clipOutline().flatten(getPath()->getLocalToParentTransform(), 0.02))
        {
            for (std::size_t i = 1; i < line.points.size(); ++i)
                add(line.points[i - 1], line.points[i]);
            if (line.closed && !line.points.empty())
                add(line.points.back(), line.points.front());
        }
    }
    void PathTransition::interpolate(double fraction)
    {
        if (!target_ || segments_.empty())
            return;
        const double at = std::clamp(fraction, 0.0, 1.0) * segments_.back().end;
        auto segment = std::ranges::lower_bound(segments_, at, {}, &Segment::end);
        if (segment == segments_.end())
            --segment;
        const double length = segment->from.distance(segment->to), part = std::clamp(1 - (segment->end - at) / length, 0.0, 1.0);
        const auto bounds = target_->getLayoutBounds();
        target_->setTranslateX(between(segment->from.getX(), segment->to.getX(), part) - bounds.getCenterX());
        target_->setTranslateY(between(segment->from.getY(), segment->to.getY(), part) - bounds.getCenterY());
        if (getOrientation() == OrientationType::ORTHOGONAL_TO_TANGENT)
            target_->setRotate(std::atan2(segment->to.getY() - segment->from.getY(), segment->to.getX() - segment->from.getX()) * 180 / std::numbers::pi);
    }

    // ---- SequentialTransition and ParallelTransition ------------------------------------------

    ParentAnimation::ParentAnimation(bool sequential, NodePtr node, std::vector<AnimationPtr> children) : sequential_(sequential), node_(this, "node", std::move(node))
    {
        setInterpolator(Interpolator::LINEAR);
        changes_ = children_.addListener([this](const collections::ListChangeListener<AnimationPtr>::Change&) { childrenChanged(); });
        children_.setAll(std::move(children));
    }
    ParentAnimation::~ParentAnimation()
    {
        for (const auto& child : adopted_)
            if (child->parent_ == this)
                child->parent_ = nullptr;
    }
    bool ParentAnimation::contains(const Animation& other) const
    {
        return this == &other || std::ranges::any_of(children_, [&](const AnimationPtr& child) {
                   const auto* parent = dynamic_cast<const ParentAnimation*>(child.get());
                   return child.get() == &other || (parent != nullptr && parent != this && parent->contains(other));
               });
    }
    void ParentAnimation::childrenChanged()
    {
        for (int i = 0; i < children_.size(); ++i)
        {
            const auto child = children_.get(i);
            const auto* parent = dynamic_cast<const ParentAnimation*>(child.get());
            if (child && (parent == nullptr || !parent->contains(*this)))
                continue;
            children_.removeAt(i);
            throw std::invalid_argument(child ? "Animation: it cannot contain itself" : "Animation: a child is null");
        }
        for (const auto& child : adopted_)
            if (child->parent_ == this)
            {
                child->parent_ = nullptr;
                if (auto* transition = dynamic_cast<Transition*>(child.get()))
                    transition->parentNode_ = nullptr;
            }
        adopted_.assign(children_.begin(), children_.end());
        watches_.clear();
        for (const auto& child : adopted_)
        {
            if (child->parent_ == nullptr)
                child->stop();
            child->parent_ = this;
            if (auto* transition = dynamic_cast<Transition*>(child.get()))
                transition->parentNode_ = [this] { return getNode() ? getNode() : getParentTargetNode(); };
            watches_.emplace_back(child->totalDurationProperty().subscribe([this](const Duration&) { updateDuration(); }));
            watches_.emplace_back(child->rateProperty().subscribe([this](double) { updateDuration(); }));
            watches_.emplace_back(child->delayProperty().subscribe([this](const Duration&) { updateDuration(); }));
        }
        updateDuration();
    }
    void ParentAnimation::updateDuration()
    {
        double end = 0;
        for (const auto& child : adopted_)
        {
            const double length = child->getDelay().toMillis() + (child->total() == 0 ? 0 : child->total() / std::abs(child->getRate()));
            end = sequential_ ? end + length : std::max(end, length);
        }
        setCycleDuration(Duration(end));
    }
    void ParentAnimation::updateParts()
    {
        parts_.clear();
        double time = 0;
        for (const auto& child : adopted_)
        {
            const double begin = (sequential_ ? time : 0) + child->getDelay().toMillis();
            time = begin + (child->total() == 0 ? 0 : child->total() / std::abs(child->getRate()));
            parts_.push_back({child, begin, time});
        }
    }
    void ParentAnimation::prepare() { updateParts(); }
    void ParentAnimation::statusChanged()
    {
        for (const auto& part : std::vector<Part>(parts_))
            if (part.child->getStatus() != Status::STOPPED)
                part.child->setStatus(getStatus());
    }
    void ParentAnimation::startChild(Part& part, bool atEnd)
    {
        auto& child = *part.child;
        // Values are remembered once, so that every cycle starts with the same.
        if (!std::exchange(part.prepared, true))
            child.prepare();
        ++child.revision_;
        child.toEdge(atEnd == (child.getRate() >= 0));
        child.setStatus(getStatus());
    }
    void ParentAnimation::showTime(double time)
    {
        const auto place = [&](Part& part) {
            auto& child = *part.child;
            const double passed = std::clamp(time, part.begin, part.end) - part.begin, at = time >= part.end ? child.total() : passed * std::abs(child.getRate());
            child.setPosition(child.getRate() < 0 ? child.total() - at : at);
            const bool active = time >= part.begin && time <= part.end && getStatus() != Status::STOPPED;
            child.setStatus(active ? getStatus() : Status::STOPPED);
            child.showTime(child.timeOf(child.offset_));
        };
        const auto started = revision();
        for (std::size_t i = parts_.size(); i-- > 0 && revision() == started;)
            if (parts_[i].begin > time && parts_[i].prepared)
                place(parts_[i]);
        for (std::size_t i = 0; i < parts_.size() && revision() == started; ++i)
            if (parts_[i].begin <= time)
            {
                if (!std::exchange(parts_[i].prepared, true))
                    parts_[i].child->prepare();
                place(parts_[i]);
            }
    }
    void ParentAnimation::passTime(double from, double to, Edge edge)
    {
        const bool forward = to > from || (to == from && getCurrentRate() >= 0);
        const auto started = revision();
        for (std::size_t n = 0; n < parts_.size(); ++n)
        {
            auto& part = parts_[forward ? n : parts_.size() - 1 - n];
            const auto held = part.child;
            auto& child = *held;
            const double first = forward ? part.begin : part.end, last = forward ? part.end : part.begin;
            const auto before = [forward](double a, double b) { return forward ? a < b : a > b; };
            const bool enters = before(from, first) || (from == first && edge != Edge::None);
            if (before(to, first) || !(enters || before(from, last)))
                continue;
            if (enters || child.getStatus() == Status::STOPPED)
                startChild(part, !forward);
            const bool childForward = forward == (child.getRate() >= 0);
            const double speed = std::abs(child.getRate());
            double left = std::numeric_limits<double>::infinity(); // to the end, whatever rounding says
            if (before(to, last))
            {
                const double passed = std::abs(to - first) * speed;
                left = std::max(0.0, childForward ? passed - child.position() : child.position() - (child.total() - passed));
            }
            if (child.move(left, childForward))
            {
                if (sequential_)
                    child.finish();
                else
                {
                    // Children that run side by side report together when the cycle ends, as in JavaFX.
                    ++child.revision_;
                    child.finished_ = true;
                    child.setStatus(Status::STOPPED);
                    part.ended = true;
                }
            }
            if (revision() != started)
                return;
        }
        if (sequential_ || (forward ? to < getCycleDuration().toMillis() : to > 0))
            return;
        for (std::size_t n = 0; n < parts_.size() && revision() == started; ++n) // in the order of the list, also backwards
            if (std::exchange(parts_[n].ended, false))
            {
                const auto held = parts_[n].child;
                event::ActionEvent event;
                if (const auto handler = held->getOnFinished())
                    handler(event);
            }
    }
}
