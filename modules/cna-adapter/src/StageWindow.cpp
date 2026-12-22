// SPDX-License-Identifier: MIT
#include "StageWindow.hpp"

#include <algorithm>
#include <cmath>

#include "CNAUI/detail/render/SoftwareRenderer.hpp"
#include "NativeWindows.hpp"

namespace cnaui::cna
{
    using namespace CNA::Platform;

    StageWindow::StageWindow(StageWindowOwner& owner, const detail::NativeWindowRequest& request)
        : owner_(&owner), request_(request), host_(static_cast<CnaPlatform&>(*this)),
          popups_(host_, owner.platform(), [this] {
              if (owner_ != nullptr)
                  owner_->uncovered();
          })
    {
        owner.added(*this);
    }

    StageWindow::~StageWindow()
    {
        close();
        if (owner_ != nullptr)
            owner_->removed(*this);
    }

    void StageWindow::detach()
    {
        close();
        owner_ = nullptr;
    }

    void StageWindow::show()
    {
        if (window_ || owner_ == nullptr)
            return;
        auto& platform = owner_->platform();
        WindowDescription description;
        description.title = request_.title;
        description.width = width_;
        description.height = height_;
        description.resizable = request_.resizable;
        description.borderless = !request_.decorated;
        description.centered = !place_.has_value();
        if (place_)
        {
            description.x = place_->first;
            description.y = place_->second;
        }
        description.minimumWidth = limits_[0];
        description.minimumHeight = limits_[1];
        description.maximumWidth = limits_[2];
        description.maximumHeight = limits_[3];
        description.visible = false; // not before it belongs to its owner
        // A window system that places the windows itself, as Wayland does, refuses a place, and CNA throws. The
        // stage is then where the window system puts it, as the primary stage is.
        const IPlatformWindow* other = owner_->windowOf(request_.owner) != nullptr ? owner_->windowOf(request_.owner) : owner_->gameWindow();
        if (place_ && other != nullptr && !native::hasPlaces(*other))
        {
            description.centered = true;
            description.x = description.y = 0;
        }
        try
        {
            window_ = platform.createOwnWindow(description, [this](const WindowEvent& event) { heard(event); });
        }
        catch (const std::exception&)
        {
            if (description.centered)
                throw;
            description.centered = true;
            description.x = description.y = 0;
            window_ = platform.createOwnWindow(description, [this](const WindowEvent& event) { heard(event); });
        }
        if (IPlatformWindow* above = owner_->windowOf(request_.owner))
            native::setOwner(platform, *window_, *above, request_.modal);
        presenter_ = platform.CreateSurfacePresenter(*window_);
        presenter_->SetScaleMode(PresentScaleMode::Native, PresentFilter::Nearest);
        if (!icon_.empty())
            native::setIcon(platform, *window_, iconWidth_, iconHeight_, icon_.data());
        if (onTop_)
            native::setAlwaysOnTop(platform, *window_, true);
        if (opacity_ < 1)
            native::setOpacity(platform, *window_, opacity_);
        window_->Show();
        // Some window systems place a window only once it is on the screen.
        if (place_)
            native::move(platform, *window_, place_->first, place_->second);
        // A stage that is shown gets the keyboard, as in JavaFX; not every window manager gives it to a window
        // that belongs to another by itself.
        native::raise(platform, *window_);
        stale_ = true;
        (void)step();
    }

    void StageWindow::close()
    {
        if (!window_)
            return;
        popups_.clear();
        if (textInput_ && owner_ != nullptr)
            if (auto* text = owner_->platform().GetTextInput())
                text->Stop(window_->GetId());
        textInput_ = false;
        if (owner_ != nullptr)
            owner_->platform().forgetOwnWindow(window_->GetId());
        const bool focused = window_->HasFocus();
        presenter_.reset();
        window_.reset();
        if (owner_ == nullptr)
            return;
        owner_->uncovered();
        // The keyboard goes back to the stage that this one belongs to, as window managers do it; without
        // one nobody else would.
        if (focused)
            if (IPlatformWindow* back = owner_->windowOf(request_.owner) != nullptr ? owner_->windowOf(request_.owner) : owner_->gameWindow())
            {
                native::raise(owner_->platform(), *back);
                native::takeLostKeyboard(*back); // raising asks a window manager, which may not be there
            }
    }

    void StageWindow::heard(const WindowEvent& event)
    {
        switch (event.kind)
        {
        case WindowEventKind::CloseRequested: closeAsked_ = true; break;
        case WindowEventKind::Exposed:
        case WindowEventKind::Restored:
        case WindowEventKind::Resized:
        case WindowEventKind::PixelSizeChanged:
        case WindowEventKind::DisplayScaleChanged: stale_ = true; break;
        default: break;
        }
    }

    bool StageWindow::step()
    {
        if (!window_)
            return false;
        if (std::exchange(closeAsked_, false))
        {
            host_.closeRequested(); // hides the stage, which closes this window, unless the application refuses
            if (!window_)
                return false;
        }
        const WindowBounds bounds = window_->GetClientBounds();
        const WindowSize pixels = window_->GetPixelSize();
        if (bounds.width <= 0 || bounds.height <= 0 || pixels.width <= 0 || pixels.height <= 0)
            return false; // minimized
        if (bounds.x != bounds_.x || bounds.y != bounds_.y || bounds.width != bounds_.width || bounds.height != bounds_.height)
        {
            bounds_ = bounds;
            owner_->uncovered();
        }
        host_.resize(bounds.width, bounds.height, static_cast<double>(pixels.width) / bounds.width);
        if (native::hasPlaces(*window_))
            host_.nativeMoved({static_cast<double>(bounds.x), static_cast<double>(bounds.y)});
        host_.setFocused(hasFocus());
        host_.nativeIconified(window_->IsMinimized());
        host_.pulse();
        if (!window_)
            return false;
        const bool painted = stale_ || host_.isFrameNeeded() || host_.frameNumber() != shown_;
        if (painted)
        {
            const auto& list = host_.frame();
            shown_ = host_.frameNumber();
            stale_ = false;
            pixels_.assign(static_cast<std::size_t>(pixels.width) * static_cast<std::size_t>(pixels.height), detail::packPixel(255, 255, 255, 255));
            detail::drawSoftware(list, pixels_, pixels.width, pixels.height);
            present();
        }
        popups_.update(window_.get());
        return painted;
    }

    void StageWindow::present()
    {
        const WindowSize pixels = window_->GetPixelSize();
        if (pixels_.size() != static_cast<std::size_t>(pixels.width) * static_cast<std::size_t>(pixels.height))
            return;
        SurfaceFrame frame;
        frame.pixels = reinterpret_cast<const std::uint8_t*>(pixels_.data());
        frame.width = pixels.width;
        frame.height = pixels.height;
        frame.strideBytes = pixels.width * 4;
        presenter_->Present(frame);
    }

    void StageWindow::setTitle(const std::string& title)
    {
        request_.title = title;
        if (window_)
            window_->SetTitle(title);
    }
    void StageWindow::setContentSize(double width, double height)
    {
        width_ = std::max(1, static_cast<int>(std::ceil(width)));
        height_ = std::max(1, static_cast<int>(std::ceil(height)));
        if (!window_)
            return;
        const WindowBounds now = window_->GetClientBounds();
        if (now.width != width_ || now.height != height_)
            window_->SetSize(width_, height_);
    }
    void StageWindow::setResizable(bool resizable)
    {
        request_.resizable = resizable;
        if (window_)
            window_->SetResizable(resizable);
    }
    void StageWindow::setDecorated(bool decorated)
    {
        request_.decorated = decorated;
        if (window_)
            window_->SetBorderless(!decorated);
    }
    bool StageWindow::setFullScreen(bool fullScreen)
    {
        if (!window_)
            return false;
        window_->SetFullscreenMode(fullScreen ? WindowFullscreenMode::BorderlessFullscreen : WindowFullscreenMode::Windowed);
        return true;
    }
    void StageWindow::setIconified(bool iconified)
    {
        if (window_)
            iconified ? window_->Minimize() : window_->Restore();
    }
    bool StageWindow::setPosition(double x, double y)
    {
        place_ = {static_cast<int>(std::lround(x)), static_cast<int>(std::lround(y))};
        if (!window_ || owner_ == nullptr)
            return true; // show() places it
        const WindowBounds now = window_->GetClientBounds();
        return (now.x == place_->first && now.y == place_->second) || native::move(owner_->platform(), *window_, place_->first, place_->second);
    }
    std::optional<geometry::Point2D> StageWindow::position() const
    {
        if (!window_ || !native::hasPlaces(*window_))
            return std::nullopt;
        const WindowBounds bounds = window_->GetClientBounds();
        return geometry::Point2D(bounds.x, bounds.y);
    }
    std::optional<geometry::Bounds> StageWindow::monitorBounds() const
    {
        if (owner_ == nullptr)
            return std::nullopt;
        auto* displays = owner_->platform().GetDisplays();
        if (displays == nullptr)
            return std::nullopt;
        // Its own monitor; before it is shown that of its owner or of the application.
        IPlatformWindow* on = window_ ? window_.get() : owner_->windowOf(request_.owner) != nullptr ? owner_->windowOf(request_.owner) : owner_->gameWindow();
        DisplayInfo display;
        if (on != nullptr && native::hasPlaces(*on) && displays->TryGetDisplayForWindow(*on, display))
            return geometry::Bounds(display.x, display.y, display.width, display.height);
        return std::nullopt;
    }
    std::pair<double, double> StageWindow::monitorSize() const
    {
        const auto bounds = monitorBounds();
        return bounds ? std::pair(bounds->getWidth(), bounds->getHeight()) : std::pair(0.0, 0.0);
    }
    void StageWindow::toFront()
    {
        if (window_ && owner_ != nullptr)
            native::raise(owner_->platform(), *window_);
    }
    void StageWindow::setIcon(int width, int height, const std::vector<detail::Pixel>& pixels)
    {
        if (pixels.size() != static_cast<std::size_t>(std::max(0, width)) * static_cast<std::size_t>(std::max(0, height)))
            return;
        icon_ = iconBytes(pixels);
        iconWidth_ = width;
        iconHeight_ = height;
        if (window_ && owner_ != nullptr && !icon_.empty())
            native::setIcon(owner_->platform(), *window_, width, height, icon_.data());
    }
    void StageWindow::setAlwaysOnTop(bool onTop)
    {
        onTop_ = onTop;
        if (window_ && owner_ != nullptr)
            native::setAlwaysOnTop(owner_->platform(), *window_, onTop);
    }
    void StageWindow::setOpacity(double opacity)
    {
        opacity_ = std::clamp(opacity, 0.0, 1.0);
        if (window_ && owner_ != nullptr)
            native::setOpacity(owner_->platform(), *window_, opacity_);
    }
    void StageWindow::setSizeLimits(double minWidth, double minHeight, double maxWidth, double maxHeight)
    {
        const double all[4] = {minWidth, minHeight, maxWidth, maxHeight};
        for (int i = 0; i < 4; ++i)
            limits_[i] = static_cast<int>(std::ceil(std::clamp(all[i], 0.0, 1e6)));
        if (window_ && owner_ != nullptr)
            native::setSizeLimits(owner_->platform(), *window_, limits_[0], limits_[1], limits_[2], limits_[3]);
    }
    std::unique_ptr<detail::NativeWindow> StageWindow::openWindow(const detail::NativeWindowRequest& request) { return owner_ != nullptr ? owner_->open(request) : nullptr; }
    bool StageWindow::runNestedFrame() { return owner_ != nullptr && owner_->runFrame(); }
    Microsoft::Xna::Framework::Graphics::GraphicsDevice* StageWindow::device() { return owner_ != nullptr ? owner_->graphicsDevice() : nullptr; }

    void StageWindow::setCursor(const scene::Cursor& cursor)
    {
        // There is one pointer for all windows: the scene under it decides.
        cursor_ = cursor;
        if (owner_ != nullptr && window_ && owner_->platform().GetMouse() != nullptr && owner_->platform().GetMouse()->GetSnapshot().window == window_->GetId())
            CnaPlatform::setCursor(cursor);
    }
    void StageWindow::showCursor() { CnaPlatform::setCursor(cursor_); }

    void StageWindow::setTextInput(const std::optional<geometry::Bounds>& area)
    {
        auto* text = owner_ != nullptr && window_ ? owner_->platform().GetTextInput() : nullptr;
        if (text == nullptr)
            return;
        const auto id = window_->GetId();
        if (!area)
        {
            if (textInput_)
                text->Stop(id);
            textInput_ = false;
            return;
        }
        if (!textInput_)
            text->Start(id, TextInputType::Text);
        textInput_ = true;
        const double scale = host_.scale();
        text->SetInputArea(id, {static_cast<int>(area->getMinX() * scale), static_cast<int>(area->getMinY() * scale), std::max(1, static_cast<int>(area->getWidth() * scale)),
                                static_cast<int>(area->getHeight() * scale), 0});
    }
}
