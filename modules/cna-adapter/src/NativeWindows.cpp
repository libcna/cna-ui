// SPDX-License-Identifier: MIT
#include "NativeWindows.hpp"

#include <bit>
#include <cstdint>

#if defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#elif defined(__unix__) || defined(__APPLE__)
#include <dlfcn.h>
#include <optional>
#include <utility>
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
        ///
        /// They are found where SDL is a shared library, as CNA builds it for Linux, Windows and macOS, or where the
        /// program exports its symbols. With an SDL that is linked statically and not exported the pointers stay
        /// null, and stages behave as on a platform without further windows.
        struct Sdl
        {
            void* (*windowFromId)(std::uint32_t) = nullptr;
            bool (*setPosition)(void*, int, int) = nullptr;
            bool (*raise)(void*) = nullptr;
            bool (*setParent)(void*, void*) = nullptr;
            bool (*setModal)(void*, bool) = nullptr;
            bool (*usableBounds)(std::uint32_t, int*) = nullptr; ///< the rectangle of SDL is four ints
            bool (*setOnTop)(void*, bool) = nullptr;
            bool (*setOpacity)(void*, float) = nullptr;
            bool (*setMinimum)(void*, int, int) = nullptr;
            bool (*setMaximum)(void*, int, int) = nullptr;
            void* (*createSurface)(int, int, std::uint32_t, void*, int) = nullptr;
            bool (*setIcon)(void*, void*) = nullptr;
            void (*destroySurface)(void*) = nullptr;
            void* (*createPopup)(void*, int, int, int, int, std::uint64_t) = nullptr;
            std::uint32_t (*windowId)(void*) = nullptr;
            bool (*setSize)(void*, int, int) = nullptr;
            void (*destroyWindow)(void*) = nullptr;

            Sdl()
            {
#if defined(_WIN32)
                // The library by its name, else the program itself, which may export a statically linked SDL.
                HMODULE library = ::GetModuleHandleW(L"SDL3.dll");
                if (library == nullptr)
                    library = ::GetModuleHandleW(nullptr);
                const auto find = [library](const char* name) { return library != nullptr ? reinterpret_cast<void*>(::GetProcAddress(library, name)) : nullptr; };
#elif defined(__unix__) || defined(__APPLE__)
                const auto find = [](const char* name) { return ::dlsym(RTLD_DEFAULT, name); };
#else
                const auto find = [](const char*) -> void* { return nullptr; };
#endif
                windowFromId = reinterpret_cast<decltype(windowFromId)>(find("SDL_GetWindowFromID"));
                setPosition = reinterpret_cast<decltype(setPosition)>(find("SDL_SetWindowPosition"));
                raise = reinterpret_cast<decltype(raise)>(find("SDL_RaiseWindow"));
                setParent = reinterpret_cast<decltype(setParent)>(find("SDL_SetWindowParent"));
                setModal = reinterpret_cast<decltype(setModal)>(find("SDL_SetWindowModal"));
                usableBounds = reinterpret_cast<decltype(usableBounds)>(find("SDL_GetDisplayUsableBounds"));
                setOnTop = reinterpret_cast<decltype(setOnTop)>(find("SDL_SetWindowAlwaysOnTop"));
                setOpacity = reinterpret_cast<decltype(setOpacity)>(find("SDL_SetWindowOpacity"));
                setMinimum = reinterpret_cast<decltype(setMinimum)>(find("SDL_SetWindowMinimumSize"));
                setMaximum = reinterpret_cast<decltype(setMaximum)>(find("SDL_SetWindowMaximumSize"));
                createSurface = reinterpret_cast<decltype(createSurface)>(find("SDL_CreateSurfaceFrom"));
                setIcon = reinterpret_cast<decltype(setIcon)>(find("SDL_SetWindowIcon"));
                destroySurface = reinterpret_cast<decltype(destroySurface)>(find("SDL_DestroySurface"));
                createPopup = reinterpret_cast<decltype(createPopup)>(find("SDL_CreatePopupWindow"));
                windowId = reinterpret_cast<decltype(windowId)>(find("SDL_GetWindowID"));
                setSize = reinterpret_cast<decltype(setSize)>(find("SDL_SetWindowSize"));
                destroyWindow = reinterpret_cast<decltype(destroyWindow)>(find("SDL_DestroyWindow"));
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
#if defined(__unix__) && !defined(__APPLE__)
    namespace
    {
        /// Xlib itself: SDL only asks the window manager, and there is none where this is needed. The library is the
        /// one that SDL has loaded.
        struct Xlib
        {
            int (*getFocus)(void*, unsigned long*, int*) = nullptr;
            int (*setFocus)(void*, unsigned long, int, unsigned long) = nullptr;
            int (*sync)(void*, int) = nullptr;
            unsigned long (*rootWindow)(void*) = nullptr;
            using ErrorHandler = int (*)(void*, void*);
            ErrorHandler (*setErrorHandler)(ErrorHandler) = nullptr;
            Xlib()
            {
                if (void* library = ::dlopen("libX11.so.6", RTLD_LAZY | RTLD_LOCAL))
                {
                    getFocus = reinterpret_cast<decltype(getFocus)>(::dlsym(library, "XGetInputFocus"));
                    setFocus = reinterpret_cast<decltype(setFocus)>(::dlsym(library, "XSetInputFocus"));
                    sync = reinterpret_cast<decltype(sync)>(::dlsym(library, "XSync"));
                    rootWindow = reinterpret_cast<decltype(rootWindow)>(::dlsym(library, "XDefaultRootWindow"));
                    setErrorHandler = reinterpret_cast<decltype(setErrorHandler)>(::dlsym(library, "XSetErrorHandler"));
                }
            }
            [[nodiscard]] bool works() const { return getFocus != nullptr && setFocus != nullptr && sync != nullptr && setErrorHandler != nullptr; }
        };
        const Xlib& xlib()
        {
            static const Xlib x;
            return x;
        }
        /// The display and window of X11, or nothing.
        std::optional<std::pair<void*, unsigned long>> x11Window(const Window& window)
        {
            const auto handle = window.GetNativeHandle();
            if (handle.system != CNA::Platform::NativeWindowSystem::X11 || handle.display == nullptr || handle.windowId == 0 || !xlib().works())
                return std::nullopt;
            return std::pair{handle.display, static_cast<unsigned long>(handle.windowId)};
        }
        unsigned long focusOf(void* display)
        {
            unsigned long focused = 0;
            int revert = 0;
            xlib().getFocus(display, &focused, &revert);
            return focused;
        }
        void focus(void* display, unsigned long window)
        {
            // A window that is going away at this moment cannot take the keyboard; that must not end the program.
            const auto& x = xlib();
            x.sync(display, 0);
            const auto before = x.setErrorHandler([](void*, void*) { return 0; });
            constexpr int revertToParent = 2;
            x.setFocus(display, window, revertToParent, 0);
            x.sync(display, 0);
            x.setErrorHandler(before);
        }
    }
#endif
    bool takeLostKeyboard(const Window& window)
    {
#if defined(__unix__) && !defined(__APPLE__)
        const auto target = x11Window(window);
        if (!target)
            return false;
        const unsigned long focused = focusOf(target->first);
        constexpr unsigned long none = 0, pointerRoot = 1;
        // The root window has it after a window went away that had taken it from another one of ours: nobody then.
        const bool root = xlib().rootWindow != nullptr && focused == xlib().rootWindow(target->first);
        if (focused != none && focused != pointerRoot && !root)
            return false;
        focus(target->first, target->second);
        return true;
#else
        (void)window;
        return false;
#endif
    }
    bool hasKeyboard(const Window& window)
    {
#if defined(__unix__) && !defined(__APPLE__)
        const auto target = x11Window(window);
        return target && focusOf(target->first) == target->second;
#else
        (void)window;
        return false;
#endif
    }
    void giveKeyboard(const Window& window)
    {
#if defined(__unix__) && !defined(__APPLE__)
        if (const auto target = x11Window(window))
            focus(target->first, target->second);
#else
        (void)window;
#endif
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
    std::optional<std::array<int, 4>> usableBounds(const Platform& platform, std::uint32_t display)
    {
        std::array<int, 4> area{};
        if (platform.GetName() != "SDL3" || sdl().usableBounds == nullptr || !sdl().usableBounds(display, area.data()) || area[2] <= 0 || area[3] <= 0)
            return std::nullopt;
        return area;
    }
    bool hasPopups(const Platform& platform)
    {
        return platform.GetName() == "SDL3" && sdl().windowFromId != nullptr && sdl().createPopup != nullptr && sdl().windowId != nullptr && sdl().setPosition != nullptr &&
               sdl().setSize != nullptr && sdl().destroyWindow != nullptr;
    }
    void* createPopup(const Platform& platform, Window& parent, int x, int y, int width, int height)
    {
        void* above = hasPopups(platform) ? sdlWindow(platform, parent) : nullptr;
        if (above == nullptr || width <= 0 || height <= 0)
            return nullptr;
        // SDL_WINDOW_POPUP_MENU, which gets the mouse, with SDL_WINDOW_NOT_FOCUSABLE: the keyboard stays with
        // the parent, where the stage is.
        constexpr std::uint64_t popupMenu = 0x0000000000080000U, notFocusable = 0x0000000080000000U;
        return sdl().createPopup(above, x, y, width, height, popupMenu | notFocusable);
    }
    bool canPopup(const Platform& platform, Window& parent)
    {
        void* above = hasPopups(platform) ? sdlWindow(platform, parent) : nullptr;
        if (above == nullptr)
            return false;
        // The only way to know is to try: a hidden one, which nobody sees.
        constexpr std::uint64_t popupMenu = 0x0000000000080000U, notFocusable = 0x0000000080000000U, hidden = 0x0000000000000008U;
        void* trial = sdl().createPopup(above, 0, 0, 1, 1, popupMenu | notFocusable | hidden);
        if (trial == nullptr)
            return false;
        sdl().destroyWindow(trial);
        return true;
    }
    std::uint32_t idOf(void* popup) { return popup != nullptr && sdl().windowId != nullptr ? sdl().windowId(popup) : 0; }
    void placePopup(void* popup, int x, int y, int width, int height)
    {
        if (popup == nullptr)
            return;
        sdl().setPosition(popup, x, y);
        sdl().setSize(popup, width, height);
    }
    void destroyPopup(void* popup)
    {
        if (popup != nullptr && sdl().destroyWindow != nullptr)
            sdl().destroyWindow(popup);
    }
    bool setIcon(const Platform& platform, Window& window, int width, int height, const std::uint8_t* pixels)
    {
        void* target = sdlWindow(platform, window);
        if (target == nullptr || sdl().createSurface == nullptr || sdl().setIcon == nullptr || sdl().destroySurface == nullptr || width <= 0 || height <= 0 || pixels == nullptr)
            return false;
        // SDL_PIXELFORMAT_RGBA32: the four bytes in this order, whichever way the processor counts.
        constexpr std::uint32_t abgr8888 = 0x16762004U, rgba8888 = 0x16462004U;
        const std::uint32_t format = std::endian::native == std::endian::little ? abgr8888 : rgba8888;
        void* surface = sdl().createSurface(width, height, format, const_cast<std::uint8_t*>(pixels), width * 4);
        if (surface == nullptr)
            return false;
        const bool done = sdl().setIcon(target, surface); // SDL keeps a copy
        sdl().destroySurface(surface);
        return done;
    }
    bool setAlwaysOnTop(const Platform& platform, Window& window, bool onTop)
    {
        void* target = sdlWindow(platform, window);
        return target != nullptr && sdl().setOnTop != nullptr && sdl().setOnTop(target, onTop);
    }
    bool setOpacity(const Platform& platform, Window& window, double opacity)
    {
        void* target = sdlWindow(platform, window);
        return target != nullptr && sdl().setOpacity != nullptr && sdl().setOpacity(target, static_cast<float>(opacity));
    }
    bool setSizeLimits(const Platform& platform, Window& window, int minWidth, int minHeight, int maxWidth, int maxHeight)
    {
        void* target = sdlWindow(platform, window);
        if (target == nullptr || sdl().setMinimum == nullptr || sdl().setMaximum == nullptr)
            return false;
        const bool low = sdl().setMinimum(target, minWidth, minHeight), high = sdl().setMaximum(target, maxWidth, maxHeight);
        return low && high;
    }
}
