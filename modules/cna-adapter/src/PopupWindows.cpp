// SPDX-License-Identifier: MIT
#include "PopupWindows.hpp"

#include <algorithm>
#include <cmath>

#include "CNAUI/detail/render/SoftwareRenderer.hpp"
#include "NativeWindows.hpp"

namespace cnaui::cna
{
    using namespace CNA::Platform;

    void PopupWindows::close(Shown& shown)
    {
        if (shown.id != 0)
            platform_.forgetOwnWindow(shown.id);
        shown.presenter.reset();
        shown.window.reset();
        native::destroyPopup(std::exchange(shown.handle, nullptr));
        // Where no window manager looks after the keyboard, the window system has given it to the popup, and with
        // the popup it is gone. The stage that the popup belonged to gets it back.
        if (const auto* parent = std::exchange(shown.parent, nullptr))
            native::takeLostKeyboard(*parent);
        if (uncovered_)
            uncovered_(); // what was below it must be shown again
    }

    void PopupWindows::clear()
    {
        for (auto& [window, shown] : shown_)
            close(shown);
        shown_.clear();
    }

    bool PopupWindows::hasFocus() const
    {
        return std::ranges::any_of(shown_, [](const auto& entry) { return entry.second.window && entry.second.window->HasFocus(); });
    }

    std::optional<geometry::Point2D> PopupWindows::placeOf(WindowId id) const
    {
        for (const auto& [window, shown] : shown_)
            if (shown.id == id)
                return geometry::Point2D(shown.bounds.getMinX(), shown.bounds.getMinY());
        return std::nullopt;
    }

    void PopupWindows::update(IPlatformWindow* parent)
    {
        if (parent != nullptr && works_ < 0)
            works_ = platform_.Supports(PlatformCapability::SurfacePresentation) && native::canPopup(platform_, *parent) ? 1 : 0;
        if (parent == nullptr || !available())
            return clear();
        const auto& overhangs = host_.overhangs();
        const bool painted = host_.frameNumber() != frame_ || std::exchange(stale_, false);
        frame_ = host_.frameNumber();
        // Those that are gone, or inside the native window again.
        for (auto it = shown_.begin(); it != shown_.end();)
            if (std::ranges::none_of(overhangs, [&](const auto& overhang) { return overhang.window == it->first; }))
            {
                close(it->second);
                it = shown_.erase(it);
            }
            else
                ++it;
        const auto whole = [](double value) { return static_cast<int>(std::lround(value)); };
        for (const auto& overhang : overhangs)
        {
            const auto& b = overhang.bounds;
            Shown& shown = shown_[overhang.window];
            if (shown.handle == nullptr)
            {
                // Where no window manager looks after the keyboard, SDL gives it to every window that it shows, a popup
                // too, which has no text input: typed text was lost (reported). The stage that had it gets it back.
                const bool hadKeyboard = native::hasKeyboard(*parent);
                shown.handle = native::createPopup(platform_, *parent, whole(b.getMinX()), whole(b.getMinY()), whole(b.getWidth()), whole(b.getHeight()));
                if (hadKeyboard && shown.handle != nullptr && !native::hasKeyboard(*parent))
                    native::giveKeyboard(*parent);
                if (shown.handle == nullptr)
                {
                    works_ = 0; // popups stay inside their window from now on
                    host_.requestFrame();
                    continue;
                }
                shown.parent = parent;
                shown.id = native::idOf(shown.handle);
                shown.window = platform_.AdoptWindow(shown.id);
                platform_.adoptOwnWindow(shown.id, [this, window = overhang.window](const WindowEvent& event) {
                    if (const auto found = shown_.find(window); found != shown_.end() && event.kind == WindowEventKind::Exposed)
                        found->second.stale = true;
                });
                shown.presenter = platform_.CreateSurfacePresenter(*shown.window);
                shown.presenter->SetScaleMode(PresentScaleMode::Native, PresentFilter::Nearest);
                shown.bounds = b;
                shown.stale = true;
            }
            else if (shown.bounds != b)
            {
                native::placePopup(shown.handle, whole(b.getMinX()), whole(b.getMinY()), whole(b.getWidth()), whole(b.getHeight()));
                if (uncovered_)
                    uncovered_();
                shown.bounds = b;
                shown.stale = true;
            }
            if (painted || std::exchange(shown.stale, false))
                present(shown, overhang.picture);
            shown.stale = false;
        }
        std::erase_if(shown_, [](const auto& entry) { return entry.second.handle == nullptr; });
    }

    void PopupWindows::present(Shown& shown, const detail::DrawList& picture)
    {
        const WindowSize size = shown.window->GetPixelSize();
        if (size.width <= 0 || size.height <= 0)
            return;
        const auto width = static_cast<std::size_t>(size.width), height = static_cast<std::size_t>(size.height);
        pixels_.assign(width * height, 0);
        detail::drawSoftware(picture, pixels_, size.width, size.height);
        // The window is a rectangle and not transparent, but popups have round corners. What is left open there
        // gets the color of the nearest pixel of the popup in its row, so that a corner looks square and not white.
        const auto opaque = [](detail::Pixel pixel) { return (pixel >> 24) == 255; };
        for (std::size_t y = 0; y < height; ++y)
        {
            detail::Pixel* row = pixels_.data() + y * width;
            std::size_t first = 0;
            while (first < width && !opaque(row[first]))
                ++first;
            detail::Pixel behind = first < width ? row[first] : detail::packPixel(255, 255, 255, 255);
            for (std::size_t x = 0; x < width; ++x)
            {
                if (opaque(row[x]))
                {
                    behind = row[x];
                    continue;
                }
                // Premultiplied colors: the pixel over what is behind it.
                const std::uint32_t rest = 255 - (row[x] >> 24);
                detail::Pixel mixed = 0xFF000000U;
                for (const int shift : {0, 8, 16})
                    mixed |= std::min<std::uint32_t>(255, ((row[x] >> shift) & 0xFF) + ((behind >> shift) & 0xFF) * rest / 255) << shift;
                row[x] = mixed;
            }
        }
        SurfaceFrame frame;
        frame.pixels = reinterpret_cast<const std::uint8_t*>(pixels_.data());
        frame.width = size.width;
        frame.height = size.height;
        frame.strideBytes = size.width * 4;
        shown.presenter->Present(frame);
    }
}
