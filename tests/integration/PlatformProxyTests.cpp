// SPDX-License-Identifier: MIT
// The proxy between the hidden game and CNA's platform keeps the events of the application's own windows away
// from the game. CNA clears the batch of events before it fills it, and the game hands in the same vector each
// frame.
#include <gtest/gtest.h>

#include <string>
#include <vector>

#include "PlatformProxy.hpp"

namespace
{
    using namespace CNA::Platform;

    /// A platform that hands out the batches it was given, in the way of CNA's platforms.
    class BatchPlatform final : public IPlatform
    {
    public:
        std::vector<std::vector<PlatformEvent>> batches;

        void PollEvents(std::vector<PlatformEvent>& destination) override
        {
            destination.clear();
            if (batches.empty())
                return;
            destination = batches.front();
            batches.erase(batches.begin());
        }
        [[nodiscard]] const std::string& GetName() const override { return name_; }
        [[nodiscard]] PlatformCapabilities GetCapabilities() const override { return {}; }
        void AcquireSubsystem(PlatformSubsystem) override {}
        void ReleaseSubsystem(PlatformSubsystem) override {}
        [[nodiscard]] bool IsSubsystemInitialized(PlatformSubsystem) const override { return false; }
        [[nodiscard]] std::unique_ptr<IPlatformWindow> CreateWindow(const WindowDescription&) override { return nullptr; }
        [[nodiscard]] std::uint64_t GetPerformanceCounter() const override { return 0; }
        [[nodiscard]] std::uint64_t GetPerformanceFrequency() const override { return 1; }
        [[nodiscard]] std::uint64_t GetTicksMilliseconds() const override { return 0; }
        void Delay(std::uint32_t) override {}
        [[nodiscard]] IPlatformKeyboard* GetKeyboard() override { return nullptr; }
        [[nodiscard]] IPlatformMouse* GetMouse() override { return nullptr; }
        [[nodiscard]] IPlatformGamepad* GetGamepad() override { return nullptr; }
        [[nodiscard]] IPlatformJoystick* GetJoystick() override { return nullptr; }
        [[nodiscard]] IPlatformTextInput* GetTextInput() override { return nullptr; }
        [[nodiscard]] IPlatformSensors* GetSensors() override { return nullptr; }
        [[nodiscard]] IPlatformHaptics* GetHaptics() override { return nullptr; }
        [[nodiscard]] IPlatformInputDevices* GetInputDevices() override { return nullptr; }
        [[nodiscard]] IPlatformClipboard* GetClipboard() override { return nullptr; }
        [[nodiscard]] IPlatformDisplays* GetDisplays() override { return nullptr; }
        [[nodiscard]] IPlatformDialogs* GetDialogs() override { return nullptr; }
        [[nodiscard]] IPlatformFileSystem* GetFileSystem() override { return nullptr; }
        [[nodiscard]] IPlatformSystemInfo* GetSystemInfo() override { return nullptr; }
        [[nodiscard]] IPlatformGlContext* GetGlContext() override { return nullptr; }
        [[nodiscard]] std::unique_ptr<IPlatformSurfacePresenter> CreateSurfacePresenter(IPlatformWindow&) override { return nullptr; }

    protected:
        [[nodiscard]] IPlatformTray* GetTrayService() override { return nullptr; }
        [[nodiscard]] IPlatformCameraProvider* GetCameraService() override { return nullptr; }

    private:
        std::string name_ = "Batches";
    };

    WindowEvent about(WindowId window, WindowEventKind kind) { return WindowEvent{window, kind, 0, 0}; }
    std::string kinds(const std::vector<PlatformEvent>& events)
    {
        std::string text;
        for (const auto& event : events)
            if (const auto* window = std::get_if<WindowEvent>(&event))
                text += std::to_string(window->window) + (window->kind == WindowEventKind::CloseRequested ? "close " : window->kind == WindowEventKind::Resized ? "size " : "other ");
            else
                text += std::holds_alternative<QuitEvent>(event) ? "quit " : "input ";
        return text;
    }
}

TEST(PlatformProxy, KeepsTheEventsOfOwnWindowsInEveryBatch)
{
    constexpr WindowId GAME = 1, OWN = 2;
    auto platform = std::make_unique<BatchPlatform>();
    // A long batch first, then shorter ones: the vector of the game still has the size of the batch before.
    platform->batches = {
        {about(GAME, WindowEventKind::Resized), about(OWN, WindowEventKind::Resized), about(GAME, WindowEventKind::Resized), about(GAME, WindowEventKind::Resized), about(OWN, WindowEventKind::Resized)},
        {about(OWN, WindowEventKind::CloseRequested), about(GAME, WindowEventKind::Resized)},
        {about(OWN, WindowEventKind::Resized)},
        {about(GAME, WindowEventKind::CloseRequested), QuitEvent{}},
        {QuitEvent{}},
    };
    cnaui::cna::PlatformProxy proxy(std::move(platform));
    std::string heard;
    proxy.adoptOwnWindow(OWN, [&](const WindowEvent& event) { heard += event.kind == WindowEventKind::CloseRequested ? "close " : "size "; });

    std::vector<PlatformEvent> events; // one vector for all frames, as in a game
    proxy.PollEvents(events);
    EXPECT_EQ(kinds(events), "1size 1size 1size ");
    EXPECT_EQ(heard, "size size ");
    EXPECT_TRUE(proxy.takeExposure()); // the window of the game got another size
    heard.clear();

    proxy.PollEvents(events);
    EXPECT_EQ(kinds(events), "1size ");
    EXPECT_EQ(heard, "close ");
    EXPECT_TRUE(proxy.takeExposure());
    heard.clear();

    proxy.PollEvents(events);
    EXPECT_EQ(kinds(events), "");
    EXPECT_EQ(heard, "size ");
    EXPECT_FALSE(proxy.takeExposure()); // only a window of the application changed

    proxy.PollEvents(events);
    EXPECT_EQ(kinds(events), "1close quit ");
    EXPECT_FALSE(proxy.isQuitting()); // the quit that comes with the last close request is the window's business
    proxy.PollEvents(events);
    EXPECT_TRUE(proxy.isQuitting());

    // Without own windows everything is passed on.
    proxy.forgetOwnWindow(OWN);
    proxy.PollEvents(events);
    EXPECT_EQ(kinds(events), "");
}
