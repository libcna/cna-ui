// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/util/converter/NumberStringConverter.hpp"

namespace cnaui::util::converter
{
    /// Converts amounts of money. Without locales the currency is a part of the pattern: "#,##0.00 'Kč'".
    class CurrencyStringConverter final : public NumberStringConverter
    {
    public:
        explicit CurrencyStringConverter(const std::string& pattern = "$#,##0.00") : NumberStringConverter(pattern) {}
    };
}
