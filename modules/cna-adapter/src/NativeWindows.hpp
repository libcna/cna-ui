// SPDX-License-Identifier: MIT
#pragma once

#include <array>
#include <cstdint>
#include <optional>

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
    /// Gives the keyboard to the window if no window has it at all, as after a popup has closed on an X server
    /// without a window manager. Does nothing where somebody looks after the keyboard.
    bool takeLostKeyboard(const Window& window);
    /// Whether the native window has the keyboard of the window system (X11; false elsewhere, where it is not asked).
    [[nodiscard]] bool hasKeyboard(const Window& window);
    /// Gives the keyboard of the window system to the native window (X11).
    void giveKeyboard(const Window& window);
    /// Keeps the window above its owner; a modal one also keeps the owner from being used.
    bool setOwner(const Platform& platform, Window& window, Window& owner, bool modal);
    /// The part of a display that panels and docks leave free, as x, y, width and height; nothing if nobody tells.
    [[nodiscard]] std::optional<std::array<int, 4>> usableBounds(const Platform& platform, std::uint32_t display);
    /// Whether windows for menus and the like can be made, which belong to another window and take neither the
    /// keyboard nor a place in task bars.
    [[nodiscard]] bool hasPopups(const Platform& platform);
    /// Makes such a window at a place inside or beside its parent, in the coordinates of the parent. Returns
    /// what SDL calls it, or nullptr.
    [[nodiscard]] void* createPopup(const Platform& platform, Window& parent, int x, int y, int width, int height);
    /// Whether such a window can really be made for this parent: not every video driver of SDL has them.
    [[nodiscard]] bool canPopup(const Platform& platform, Window& parent);
    /// The number that CNA knows a window of SDL by, for IPlatform::AdoptWindow().
    [[nodiscard]] std::uint32_t idOf(void* popup);
    void placePopup(void* popup, int x, int y, int width, int height);
    void destroyPopup(void* popup);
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
