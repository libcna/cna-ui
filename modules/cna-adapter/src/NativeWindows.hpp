// SPDX-License-Identifier: MIT
#pragma once

#include <cstdint>

#include "CNA/Platform/IPlatform.hpp"

/// What CNA's windows cannot do yet: moving, raising and belonging to another window. Where CNA's platform
/// is SDL3 the adapter asks SDL for it, which CNA has loaded; everywhere else these functions return false
/// and do nothing. See docs/decisions/0015-native-windows.md.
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
    /// The picture of the window in task bars; @p pixels are RGBA bytes whose colors are not multiplied with
    /// their opacity, row by row.
    bool setIcon(const Platform& platform, Window& window, int width, int height, const std::uint8_t* pixels);
    /// Keeps the window above those of other applications.
    bool setAlwaysOnTop(const Platform& platform, Window& window, bool onTop);
    /// Lets what is below the window shine through; 1 is opaque.
    bool setOpacity(const Platform& platform, Window& window, double opacity);
    /// The sizes that the user may give the window; 0 for no limit.
    bool setSizeLimits(const Platform& platform, Window& window, int minWidth, int minHeight, int maxWidth, int maxHeight);
}
