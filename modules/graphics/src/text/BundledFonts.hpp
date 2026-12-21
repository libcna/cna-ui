// SPDX-License-Identifier: MIT
#pragma once

#include <span>

namespace cnaui::detail
{
    [[nodiscard]] std::span<const unsigned char> bundledRegular();
    [[nodiscard]] std::span<const unsigned char> bundledBold();
}
