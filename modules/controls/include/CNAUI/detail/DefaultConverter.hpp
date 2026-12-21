// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/detail/BasicConverter.hpp"
#include "CNAUI/detail/ItemText.hpp"

namespace cnaui::detail
{
    /// Converter of controls whose application has set none: exact for text and numbers, and only
    /// towards text for other types.
    template <typename T>
    [[nodiscard]] std::shared_ptr<util::StringConverter<T>> defaultConverter()
    {
        if constexpr (std::is_same_v<T, std::string> || std::is_arithmetic_v<T>)
            return std::make_shared<BasicConverter<T>>();
        else
        {
            struct Converter final : util::StringConverter<T>
            {
                [[nodiscard]] std::string toString(const T& value) const override { return itemText(value); }
                [[nodiscard]] T fromString(const std::string&) const override { throw std::invalid_argument("Editing needs a StringConverter for this type"); }
            };
            return std::make_shared<Converter>();
        }
    }
}
