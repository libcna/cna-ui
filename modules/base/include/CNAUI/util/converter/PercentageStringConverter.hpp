// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/util/converter/NumberStringConverter.hpp"

namespace cnaui::util::converter
{
    /// Converts 0.25 to "25%" and back.
    class PercentageStringConverter final : public NumberStringConverter
    {
    public:
        explicit PercentageStringConverter(const std::string& pattern = "#,##0%") : NumberStringConverter(pattern) {}
    };
}
