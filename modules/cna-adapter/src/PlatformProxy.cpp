// SPDX-License-Identifier: MIT
#include "PlatformProxy.hpp"

#include <algorithm>
#include <variant>

namespace cnaui::cna
{
    using namespace CNA::Platform;

    std::unique_ptr<IPlatformWindow> PlatformProxy::CreateWindow(const WindowDescription& description)
    {
        // Only the game asks here; the windows of the application come through createOwnWindow().
        WindowDescription changed = description;
        if (gamePlace_)
        {
            changed.centered = false;
            changed.x = gamePlace_->first;
            changed.y = gamePlace_->second;
        }
        changed.borderless = changed.borderless || !gameDecorated_;
        auto window = platform_->CreateWindow(changed);
        gameWindow_ = window.get();
        return window;
    }

    std::unique_ptr<IPlatformWindow> PlatformProxy::createOwnWindow(const WindowDescription& description, std::function<void(const WindowEvent&)> event)
    {
        auto window = platform_->CreateWindow(description);
        own_[window->GetId()] = std::move(event);
        return window;
    }

    void PlatformProxy::PollEvents(std::vector<PlatformEvent>& destination)
    {
        // The platform clears the batch before it fills it, and a game hands in the same vector every frame: all
        // that is in it afterwards is new.
        platform_->PollEvents(destination);
        bool quit = false, closed = false;
        for (std::size_t at = 0; at < destination.size(); ++at)
        {
            quit = quit || std::holds_alternative<QuitEvent>(destination[at]);
            if (const auto* about = std::get_if<WindowEvent>(&destination[at]))
            {
                closed = closed || about->kind == WindowEventKind::CloseRequested;
                // After these the game shows its window anew only if it draws, and CNA's renderer takes over a
                // new size only now: a picture drawn before is of the old one.
                const bool lost = about->kind == WindowEventKind::Exposed || about->kind == WindowEventKind::Restored || about->kind == WindowEventKind::Resized ||
                                  about->kind == WindowEventKind::PixelSizeChanged || about->kind == WindowEventKind::Maximized || about->kind == WindowEventKind::DisplayScaleChanged ||
                                  about->kind == WindowEventKind::FullscreenEntered || about->kind == WindowEventKind::FullscreenLeft;
                exposed_ = exposed_ || (lost && !own_.contains(about->window));
            }
        }
        // The platform also quits when the last window is asked to close; that is the window's business.
        quitting_ = quitting_ || (quit && !closed);
        if (own_.empty())
            return;
        // Keys, text and the mouse stay: CNA's input state is one for all windows, and the adapter sends it
        // to the window that has the focus or the pointer.
        std::vector<WindowEvent> mine;
        const auto keep = std::remove_if(destination.begin(), destination.end(), [&](const PlatformEvent& event) {
            const auto* about = std::get_if<WindowEvent>(&event);
            if (about == nullptr || !own_.contains(about->window))
                return false;
            mine.push_back(*about);
            return true;
        });
        destination.erase(keep, destination.end());
        for (const auto& event : mine)
            if (const auto found = own_.find(event.window); found != own_.end() && found->second)
            {
                const auto tell = found->second; // the window may go while it hears of the event
                tell(event);
            }
    }
}
