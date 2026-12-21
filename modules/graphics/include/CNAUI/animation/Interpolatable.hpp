// SPDX-License-Identifier: MIT
#pragma once

namespace cnaui::animation
{
    /// A value that can be animated. It is enough for a class to have a function like this one;
    /// deriving from Interpolatable is not necessary.
    template <typename T>
    class Interpolatable
    {
    public:
        virtual ~Interpolatable() = default;
        /// The value on the way from this one to @p endValue, with @p t from 0 to 1.
        [[nodiscard]] virtual T interpolate(const T& endValue, double t) const = 0;
    };
}
