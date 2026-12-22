// SPDX-License-Identifier: MIT
#pragma once

#include <string>
#include <string_view>

namespace cnaui::detail
{
    /// Adds rules that apply to all scenes with the lowest priority.
    void addUserAgentStylesheet(std::string_view text);
    /// A style sheet that takes the place of all those rules, or the name of the built-in one.
    /// @{
    void setUserAgentStylesheet(const std::string& source);
    [[nodiscard]] const std::string& getUserAgentStylesheet();
    /// @}
}
