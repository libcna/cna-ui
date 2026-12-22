// SPDX-License-Identifier: MIT
#pragma once

#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace cnaui::detail
{
    /// A number as Java's Double.toString() writes it: "3.0", "0.001", "1.0E10", "NaN".
    [[nodiscard]] std::string javaText(double value);
    [[nodiscard]] std::string javaText(float value);

    using FormatArgument = std::variant<long long, double, std::string, bool>;

    /// Whether @p pattern is written for java.util.Formatter ("%d items") and not for std::format ("{} items").
    [[nodiscard]] bool isJavaFormat(std::string_view pattern);

    /// Formats as java.util.Formatter does in the locale US: `%[index$][flags][width][.precision]conversion` with the
    /// conversions d, s, f, e, g, x, o, c, b, n and %, upper case included. Other than Java, a number of the other
    /// kind is converted for d and f. Throws std::invalid_argument for a conversion that does not exist or that has no
    /// argument.
    [[nodiscard]] std::string javaFormat(std::string_view pattern, const std::vector<FormatArgument>& arguments);
}
