// SPDX-License-Identifier: MIT
#pragma once

#include <any>

#include "CNAUI/animation/Interpolator.hpp"
#include "CNAUI/beans/property/Property.hpp"

namespace cnaui::detail
{
    /// One value of one property on a time line.
    class KeyTarget
    {
    public:
        explicit KeyTarget(animation::InterpolatorPtr interpolator) : interpolator_(std::move(interpolator)) {}
        virtual ~KeyTarget() = default;
        /// The property; null once it has been destroyed.
        [[nodiscard]] virtual const void* property() const = 0;
        /// The same with the value that the property has now.
        [[nodiscard]] virtual std::shared_ptr<const KeyTarget> current() const = 0;
        /// Sets the property to a value between @p from, a target of the same property, and this one,
        /// which is @p millis later.
        virtual void show(const KeyTarget& from, double fraction, double millis) const = 0;
        [[nodiscard]] virtual std::any value() const = 0;
        [[nodiscard]] const animation::InterpolatorPtr& interpolator() const { return interpolator_; }

    private:
        animation::InterpolatorPtr interpolator_;
    };

    /// Whether one of the two has a tangent; then @p result is the number between them.
    [[nodiscard]] bool interpolateTangents(const animation::Interpolator& start, double from, const animation::Interpolator& end, double to, double fraction, double millis, double& result);

    template <typename T>
    class TypedKeyTarget final : public KeyTarget
    {
    public:
        TypedKeyTarget(beans::property::Property<T>& property, T value, animation::InterpolatorPtr interpolator)
            : KeyTarget(std::move(interpolator)), property_(&property), value_(std::move(value)), disposal_(property.addDisposeListener([this] { property_ = nullptr; }))
        {
        }
        [[nodiscard]] const void* property() const override { return property_; }
        [[nodiscard]] std::shared_ptr<const KeyTarget> current() const override { return std::make_shared<TypedKeyTarget>(*property_, property_->getValue(), animation::Interpolator::LINEAR); }
        void show(const KeyTarget& from, double fraction, double millis) const override
        {
            const T& start = static_cast<const TypedKeyTarget&>(from).value_;
            if constexpr (std::is_arithmetic_v<T> && !std::is_same_v<T, bool>)
                if (double number = 0; interpolateTangents(*from.interpolator(), static_cast<double>(start), *interpolator(), static_cast<double>(value_), fraction, millis, number))
                {
                    property_->setValue(static_cast<T>(std::is_integral_v<T> ? std::floor(number + 0.5) : number));
                    return;
                }
            property_->setValue(interpolator()->interpolate(start, value_, fraction));
        }
        [[nodiscard]] std::any value() const override { return value_; }

    private:
        beans::property::Property<T>* property_;
        T value_;
        util::ScopedSubscription disposal_;
    };
}

namespace cnaui::animation
{
    /// A property and the value it has at the time of a KeyFrame. The interpolator belongs to the
    /// time before. A property that is destroyed is left out of the animation.
    class KeyValue
    {
    public:
        template <typename T>
        KeyValue(beans::property::Property<T>& target, std::type_identity_t<T> endValue, InterpolatorPtr interpolator = Interpolator::LINEAR)
            : target_(std::make_shared<detail::TypedKeyTarget<T>>(target, std::move(endValue), interpolator ? std::move(interpolator) : throw std::invalid_argument("KeyValue: no interpolator")))
        {
        }
        /// The address of the property, null once it has been destroyed.
        [[nodiscard]] const void* getTarget() const { return target_->property(); }
        [[nodiscard]] std::any getEndValue() const { return target_->value(); }
        [[nodiscard]] const InterpolatorPtr& getInterpolator() const { return target_->interpolator(); }
        /// @internal
        [[nodiscard]] const std::shared_ptr<const detail::KeyTarget>& target() const { return target_; }
        friend bool operator==(const KeyValue&, const KeyValue&) = default;

    private:
        std::shared_ptr<const detail::KeyTarget> target_;
    };
}
