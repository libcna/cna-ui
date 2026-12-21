// SPDX-License-Identifier: MIT
#pragma once

#include <cmath>
#include <memory>
#include <type_traits>

#include "CNAUI/scene/paint/Paint.hpp"
#include "CNAUI/util/Duration.hpp"

namespace cnaui::animation
{
    class Interpolator;
    /// Interpolators have no state, so they are shared.
    using InterpolatorPtr = std::shared_ptr<const Interpolator>;

    /// Determines how a value moves between two others. Derive from it and override curve() for a
    /// curve of your own.
    class Interpolator
    {
    public:
        virtual ~Interpolator() = default;

        /// Stays at the start value until the end.
        static const InterpolatorPtr DISCRETE;
        static const InterpolatorPtr LINEAR;
        static const InterpolatorPtr EASE_BOTH;
        static const InterpolatorPtr EASE_IN;
        static const InterpolatorPtr EASE_OUT;
        /// A cubic Bézier curve from (0, 0) to (1, 1); all coordinates are from 0 to 1.
        [[nodiscard]] static InterpolatorPtr SPLINE(double x1, double y1, double x2, double y2);
        /// The directions in which a number arrives at a key frame and leaves it, each given by the
        /// time from the key frame and the value that the tangent has there.
        [[nodiscard]] static InterpolatorPtr TANGENT(util::Duration t1, double v1, util::Duration t2, double v2);
        [[nodiscard]] static InterpolatorPtr TANGENT(util::Duration t, double v) { return TANGENT(t, v, t, v); }

        /// The value at @p fraction from 0 to 1. Numbers, colors and Interpolatable values change
        /// gradually; anything else keeps the start value until the end.
        template <typename T>
        [[nodiscard]] T interpolate(const T& startValue, const std::type_identity_t<T>& endValue, double fraction) const
        {
            const double t = curve(fraction);
            if constexpr (std::is_same_v<T, bool>)
                return t >= 1 ? endValue : startValue;
            else if constexpr (std::is_integral_v<T>)
                return static_cast<T>(startValue + static_cast<T>(std::floor((static_cast<double>(endValue) - static_cast<double>(startValue)) * t + 0.5)));
            else if constexpr (std::is_floating_point_v<T>)
                return static_cast<T>(startValue + (endValue - startValue) * t);
            else if constexpr (requires { { startValue.interpolate(endValue, t) } -> std::convertible_to<T>; })
                return startValue.interpolate(endValue, t);
            else if constexpr (std::is_same_v<T, scene::paint::Paint>)
            {
                const auto *from = startValue.asColor(), *to = endValue.asColor();
                return from != nullptr && to != nullptr ? T(from->interpolate(*to, t)) : t >= 1 ? endValue : startValue;
            }
            else
                return t >= 1 ? endValue : startValue;
        }

    protected:
        /// The progress of the value at the progress @p t of the time, both from 0 to 1.
        [[nodiscard]] virtual double curve(double t) const = 0;
    };
}
