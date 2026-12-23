// SPDX-License-Identifier: MIT
#pragma once

#include <cmath>
#include <compare>
#include <limits>
#include <string>
#include <string_view>

namespace cnaui::util
{
    /// An immutable time span in milliseconds; may be INDEFINITE or UNKNOWN.
    class Duration
    {
    public:
        constexpr Duration() = default;
        constexpr explicit Duration(double millis) : millis_(millis) {}

        static const Duration ZERO;
        static const Duration ONE;
        static const Duration INDEFINITE;
        static const Duration UNKNOWN;

        [[nodiscard]] static constexpr Duration millis(double value) { return Duration(value); }
        [[nodiscard]] static constexpr Duration seconds(double value) { return Duration(value * 1000.0); }
        [[nodiscard]] static constexpr Duration minutes(double value) { return Duration(value * 60000.0); }
        [[nodiscard]] static constexpr Duration hours(double value) { return Duration(value * 3600000.0); }
        /// Parses "10ms", "1.5s", "2m" or "1h"; throws std::invalid_argument for anything else.
        [[nodiscard]] static Duration valueOf(std::string_view text);

        [[nodiscard]] constexpr double toMillis() const { return millis_; }
        [[nodiscard]] constexpr double toSeconds() const { return millis_ / 1000.0; }
        [[nodiscard]] constexpr double toMinutes() const { return millis_ / 60000.0; }
        [[nodiscard]] constexpr double toHours() const { return millis_ / 3600000.0; }

        [[nodiscard]] constexpr Duration add(Duration other) const { return Duration(millis_ + other.millis_); }
        [[nodiscard]] constexpr Duration subtract(Duration other) const { return Duration(millis_ - other.millis_); }
        [[nodiscard]] constexpr Duration multiply(double factor) const { return Duration(millis_ * factor); }
        [[nodiscard]] constexpr Duration divide(double divisor) const { return Duration(millis_ / divisor); }
        [[nodiscard]] constexpr Duration negate() const { return Duration(-millis_); }
        /// How many times the other fits into this one, as a duration of so many milliseconds; so does JavaFX.
        [[nodiscard]] constexpr Duration divide(Duration other) const { return Duration(millis_ / other.millis_); }
        /// Negative, zero or positive, as this one is shorter, equal or longer.
        [[nodiscard]] constexpr int compareTo(Duration other) const { return millis_ < other.millis_ ? -1 : millis_ > other.millis_ ? 1 : 0; }

        [[nodiscard]] bool isIndefinite() const { return std::isinf(millis_) && millis_ > 0; }
        [[nodiscard]] bool isUnknown() const { return std::isnan(millis_); }
        [[nodiscard]] constexpr bool lessThan(Duration other) const { return millis_ < other.millis_; }
        [[nodiscard]] constexpr bool greaterThan(Duration other) const { return millis_ > other.millis_; }

        [[nodiscard]] constexpr bool lessThanOrEqualTo(Duration other) const { return millis_ <= other.millis_; }
        [[nodiscard]] constexpr bool greaterThanOrEqualTo(Duration other) const { return millis_ >= other.millis_; }

        /// UNKNOWN equals UNKNOWN, unlike NaN.
        friend bool operator==(Duration a, Duration b)
        {
            return a.millis_ == b.millis_ || (a.isUnknown() && b.isUnknown());
        }
        friend constexpr std::partial_ordering operator<=>(Duration a, Duration b) { return a.millis_ <=> b.millis_; }

        [[nodiscard]] std::string toString() const;

    private:
        double millis_ = 0.0;
    };

    inline constexpr Duration Duration::ZERO{0.0};
    inline constexpr Duration Duration::ONE{1.0};
    inline constexpr Duration Duration::INDEFINITE{std::numeric_limits<double>::infinity()};
    inline constexpr Duration Duration::UNKNOWN{std::numeric_limits<double>::quiet_NaN()};
}
