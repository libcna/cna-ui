// SPDX-License-Identifier: MIT
#pragma once

#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <utility>
#include <set>
#include <vector>

#include "CNA/Platform/IPlatform.hpp"

namespace cnaui::cna
{
    /// Stands between the hidden game of a standalone application and CNA's platform.
    ///
    /// A game has one window and takes the events of every window for its own: a close button on any of
    /// them ends it. Through this class the application can have further native windows, whose events
    /// the game does not get to see, and can say where and how the window of the game is created. All
    /// else is passed on unchanged.
    class PlatformProxy final : public CNA::Platform::IPlatform
    {
    public:
        using Window = CNA::Platform::IPlatformWindow;
        using WindowId = CNA::Platform::WindowId;
        explicit PlatformProxy(std::unique_ptr<IPlatform> platform) : platform_(std::move(platform)) {}

        /// The window of the game; nullptr before the game has made it.
        [[nodiscard]] Window* gameWindow() const { return gameWindow_; }
        /// Where the window of the game is to appear; without a place the platform chooses.
        void placeGameWindow(int x, int y) { gamePlace_ = {x, y}; }
        /// Whether the window of the game is to be created with the frame of the window system.
        void decorateGameWindow(bool decorated) { gameDecorated_ = decorated; }
        /// A window of the application. The game does not hear of its events; @p event gets those about the
        /// window itself.
        [[nodiscard]] std::unique_ptr<Window> createOwnWindow(const CNA::Platform::WindowDescription& description, std::function<void(const CNA::Platform::WindowEvent&)> event);
        /// The same for a window that already exists.
        void adoptOwnWindow(WindowId id, std::function<void(const CNA::Platform::WindowEvent&)> event) { own_[id] = std::move(event); }
        void forgetOwnWindow(WindowId id) { own_.erase(id); }
        /// Whether the picture of the window of the game was lost since the last call, as after another window
        /// has been taken away from above it or after it got another size.
        [[nodiscard]] bool takeExposure() { return std::exchange(exposed_, false); }
        /// Whether the application was told to end from outside, as by a signal, and not by a close button.
        [[nodiscard]] bool isQuitting() const { return quitting_; }

        [[nodiscard]] const std::string& GetName() const override { return platform_->GetName(); }
        [[nodiscard]] CNA::Platform::PlatformCapabilities GetCapabilities() const override { return platform_->GetCapabilities(); }
        [[nodiscard]] bool Supports(CNA::Platform::PlatformCapability capability) const override { return platform_->Supports(capability); }
        void AcquireSubsystem(CNA::Platform::PlatformSubsystem subsystem) override { platform_->AcquireSubsystem(subsystem); }
        void ReleaseSubsystem(CNA::Platform::PlatformSubsystem subsystem) override { platform_->ReleaseSubsystem(subsystem); }
        [[nodiscard]] bool IsSubsystemInitialized(CNA::Platform::PlatformSubsystem subsystem) const override { return platform_->IsSubsystemInitialized(subsystem); }
        [[nodiscard]] std::unique_ptr<Window> CreateWindow(const CNA::Platform::WindowDescription& description) override;
        [[nodiscard]] std::unique_ptr<Window> AdoptWindow(WindowId windowId) override { return platform_->AdoptWindow(windowId); }
        [[nodiscard]] std::unique_ptr<Window> AdoptWindowHandle(std::uintptr_t handle) override { return platform_->AdoptWindowHandle(handle); }
        [[nodiscard]] std::unique_ptr<Window> AdoptNativeWindowHandle(std::uintptr_t handle) override { return platform_->AdoptNativeWindowHandle(handle); }
        void PollEvents(std::vector<CNA::Platform::PlatformEvent>& destination) override;
        [[nodiscard]] std::uint64_t GetPerformanceCounter() const override { return platform_->GetPerformanceCounter(); }
        [[nodiscard]] std::uint64_t GetPerformanceFrequency() const override { return platform_->GetPerformanceFrequency(); }
        [[nodiscard]] std::uint64_t GetTicksMilliseconds() const override { return platform_->GetTicksMilliseconds(); }
        void Delay(std::uint32_t milliseconds) override { platform_->Delay(milliseconds); }
        [[nodiscard]] CNA::Platform::IPlatformKeyboard* GetKeyboard() override { return platform_->GetKeyboard(); }
        [[nodiscard]] CNA::Platform::IPlatformMouse* GetMouse() override { return platform_->GetMouse(); }
        [[nodiscard]] CNA::Platform::IPlatformGamepad* GetGamepad() override { return platform_->GetGamepad(); }
        [[nodiscard]] CNA::Platform::IPlatformJoystick* GetJoystick() override { return platform_->GetJoystick(); }
        [[nodiscard]] CNA::Platform::IPlatformTextInput* GetTextInput() override { return platform_->GetTextInput(); }
        [[nodiscard]] CNA::Platform::IPlatformSensors* GetSensors() override { return platform_->GetSensors(); }
        [[nodiscard]] CNA::Platform::IPlatformHaptics* GetHaptics() override { return platform_->GetHaptics(); }
        [[nodiscard]] CNA::Platform::IPlatformInputDevices* GetInputDevices() override { return platform_->GetInputDevices(); }
        [[nodiscard]] CNA::Platform::IPlatformClipboard* GetClipboard() override { return platform_->GetClipboard(); }
        [[nodiscard]] CNA::Platform::IPlatformClipboard* GetPrimarySelection() override { return platform_->GetPrimarySelection(); }
        [[nodiscard]] CNA::Platform::IPlatformDisplays* GetDisplays() override { return platform_->GetDisplays(); }
        [[nodiscard]] CNA::Platform::IPlatformDialogs* GetDialogs() override { return platform_->GetDialogs(); }
        [[nodiscard]] CNA::Platform::IPlatformFileSystem* GetFileSystem() override { return platform_->GetFileSystem(); }
        [[nodiscard]] CNA::Platform::IPlatformSystemInfo* GetSystemInfo() override { return platform_->GetSystemInfo(); }
        [[nodiscard]] CNA::Platform::IPlatformGlContext* GetGlContext() override { return platform_->GetGlContext(); }
        [[nodiscard]] std::unique_ptr<CNA::Platform::IPlatformSurfacePresenter> CreateSurfacePresenter(Window& window) override { return platform_->CreateSurfacePresenter(window); }

    protected:
        // A user interface has no use for these, and asking the platform would link them into every application.
        [[nodiscard]] CNA::Platform::IPlatformTray* GetTrayService() override { return nullptr; }
        [[nodiscard]] CNA::Platform::IPlatformCameraProvider* GetCameraService() override { return nullptr; }

    private:
        std::unique_ptr<IPlatform> platform_;
        Window* gameWindow_ = nullptr;
        std::optional<std::pair<int, int>> gamePlace_;
        bool gameDecorated_ = true;
        bool exposed_ = false, quitting_ = false;
        std::map<WindowId, std::function<void(const CNA::Platform::WindowEvent&)>> own_;
    };
}
