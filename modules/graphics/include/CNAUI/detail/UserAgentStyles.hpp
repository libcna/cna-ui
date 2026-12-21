// SPDX-License-Identifier: MIT
#pragma once

#include <string_view>

namespace cnaui::detail
{
    /// Adds rules that apply to all scenes with the lowest priority.
    void addUserAgentStylesheet(std::string_view text);
}
