// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/scene/input/Clipboard.hpp"

namespace cnaui::cna
{
    /// The connection of Clipboard to the clipboard of the system. Where the program runs on SDL, every format that
    /// detail/ClipboardExchange.hpp knows is exchanged through SDL; elsewhere text alone, through CNA.
    [[nodiscard]] scene::input::Clipboard::Backend systemClipboard();
}
