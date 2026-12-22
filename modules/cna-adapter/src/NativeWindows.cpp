// SPDX-License-Identifier: MIT
#include "NativeWindows.hpp"

#if defined(CNAUI_CNA_HAS_SDL3)
#include <SDL3/SDL.h>
#endif

namespace cnaui::cna::native
{
    bool hasPlaces(const Window& window)
    {
        using System = CNA::Platform::NativeWindowSystem;
        const auto system = window.GetNativeHandle().system;
        return system == System::X11 || system == System::Win32 || system == System::Cocoa;
    }

#if defined(CNAUI_CNA_HAS_SDL3)
    namespace
    {
        /// The window as SDL knows it; nullptr with another platform of CNA.
        SDL_Window* sdl(const Platform& platform, const Window& window) { return platform.GetName() == "SDL3" ? SDL_GetWindowFromID(static_cast<SDL_WindowID>(window.GetId())) : nullptr; }
    }
    bool move(const Platform& platform, Window& window, int x, int y)
    {
        SDL_Window* target = sdl(platform, window);
        return target != nullptr && hasPlaces(window) && SDL_SetWindowPosition(target, x, y);
    }
    bool raise(const Platform& platform, Window& window)
    {
        SDL_Window* target = sdl(platform, window);
        return target != nullptr && SDL_RaiseWindow(target);
    }
    bool setOwner(const Platform& platform, Window& window, Window& owner, bool modal)
    {
        SDL_Window* target = sdl(platform, window);
        SDL_Window* parent = sdl(platform, owner);
        if (target == nullptr || parent == nullptr || !SDL_SetWindowParent(target, parent))
            return false;
        if (modal)
            SDL_SetWindowModal(target, true);
        return true;
    }
#else
    bool move(const Platform&, Window&, int, int) { return false; }
    bool raise(const Platform&, Window&) { return false; }
    bool setOwner(const Platform&, Window&, Window&, bool) { return false; }
#endif
}
