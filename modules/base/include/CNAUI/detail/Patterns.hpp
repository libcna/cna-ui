// SPDX-License-Identifier: MIT
#pragma once

#include <optional>
#include <string>
#include <string_view>

namespace cnaui::detail
{
    /// Numbers in the notation of java.text.DecimalFormat: "#,##0.00", "0.#%", "'n='0 'kg'", "0.0;(0.0)".
    /// Exponents are not supported. The decimal separator is a point and groups are separated by commas.
    class NumberPattern
    {
    public:
        explicit NumberPattern(std::string_view pattern);
        [[nodiscard]] std::string format(double value) const;
        /// Reads a number at the beginning of the text; what follows it is ignored. Without one: std::nullopt.
        [[nodiscard]] std::optional<double> parse(std::string_view text) const;

    private:
        std::string prefix_, suffix_, negativePrefix_, negativeSuffix_;
        int minInteger_ = 0, minFraction_ = 0, maxFraction_ = 0, grouping_ = 0;
        double multiplier_ = 1;
    };

    struct DateTimeFields
    {
        int year = 0, month = 1, day = 1, hour = 0, minute = 0, second = 0;
    };
    /// Dates and times in a notation of java.time.format.DateTimeFormatter with the letters y, M, d, H, h, m, s
    /// and a (AM or PM). Other text can be quoted: "yyyy-MM-dd'T'HH:mm". There are no names of months.
    [[nodiscard]] std::string formatDateTime(std::string_view pattern, const DateTimeFields& fields);
    /// Numbers may have fewer digits than the pattern has letters. Two digits of a year are one from 2000 to
    /// 2099. Throws std::invalid_argument for other text and for values out of range.
    [[nodiscard]] DateTimeFields parseDateTime(std::string_view pattern, const std::string& text);
    [[nodiscard]] bool isBlank(std::string_view text);
}
