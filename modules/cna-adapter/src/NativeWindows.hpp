// SPDX-License-Identifier: MIT
#pragma once

#include "CNA/Platform/IPlatform.hpp"

/// What CNA's windows cannot do yet: moving, raising and belonging to another window. Where CNA's platform
/// is SDL3 and the build has found SDL, the adapter asks SDL for it; everywhere else these functions
/// return false and do nothing. See docs/decisions/0015-native-windows.md.
namespace cnaui::cna::native
{
    using Platform = CNA::Platform::IPlatform;
    using Window = CNA::Platform::IPlatformWindow;

    /// Whether the window system tells and takes places of windows on the desktop. Wayland does neither.
    [[nodiscard]] bool hasPlaces(const Window& window);
    /// Moves the content of the window to a place on the desktop.
    bool move(const Platform& platform, Window& window, int x, int y);
    /// Puts the window above the others and gives it the keyboard.
    bool raise(const Platform& platform, Window& window);
    /// Keeps the window above its owner; a modal one also keeps the owner from being used.
    bool setOwner(const Platform& platform, Window& window, Window& owner, bool modal);
}
