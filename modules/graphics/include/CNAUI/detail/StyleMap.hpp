// SPDX-License-Identifier: MIT
#pragma once

#include <memory>
#include <vector>

#include "CNAUI/css/StyleableProperty.hpp"

namespace cnaui::detail
{
    /// The winning declarations for one node, sorted by property.
    struct StyleMap
    {
        struct Entry
        {
            css::NameId property;
            const css::CssValue* value;
            css::StyleOrigin origin;
        };
        std::vector<Entry> entries;
        std::vector<std::shared_ptr<const css::Stylesheet>> sheets; ///< own the values
        [[nodiscard]] const Entry* find(css::NameId property) const;
    };
}
