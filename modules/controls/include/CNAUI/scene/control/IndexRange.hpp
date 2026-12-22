// SPDX-License-Identifier: MIT
#pragma once

#include <algorithm>
#include <string>

namespace cnaui::scene::control
{
    /// A range of a text, end exclusive.
    class IndexRange
    {
    public:
        static constexpr const char* VALUE_DELIMITER = ",";
        constexpr IndexRange() = default;
        constexpr IndexRange(int start, int end) : start_(start), end_(end) {}
        /// The range between two positions in any order.
        [[nodiscard]] static constexpr IndexRange normalize(int a, int b) { return {std::min(a, b), std::max(a, b)}; }
        [[nodiscard]] constexpr int getStart() const { return start_; }
        [[nodiscard]] constexpr int getEnd() const { return end_; }
        [[nodiscard]] constexpr int getLength() const { return end_ - start_; }
        [[nodiscard]] std::string toString() const { return std::to_string(start_) + ", " + std::to_string(end_); }
        friend constexpr bool operator==(const IndexRange&, const IndexRange&) = default;

    private:
        int start_ = 0, end_ = 0;
    };
}
