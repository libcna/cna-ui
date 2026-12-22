// SPDX-License-Identifier: MIT
#include "CNAUI/detail/Toolkit.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <stdexcept>
#include <thread>

#include "CnaPlatform.hpp"
#include "CnaRenderer.hpp"
#include "InputPump.hpp"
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
            explicit WindowGame(detail::UiHost& host) : host_(host), graphics_(this)
            {
                graphics_.setPreferredPresentationModeProperty(PresentationMode::NativeBackBuffer);
                graphics_.setSynchronizeWithVerticalRetraceProperty(true);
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
                    std::this_thread::sleep_until(nextFrame_);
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
            void setSize(int width, int height)
            {
                if (width <= 0 || height <= 0 || (width == graphics_.getPreferredBackBufferWidthProperty() && height == graphics_.getPreferredBackBufferHeightProperty()))
                    return;
                graphics_.setPreferredBackBufferWidthProperty(width);
                graphics_.setPreferredBackBufferHeightProperty(height);
                if (started_)
                    graphics_.ApplyChanges();
            }
            void setFullScreen(bool fullScreen)
            {
                if (graphics_.getIsFullScreenProperty() == fullScreen)
                    return;
                graphics_.setIsFullScreenProperty(fullScreen);
                if (started_)
                    graphics_.ApplyChanges();
            }

        protected:
            void Update(GameTime& time) override
            {
                Game::Update(time);
                const Rectangle client = getWindowProperty().getClientBoundsProperty();
                setSize(client.Width, client.Height); // the user resized the window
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
                device.Clear(Color::White);
                if (!renderer_)
                    renderer_ = std::make_unique<CnaRenderer>(device);
                renderer_->draw(host_.frame());
                drawnFrame_ = host_.frameNumber();
                Game::Draw(time);
            }
            void UnloadContent() override { renderer_.reset(); }

        private:
            detail::UiHost& host_;
            GraphicsDeviceManager graphics_;
            std::unique_ptr<CnaRenderer> renderer_;
            std::uint64_t drawnFrame_ = 0;
            std::chrono::steady_clock::time_point nextFrame_;
            int quietFrames_ = 0;
            bool started_ = false;
            bool wasActive_ = false;
        };

        class CnaToolkit final : public detail::Toolkit, private CnaPlatform
        {
        public:
            CnaToolkit() : host_(static_cast<CnaPlatform&>(*this)), game_(host_), input_(host_, game_.getWindowProperty()) {}
            Microsoft::Xna::Framework::Graphics::GraphicsDevice* device() override { return &game_.getGraphicsDeviceProperty(); }
            ~CnaToolkit() override
            {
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
                input_.poll(game_.getIsActiveProperty(), 0, 0, 1);
                return open;
            }
            void setFrameRunner(std::function<bool()> runner) override { runner_ = std::move(runner); }

        private:
            void setTitle(const std::string& title) override { game_.getWindowProperty().setTitleProperty(title); }
            void setContentSize(double width, double height) override { game_.setSize(static_cast<int>(std::ceil(width)), static_cast<int>(std::ceil(height))); }
            [[nodiscard]] std::pair<double, double> monitorSize() const override
            {
                const auto mode = Microsoft::Xna::Framework::Graphics::GraphicsAdapter::getDefaultAdapterProperty().getCurrentDisplayModeProperty();
                return {mode.getWidthProperty(), mode.getHeightProperty()};
            }
            void setResizable(bool resizable) override { game_.getWindowProperty().setAllowUserResizingProperty(resizable); }
            bool setFullScreen(bool fullScreen) override
            {
                game_.setFullScreen(fullScreen);
                return true;
            }
            void setIconified(bool iconified) override { iconified ? game_.getWindowProperty().MinimizeEXT() : game_.getWindowProperty().RestoreEXT(); }
            bool runNestedFrame() override { return runner_ && runner_(); }

            detail::UiHost host_;
            WindowGame game_;
            InputPump input_;
            std::function<bool()> runner_;
        };
    }
}

namespace cnaui::detail
{
    std::unique_ptr<Toolkit> createToolkit() { return std::make_unique<cna::CnaToolkit>(); }
}
