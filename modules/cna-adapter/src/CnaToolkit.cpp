// SPDX-License-Identifier: MIT
#include "CNAUI/detail/Toolkit.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <stdexcept>
#include <thread>
#if defined(__EMSCRIPTEN__)
#include <emscripten.h>
#endif

#include "CNA/Platform/PlatformFactory.hpp"
#include "CnaPlatform.hpp"
#include "CnaRenderer.hpp"
#include "InputPump.hpp"
#include "NativeWindows.hpp"
#include "PlatformProxy.hpp"
#include "PopupWindows.hpp"
#include "StageWindow.hpp"
#include "CNAUI/scene/Scene.hpp"
#include "CNAUI/stage/Window.hpp"
#include "Microsoft/Xna/Framework/Game.hpp"
#include "Microsoft/Xna/Framework/GameWindow.hpp"
#include "Microsoft/Xna/Framework/Graphics/DisplayMode.hpp"
#include "Microsoft/Xna/Framework/Graphics/GraphicsAdapter.hpp"
#include "Microsoft/Xna/Framework/GraphicsDeviceManager.hpp"

namespace cnaui::cna
{
    using namespace Microsoft::Xna::Framework;

    namespace
    {
        /// The hidden game of a standalone application. It only owns the window, polls the
        /// platform and draws; handlers of the application never run inside its frame, so they may
        /// run nested frames.
        class WindowGame final : public Game
        {
        public:
            WindowGame(detail::UiHost& host, std::unique_ptr<PlatformProxy> platform)
                : Game(std::move(platform)), host_(host), proxy_(static_cast<PlatformProxy*>(&GetPlatformEXT())), graphics_(this)
            {
                graphics_.setPreferredPresentationModeProperty(PresentationMode::NativeBackBuffer);
                graphics_.setSynchronizeWithVerticalRetraceProperty(true);
                // HiDef where the adapter has it: Reach, the default, blends alpha only as it blends colour and limits
                // textures; the renderer copes with Reach, but the alpha of some blend modes then differs.
                if (Graphics::GraphicsAdapter::getDefaultAdapterProperty().IsProfileSupported(Graphics::GraphicsProfile::HiDef))
                    graphics_.setGraphicsProfileProperty(Graphics::GraphicsProfile::HiDef);
                // A game with a fixed time step waits for its next frame partly by spinning, which costs
                // a tenth of a processor or more in an application that does nothing. An application
                // needs no fixed steps, so the frames are paced here, by sleeping only.
                setIsFixedTimeStepProperty(false);
                setIsMouseVisibleProperty(true);
            }
            ~WindowGame() override { renderer_.reset(); }

            /// False when the window is to be closed.
            bool frame()
            {
                using Clock = std::chrono::steady_clock;
                if (started_)
                {
#if defined(__EMSCRIPTEN__)
                    // The browser draws the page and delivers its events only while the program waits for it.
                    const auto wait = std::chrono::duration_cast<std::chrono::milliseconds>(nextFrame_ - Clock::now());
                    emscripten_sleep(static_cast<unsigned>(std::max<std::chrono::milliseconds::rep>(0, wait.count())));
#else
                    std::this_thread::sleep_until(nextFrame_);
#endif
                }
                // Nothing has changed for a second: half as many frames are enough to notice the next event.
                nextFrame_ = std::max(nextFrame_, Clock::now()) + std::chrono::microseconds(quietFrames_ > 60 ? 33'333 : 16'667);
                if (!started_)
                {
                    started_ = true;
                    RunFrameEXT();
                }
                else
                    RunOneFrame();
                // Going on is possible after CNA has ended its loop because of the close button.
                return std::exchange(RunApplication, true);
            }
            void finish()
            {
                if (!started_)
                    return;
                Exit();
                RunFrameEXT();
            }
            [[nodiscard]] bool isStarted() const { return started_; }
            /// Something has changed outside of the window of the game.
            void wake() { quietFrames_ = 0; }
            void setSize(int width, int height)
            {
                if (width <= 0 || height <= 0 || (width == graphics_.getPreferredBackBufferWidthProperty() && height == graphics_.getPreferredBackBufferHeightProperty()))
                    return;
                graphics_.setPreferredBackBufferWidthProperty(width);
                graphics_.setPreferredBackBufferHeightProperty(height);
                if (started_)
                    graphics_.ApplyChanges();
            }
            /// Gives the back buffer the size of the window.
            void follow(const Rectangle& client)
            {
                if (client.Width <= 0 || client.Height <= 0 || (client.Width == graphics_.getPreferredBackBufferWidthProperty() && client.Height == graphics_.getPreferredBackBufferHeightProperty()))
                    return;
                // CNA puts a window whose back buffer changes into the middle of the monitor. A window stays
                // where its user or the application has put it.
                auto* window = proxy_->gameWindow();
                const bool placed = window != nullptr && native::hasPlaces(*window) && !graphics_.getIsFullScreenProperty();
                const auto before = placed ? window->GetClientBounds() : CNA::Platform::WindowBounds();
                setSize(client.Width, client.Height);
                if (!placed)
                    return;
                window->Sync();
                if (const auto after = window->GetClientBounds(); after.x != before.x || after.y != before.y)
                {
                    native::move(*proxy_, *window, before.x, before.y);
                    window->Sync(); // whoever asks for the place next must not get the one in the middle
                }
            }
            /// @param monitor the size of the monitor that the window is on, in pixels, if it is known.
            void setFullScreen(bool fullScreen, std::optional<std::pair<int, int>> monitor = std::nullopt)
            {
                if (graphics_.getIsFullScreenProperty() == fullScreen)
                    return;
                // The back buffer follows the window while that fills the screen. Afterwards the window gets the
                // size again that it had before, as a stage does in JavaFX.
                if (fullScreen)
                {
                    windowed_ = {graphics_.getPreferredBackBufferWidthProperty(), graphics_.getPreferredBackBufferHeightProperty()};
                    // CNA takes the display mode that is closest to the back buffer. With the size of the window that
                    // is a smaller mode, and the monitor changes its resolution; a stage of JavaFX leaves it alone.
                    if (!monitor)
                    {
                        const auto mode = Microsoft::Xna::Framework::Graphics::GraphicsAdapter::getDefaultAdapterProperty().getCurrentDisplayModeProperty();
                        monitor = std::pair{mode.getWidthProperty(), mode.getHeightProperty()};
                    }
                    if (monitor->first > 0 && monitor->second > 0)
                    {
                        graphics_.setPreferredBackBufferWidthProperty(monitor->first);
                        graphics_.setPreferredBackBufferHeightProperty(monitor->second);
                    }
                }
                else if (windowed_.first > 0 && windowed_.second > 0)
                {
                    graphics_.setPreferredBackBufferWidthProperty(windowed_.first);
                    graphics_.setPreferredBackBufferHeightProperty(windowed_.second);
                }
                graphics_.setIsFullScreenProperty(fullScreen);
                if (started_)
                    graphics_.ApplyChanges();
            }

        protected:
            void Update(GameTime& time) override
            {
                Game::Update(time);
                const Rectangle client = getWindowProperty().getClientBoundsProperty();
                follow(client); // the user or the application resized the window
                const auto& viewport = getGraphicsDeviceProperty().getViewportProperty();
                host_.resize(viewport.getWidthProperty(), viewport.getHeightProperty());
                if (host_.frameNumber() == drawnFrame_ && !host_.isFrameNeeded() && getIsActiveProperty() == wasActive_)
                {
                    SuppressDraw();
                    ++quietFrames_;
                }
                else
                    quietFrames_ = 0;
                wasActive_ = getIsActiveProperty();
            }
            void Draw(const GameTime& time) override
            {
                auto& device = getGraphicsDeviceProperty();
                // A stage without a scene shows black, as in JavaFX.
                const auto* main = host_.mainWindow();
                device.Clear(main != nullptr && main->getScene() == nullptr ? Color::Black : Color::White);
                if (!renderer_)
                {
                    renderer_ = std::make_unique<CnaRenderer>(device);
                    host_.setMeshesLitByRenderer(renderer_->lightsMeshes()); // decision 19
                }
                const detail::DrawList& picture = host_.frame();
                const std::uint64_t number = host_.frameNumber(); // a CnaView may ask for the next one while it draws
                renderer_->draw(picture);
                drawnFrame_ = number;
                Game::Draw(time);
            }
            void UnloadContent() override { renderer_.reset(); }

        private:
            detail::UiHost& host_;
            PlatformProxy* proxy_; ///< the platform of this game
            GraphicsDeviceManager graphics_;
            std::pair<int, int> windowed_{0, 0}; ///< the size of the back buffer before the window filled the screen
            std::unique_ptr<CnaRenderer> renderer_;
            std::uint64_t drawnFrame_ = 0;
            std::chrono::steady_clock::time_point nextFrame_;
            int quietFrames_ = 0;
            bool started_ = false;
            bool wasActive_ = false;
        };

        class CnaToolkit final : public detail::Toolkit, private CnaPlatform, private StageWindowOwner
        {
        public:
            CnaToolkit() : host_(static_cast<CnaPlatform&>(*this)), game_(host_, makeProxy()), input_(host_, game_.getWindowProperty()) {}
            Microsoft::Xna::Framework::Graphics::GraphicsDevice* device() override { return &game_.getGraphicsDeviceProperty(); }
            ~CnaToolkit() override
            {
                // Stages may outlive the toolkit, but their windows belong to the platform of the game.
                for (StageWindow* window : std::vector<StageWindow*>(windows_))
                    window->detach();
                windows_.clear();
                popups_.clear();
                try
                {
                    game_.finish();
                }
                catch (...) // NOLINT(bugprone-empty-catch): the application is over
                {
                }
            }
            detail::UiHost& host() override { return host_; }
            bool frame() override
            {
                const bool open = game_.frame();
                if (proxy_->takeExposure())
                    uncovered_ = std::max(uncovered_, 2);
                popups_.update(host_.mainWindow() != nullptr ? proxy_->gameWindow() : nullptr);
                if (uncovered_ > 0)
                {
                    // Nothing has changed, but the window system has lost a part of the pictures.
                    --uncovered_;
                    host_.requestFrame();
                    popups_.repaint();
                    for (StageWindow* window : windows_)
                        window->repaint();
                }
                route();
                input_.poll(keyboard_ != nullptr, shift_.getX(), shift_.getY(), 1);
                for (StageWindow* window : std::vector<StageWindow*>(windows_))
                    if (std::ranges::find(windows_, window) != windows_.end() && window->step()) // an earlier one may have closed it
                        game_.wake(); // something moves there: no slower frames
                follow();
                return open;
            }
            [[nodiscard]] bool hasWindows() const override { return !windows_.empty(); }
            [[nodiscard]] bool isQuitting() const override { return proxy_->isQuitting(); }
            void setFrameRunner(std::function<bool()> runner) override { runner_ = std::move(runner); }

        private:
            [[nodiscard]] std::unique_ptr<PlatformProxy> makeProxy()
            {
#if defined(__linux__)
                // Wayland neither tells nor takes the places of windows, so that Stage::setX() could do nothing
                // there. JavaFX goes through X11 on Linux for the same reason. The user's own choice wins.
                const auto set = [](const char* name) {
                    const char* value = std::getenv(name);
                    return value != nullptr && *value != 0;
                };
                if (!set("SDL_VIDEO_DRIVER") && !set("SDL_VIDEODRIVER") && set("DISPLAY"))
                    ::setenv("SDL_VIDEO_DRIVER", "x11,wayland", 0);
#endif
                auto proxy = std::make_unique<PlatformProxy>(CNA::Platform::PlatformFactory::Create());
                proxy_ = proxy.get();
                return proxy;
            }

            /// Finds the windows that have the keyboard and the pointer, and tells every host about its focus.
            void route()
            {
                const bool active = game_.getIsActiveProperty() || popups_.hasFocus();
                host_.setFocused(active);
                keyboard_ = active ? &host_ : nullptr;
                detail::UiHost* pointer = &host_;
                const auto* mouse = proxy_->GetMouse();
                const auto under = mouse != nullptr ? mouse->GetSnapshot().window : 0;
                StageWindow* entered = nullptr;
                // A popup beyond its native window has a native window of its own: the pointer is then at a place
                // of the host of the popup that is given from the corner of that window.
                auto beyond = popups_.placeOf(under);
                for (StageWindow* window : windows_)
                {
                    if (window->hasFocus())
                        keyboard_ = &window->host();
                    const auto popup = window->popupAt(under);
                    if (popup || (window->window() != nullptr && window->window()->GetId() == under))
                    {
                        pointer = &window->host();
                        entered = window;
                        beyond = popup;
                    }
                }
                // What is to be taken from the place that CNA tells for the mouse to get the place in the host.
                shift_ = {};
                float desktopX = 0, desktopY = 0;
                auto* held = input_.isHeld() ? windowOf(pointer_) : nullptr;
                if (held != nullptr && pointer != pointer_ && native::hasPlaces(*held) && mouse != nullptr && mouse->TryGetGlobalPosition(desktopX, desktopY))
                {
                    // A button is down: the mouse belongs to the window that it went down in, wherever the pointer
                    // is now, until the button is up again. A drag that ends over another window of the
                    // application must end in the host that it began in.
                    const auto corner = held->GetClientBounds();
                    const auto told = Microsoft::Xna::Framework::Input::Mouse::GetState();
                    shift_ = {told.getXProperty() - (static_cast<double>(desktopX) - corner.x), told.getYProperty() - (static_cast<double>(desktopY) - corner.y)};
                    pointer = pointer_;
                    entered = nullptr;
                    for (StageWindow* window : windows_)
                        if (&window->host() == pointer_)
                            entered = window;
                    beyond = geometry::Point2D(); // anywhere counts as inside
                }
                else if (beyond)
                {
                    shift_ = geometry::Point2D() - *beyond;
                    // CNA counts from the corner of the window under the pointer, but takes the corner of a popup
                    // for one on the desktop while SDL means it inside its parent. Where the place of the pointer
                    // on the desktop is known, it is the better witness.
                    auto* parent = entered != nullptr ? entered->window() : proxy_->gameWindow();
                    float x = 0, y = 0;
                    if (parent != nullptr && native::hasPlaces(*parent) && mouse->TryGetGlobalPosition(x, y))
                    {
                        const auto corner = parent->GetClientBounds();
                        const auto told = Microsoft::Xna::Framework::Input::Mouse::GetState();
                        shift_ = {told.getXProperty() - (static_cast<double>(x) - corner.x), told.getYProperty() - (static_cast<double>(y) - corner.y)};
                    }
                }
                if (pointer != pointer_)
                {
                    // There is one pointer for all windows; it looks as the scene below it wants.
                    if (entered != nullptr)
                        entered->showCursor();
                    else
                        CnaPlatform::setCursor(cursor_);
                }
                pointer_ = pointer;
                input_.setTargets(keyboard_, pointer_, beyond.has_value());
            }
            /// Takes over the place and the state of the window of the game.
            void follow()
            {
                auto* window = proxy_->gameWindow();
                if (window == nullptr)
                    return;
                for (const auto& action : std::exchange(pending_, {}))
                    action(*window);
                if (host_.mainWindow() == nullptr)
                    return;
                host_.nativeIconified(window->IsMinimized());
                if (!native::hasPlaces(*window))
                    return;
                if (const auto place = std::exchange(wanted_, std::nullopt))
                {
                    // Where the application wanted its primary stage before the game had started.
                    window->Sync();
                    native::move(*proxy_, *window, place->first, place->second);
                    window->Sync();
                }
                const auto bounds = window->GetClientBounds();
                host_.nativeMoved({static_cast<double>(bounds.x), static_cast<double>(bounds.y)});
            }

            // ---- the window of the game ----------------------------------------------------------------
            void setTitle(const std::string& title) override { game_.getWindowProperty().setTitleProperty(title); }
            void setContentSize(double width, double height) override
            {
                // CNA puts a window that gets another size into the middle of the monitor again. A stage keeps
                // its corner, as in JavaFX.
                const int w = static_cast<int>(std::ceil(width)), h = static_cast<int>(std::ceil(height));
                auto* window = game_.isStarted() ? proxy_->gameWindow() : nullptr;
                if (window == nullptr)
                    game_.setSize(w, h); // the size that the game makes its window with
                else if (const auto now = window->GetClientBounds(); w > 0 && h > 0 && (now.width != w || now.height != h))
                {
                    // The window itself gets the size, as if the user had dragged its edge, and the game follows
                    // it in its next frame. The other way round, CNA's renderer goes on drawing for the old
                    // size. Window systems take their time; the next change must start from what this one
                    // has done.
                    window->Sync();
                    const auto corner = position();
                    window->SetSize(w, h);
                    window->Sync();
                    if (corner)
                    {
                        setPosition(corner->getX(), corner->getY());
                        window->Sync();
                    }
                }
                if (std::exchange(hidden_, false) && proxy_->gameWindow() != nullptr)
                    proxy_->gameWindow()->Show(); // the primary stage is shown again
            }
            void mainWindowHidden() override
            {
                // The application may go on: with other stages, or without a window if it does not end with its
                // last one (Platform::setImplicitExit).
                if (auto* window = proxy_->gameWindow(); window != nullptr && game_.isStarted())
                {
                    window->Hide();
                    hidden_ = true;
                }
            }
            [[nodiscard]] std::pair<double, double> monitorSize() const override
            {
                const auto mode = Microsoft::Xna::Framework::Graphics::GraphicsAdapter::getDefaultAdapterProperty().getCurrentDisplayModeProperty();
                return {mode.getWidthProperty(), mode.getHeightProperty()};
            }
            void setResizable(bool resizable) override { game_.getWindowProperty().setAllowUserResizingProperty(resizable); }
            void setDecorated(bool decorated) override
            {
                proxy_->decorateGameWindow(decorated); // CNA does not use its property when it makes the window
                game_.getWindowProperty().setIsBorderlessEXTProperty(!decorated);
            }
            bool setFullScreen(bool fullScreen) override
            {
                // CNA puts a window that leaves the full screen into the middle of the monitor; a stage goes back
                // to where it was.
                if (fullScreen)
                    windowedPlace_ = game_.isStarted() ? position() : std::nullopt;
                std::optional<std::pair<int, int>> monitor;
                if (const auto bounds = fullScreen ? monitorBounds() : std::nullopt)
                    monitor = std::pair{static_cast<int>(std::lround(bounds->getWidth())), static_cast<int>(std::lround(bounds->getHeight()))};
                game_.setFullScreen(fullScreen, monitor);
                if (auto* window = proxy_->gameWindow(); !fullScreen && windowedPlace_ && window != nullptr)
                {
                    window->Sync();
                    setPosition(windowedPlace_->getX(), windowedPlace_->getY());
                    window->Sync();
                }
                uncovered(); // the picture is of another size now
                return true;
            }
            void setIconified(bool iconified) override { iconified ? game_.getWindowProperty().MinimizeEXT() : game_.getWindowProperty().RestoreEXT(); }
            bool setPosition(double x, double y) override
            {
                const int left = static_cast<int>(std::lround(x)), top = static_cast<int>(std::lround(y));
                auto* window = proxy_->gameWindow();
                if (window == nullptr || !game_.isStarted())
                {
                    // The game makes its window there. When it starts, CNA puts the window into the middle of the
                    // monitor all the same, so the place is kept for follow().
                    proxy_->placeGameWindow(left, top);
                    wanted_ = {left, top};
                    return true;
                }
                const auto now = window->GetClientBounds();
                return (now.x == left && now.y == top) || native::move(*proxy_, *window, left, top);
            }
            [[nodiscard]] std::optional<geometry::Point2D> position() const override
            {
                if (wanted_)
                    return geometry::Point2D(wanted_->first, wanted_->second);
                const auto* window = proxy_->gameWindow();
                if (window == nullptr || !native::hasPlaces(*window))
                    return std::nullopt;
                const auto bounds = window->GetClientBounds();
                return geometry::Point2D(bounds.x, bounds.y);
            }
            [[nodiscard]] std::optional<geometry::Bounds> monitorBounds() const override
            {
                auto* displays = proxy_->GetDisplays();
                if (displays == nullptr)
                    return std::nullopt;
                CNA::Platform::DisplayInfo display;
                if (const auto* window = proxy_->gameWindow(); window != nullptr && native::hasPlaces(*window) && displays->TryGetDisplayForWindow(*window, display))
                    return geometry::Bounds(display.x, display.y, display.width, display.height);
                // Before there is a window: the first monitor.
                const auto all = displays->GetDisplays();
                if (all.empty() || all.front().width <= 0)
                    return std::nullopt;
                return geometry::Bounds(all.front().x, all.front().y, all.front().width, all.front().height);
            }
            [[nodiscard]] std::vector<Monitor> monitors() const override { return monitorsOf(*proxy_); }
            void toFront() override
            {
                if (auto* window = proxy_->gameWindow())
                    native::raise(*proxy_, *window);
            }
            void setIcon(int width, int height, const std::vector<detail::Pixel>& pixels) override
            {
                if (pixels.empty() || pixels.size() != static_cast<std::size_t>(std::max(0, width)) * static_cast<std::size_t>(std::max(0, height)))
                    return;
                later([this, width, height, bytes = iconBytes(pixels)](auto& window) { native::setIcon(*proxy_, window, width, height, bytes.data()); });
            }
            void setAlwaysOnTop(bool onTop) override { later([this, onTop](auto& window) { native::setAlwaysOnTop(*proxy_, window, onTop); }); }
            void setOpacity(double opacity) override { later([this, opacity](auto& window) { native::setOpacity(*proxy_, window, std::clamp(opacity, 0.0, 1.0)); }); }
            void setSizeLimits(double minWidth, double minHeight, double maxWidth, double maxHeight) override
            {
                const auto whole = [](double value) { return static_cast<int>(std::ceil(std::clamp(value, 0.0, 1e6))); };
                later([this, a = whole(minWidth), b = whole(minHeight), c = whole(maxWidth), d = whole(maxHeight)](auto& window) { native::setSizeLimits(*proxy_, window, a, b, c, d); });
            }
            /// Does something with the window of the game: now, or as soon as the game has made it.
            void later(std::function<void(CNA::Platform::IPlatformWindow&)> action)
            {
                if (auto* window = proxy_->gameWindow())
                    action(*window);
                else
                    pending_.push_back(std::move(action));
            }
            void setCursor(const scene::Cursor& cursor) override
            {
                cursor_ = cursor;
                if (pointer_ == &host_)
                    CnaPlatform::setCursor(cursor);
            }
            [[nodiscard]] std::unique_ptr<detail::NativeWindow> openWindow(const detail::NativeWindowRequest& request) override { return open(request); }
            [[nodiscard]] bool showsOverhangs() const override { return popups_.available(); }
            bool runNestedFrame() override { return runFrame(); }

            // ---- further windows -----------------------------------------------------------------------
            [[nodiscard]] PlatformProxy& platform() override { return *proxy_; }
            [[nodiscard]] Microsoft::Xna::Framework::Graphics::GraphicsDevice* graphicsDevice() override { return device(); }
            [[nodiscard]] CNA::Platform::IPlatformWindow* gameWindow() override { return proxy_->gameWindow(); }
            [[nodiscard]] std::unique_ptr<detail::NativeWindow> open(const detail::NativeWindowRequest& request) override
            {
                using Capability = CNA::Platform::PlatformCapability;
#if defined(__EMSCRIPTEN__)
                // A page has one canvas: SDL would show a further window in the same one, through a 2D context that
                // takes it from the renderer. Stages are shown inside the primary one, as in a game.
                (void)request;
                return nullptr;
#endif
                if (!proxy_->Supports(Capability::MultipleWindows) || !proxy_->Supports(Capability::SurfacePresentation))
                    return nullptr;
                // The game must have its window first: CNA takes the first window of all for it.
                if (!game_.isStarted())
                {
                    if (host_.mainWindow() == nullptr)
                        return nullptr;
                    game_.frame();
                }
                return std::make_unique<StageWindow>(static_cast<StageWindowOwner&>(*this), request);
            }
            bool runFrame() override { return runner_ && runner_(); }
            void added(StageWindow& window) override { windows_.push_back(&window); }
            void uncovered() override { uncovered_ = 3; } // the window system needs a moment
            void removed(StageWindow& window) override
            {
                std::erase(windows_, &window);
                input_.forget(window.host());
                if (keyboard_ == &window.host())
                    keyboard_ = nullptr;
                if (pointer_ == &window.host())
                    pointer_ = &host_;
            }
            [[nodiscard]] CNA::Platform::IPlatformWindow* windowOf(const detail::UiHost* host) override
            {
                if (host == &host_)
                    return proxy_->gameWindow();
                for (StageWindow* window : windows_)
                    if (&window->host() == host)
                        return window->window();
                return nullptr;
            }

            PlatformProxy* proxy_ = nullptr; ///< owned by the game
            detail::UiHost host_;
            WindowGame game_;
            InputPump input_;
            PopupWindows popups_{host_, *proxy_, [this] { uncovered(); }};
            geometry::Point2D shift_; ///< from the place of the mouse as CNA tells it to the place in the host under the pointer
            std::vector<StageWindow*> windows_;
            detail::UiHost* keyboard_ = nullptr; ///< the host of the window with the keyboard
            detail::UiHost* pointer_ = &host_;   ///< the host of the window under the pointer
            scene::Cursor cursor_;
            bool hidden_ = false; ///< the window of the game, while other stages are open
            int uncovered_ = 0;   ///< frames that are still to be drawn again in every window
            std::optional<std::pair<int, int>> wanted_; ///< the place of the window of the game, asked for before the game started
            std::optional<geometry::Point2D> windowedPlace_; ///< where the window was before it filled the screen
            std::vector<std::function<void(CNA::Platform::IPlatformWindow&)>> pending_; ///< for the window of the game
            std::function<bool()> runner_;
        };
    }
}

namespace cnaui::detail
{
    std::unique_ptr<Toolkit> createToolkit() { return std::make_unique<cna::CnaToolkit>(); }
}
