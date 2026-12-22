// SPDX-License-Identifier: MIT
#pragma once

#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "CnaPlatform.hpp"
#include "PlatformProxy.hpp"
#include "PopupWindows.hpp"

namespace cnaui::cna
{
    class StageWindow;

    /// What a further native window needs from the toolkit that it belongs to.
    class StageWindowOwner
    {
    public:
        virtual ~StageWindowOwner() = default;
        [[nodiscard]] virtual PlatformProxy& platform() = 0;
        [[nodiscard]] virtual Microsoft::Xna::Framework::Graphics::GraphicsDevice* graphicsDevice() = 0;
        /// The window of the game, or nullptr before there is one.
        [[nodiscard]] virtual CNA::Platform::IPlatformWindow* gameWindow() = 0;
        [[nodiscard]] virtual std::unique_ptr<detail::NativeWindow> open(const detail::NativeWindowRequest& request) = 0;
        virtual bool runFrame() = 0;
        virtual void added(StageWindow& window) = 0;
        virtual void removed(StageWindow& window) = 0;
        /// A window has moved, changed its size or gone: what was below it must be shown again. Not every
        /// window system tells so.
        virtual void uncovered() = 0;
        /// The window of a host, for stages that are owned by another one.
        [[nodiscard]] virtual CNA::Platform::IPlatformWindow* windowOf(const detail::UiHost* host) = 0;
    };

    /// The native window of a stage other than the primary one, in a standalone application.
    ///
    /// CNA draws with the graphics device into the window of the game only. This window gets its picture
    /// from CNAUI's own renderer for memory, and shows it through CNA's platform.
    class StageWindow final : public detail::NativeWindow, private CnaPlatform
    {
    public:
        StageWindow(StageWindowOwner& owner, const detail::NativeWindowRequest& request);
        ~StageWindow() override;

        [[nodiscard]] detail::UiHost& host() override { return host_; }
        void show() override;
        void close() override;

        /// One frame: follows the native window, brings the scene up to date and shows it if it has changed.
        /// Returns whether it has.
        bool step();
        /// The window system may have lost the picture.
        void repaint()
        {
            stale_ = true;
            popups_.repaint();
        }
        /// The toolkit is going: lets go of everything that belongs to it.
        void detach();
        [[nodiscard]] CNA::Platform::IPlatformWindow* window() const { return window_.get(); }
        [[nodiscard]] bool hasFocus() const { return window_ && (window_->HasFocus() || popups_.hasFocus()); }
        /// Where the popup with this native window is in the host of the stage, if it is one of its popups.
        [[nodiscard]] std::optional<geometry::Point2D> popupAt(CNA::Platform::WindowId id) const { return popups_.placeOf(id); }
        /// Shows the pointer that the scene asked for last; called when the pointer comes in.
        void showCursor();

    private:
        void setTitle(const std::string& title) override;
        void setContentSize(double width, double height) override;
        void setResizable(bool resizable) override;
        void setDecorated(bool decorated) override;
        bool setFullScreen(bool fullScreen) override;
        void setIconified(bool iconified) override;
        bool setPosition(double x, double y) override;
        [[nodiscard]] std::optional<geometry::Point2D> position() const override;
        [[nodiscard]] std::optional<geometry::Bounds> monitorBounds() const override;
        [[nodiscard]] std::pair<double, double> monitorSize() const override;
        [[nodiscard]] std::vector<Monitor> monitors() const override { return owner_ != nullptr ? monitorsOf(owner_->platform()) : std::vector<Monitor>(); }
        void toFront() override;
        void setIcon(int width, int height, const std::vector<detail::Pixel>& pixels) override;
        void setAlwaysOnTop(bool onTop) override;
        void setOpacity(double opacity) override;
        void setSizeLimits(double minWidth, double minHeight, double maxWidth, double maxHeight) override;
        [[nodiscard]] std::unique_ptr<detail::NativeWindow> openWindow(const detail::NativeWindowRequest& request) override;
        [[nodiscard]] bool showsOverhangs() const override { return owner_ != nullptr && popups_.available(); }
        void setCursor(const scene::Cursor& cursor) override;
        void setTextInput(const std::optional<geometry::Bounds>& area) override;
        bool runNestedFrame() override;
        [[nodiscard]] Microsoft::Xna::Framework::Graphics::GraphicsDevice* device() override;
        void heard(const CNA::Platform::WindowEvent& event);
        void present();

        StageWindowOwner* owner_;
        detail::NativeWindowRequest request_;
        detail::UiHost host_;
        PopupWindows popups_;
        std::unique_ptr<CNA::Platform::IPlatformWindow> window_;
        std::unique_ptr<CNA::Platform::IPlatformSurfacePresenter> presenter_;
        int width_ = 1, height_ = 1;
        CNA::Platform::WindowBounds bounds_; ///< as seen last
        std::optional<std::pair<int, int>> place_; ///< asked for before the window exists
        scene::Cursor cursor_;
        std::vector<std::uint8_t> icon_;
        int iconWidth_ = 0, iconHeight_ = 0;
        bool onTop_ = false;
        double opacity_ = 1;
        int limits_[4] = {0, 0, 0, 0}; ///< least width and height, most width and height
        std::vector<detail::Pixel> pixels_;
        std::uint64_t shown_ = 0; ///< the frame of the host that the window shows
        bool stale_ = true;      ///< the window system lost the picture
        bool closeAsked_ = false;
        bool textInput_ = false;
    };
}
