// SPDX-License-Identifier: MIT
#include "NativeWindows.hpp"

#include <cstdint>

#if defined(__unix__) || defined(__APPLE__)
#include <dlfcn.h>
#endif

namespace cnaui::cna::native
{
    bool hasPlaces(const Window& window)
    {
        using System = CNA::Platform::NativeWindowSystem;
        const auto system = window.GetNativeHandle().system;
        return system == System::X11 || system == System::Win32 || system == System::Cocoa;
    }

    namespace
    {
        /// The functions of SDL 3 that are used, found in the library that CNA has loaded. So CNAUI needs
        /// neither the headers of SDL nor the library when it is built, and applications link as before.
        struct Sdl
        {
            void* (*windowFromId)(std::uint32_t) = nullptr;
            bool (*setPosition)(void*, int, int) = nullptr;
            bool (*raise)(void*) = nullptr;
            bool (*setParent)(void*, void*) = nullptr;
            bool (*setModal)(void*, bool) = nullptr;

            Sdl()
            {
#if defined(__unix__) || defined(__APPLE__)
                const auto find = [](const char* name) { return ::dlsym(RTLD_DEFAULT, name); };
                windowFromId = reinterpret_cast<decltype(windowFromId)>(find("SDL_GetWindowFromID"));
                setPosition = reinterpret_cast<decltype(setPosition)>(find("SDL_SetWindowPosition"));
                raise = reinterpret_cast<decltype(raise)>(find("SDL_RaiseWindow"));
                setParent = reinterpret_cast<decltype(setParent)>(find("SDL_SetWindowParent"));
                setModal = reinterpret_cast<decltype(setModal)>(find("SDL_SetWindowModal"));
#endif
            }
        };
        const Sdl& sdl()
        {
            static const Sdl functions;
            return functions;
        }
        /// The window as SDL knows it; nullptr with another platform of CNA or without SDL.
        void* sdlWindow(const Platform& platform, const Window& window)
        {
            return platform.GetName() == "SDL3" && sdl().windowFromId != nullptr ? sdl().windowFromId(static_cast<std::uint32_t>(window.GetId())) : nullptr;
        }
    }

    bool move(const Platform& platform, Window& window, int x, int y)
    {
        void* target = sdlWindow(platform, window);
        return target != nullptr && sdl().setPosition != nullptr && hasPlaces(window) && sdl().setPosition(target, x, y);
    }
    bool raise(const Platform& platform, Window& window)
    {
        void* target = sdlWindow(platform, window);
        return target != nullptr && sdl().raise != nullptr && sdl().raise(target);
    }
    bool setOwner(const Platform& platform, Window& window, Window& owner, bool modal)
    {
        void* target = sdlWindow(platform, window);
        void* parent = sdlWindow(platform, owner);
        if (target == nullptr || parent == nullptr || sdl().setParent == nullptr || !sdl().setParent(target, parent))
            return false;
        if (modal && sdl().setModal != nullptr)
            sdl().setModal(target, true);
        return true;
    }
}
