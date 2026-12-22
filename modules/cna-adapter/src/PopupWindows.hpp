// SPDX-License-Identifier: MIT
#pragma once

#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <vector>

#include "CNAUI/detail/UiHost.hpp"
#include "PlatformProxy.hpp"

namespace cnaui::cna
{
    /// Shows the popups of one host that reach beyond its native window, each in a native window of its own.
    ///
    /// They stay windows of their host, which lays them out, paints them and gets their input. Only their
    /// picture goes to another window, drawn by the processor like that of a stage other than the primary one.
    class PopupWindows
    {
    public:
        /// @param uncovered called when one of the windows has gone or moved.
        PopupWindows(detail::UiHost& host, PlatformProxy& platform, std::function<void()> uncovered) : host_(host), platform_(platform), uncovered_(std::move(uncovered)) {}
        ~PopupWindows() { clear(); }
        PopupWindows(const PopupWindows&) = delete;
        PopupWindows& operator=(const PopupWindows&) = delete;

        /// Whether popups can be shown beyond the native window. Not before update() has seen that window.
        [[nodiscard]] bool available() const { return works_ == 1; }
        /// Makes the native windows agree with what the host has painted last. Call after its frame().
        /// @param parent the native window of the host; nullptr closes them all.
        void update(CNA::Platform::IPlatformWindow* parent);
        void clear();
        /// Shows all pictures again, after the window system has lost them.
        void repaint() { stale_ = true; }
        /// Whether one of them has the keyboard. Without a window manager SDL gives it to every window that
        /// appears; the stage of the popups has the focus then all the same.
        [[nodiscard]] bool hasFocus() const;
        /// Where the popup with this native window is in its host, if it is one of these.
        [[nodiscard]] std::optional<geometry::Point2D> placeOf(CNA::Platform::WindowId id) const;

    private:
        struct Shown
        {
            void* handle = nullptr; ///< of SDL
            CNA::Platform::IPlatformWindow* parent = nullptr; ///< the window of the stage, which gets the keyboard back
            std::unique_ptr<CNA::Platform::IPlatformWindow> window;
            std::unique_ptr<CNA::Platform::IPlatformSurfacePresenter> presenter;
            CNA::Platform::WindowId id = 0;
            geometry::Bounds bounds;
            bool stale = true;
        };
        void close(Shown& shown);
        void present(Shown& shown, const detail::DrawList& picture);

        detail::UiHost& host_;
        PlatformProxy& platform_;
        std::function<void()> uncovered_;
        std::map<const stage::Window*, Shown> shown_;
        std::vector<detail::Pixel> pixels_;
        std::uint64_t frame_ = 0;
        int works_ = -1; ///< whether the platform makes windows for popups: not known yet, no, yes
        bool stale_ = false;
    };
}
