// SPDX-License-Identifier: MIT
#pragma once

#include <any>
#include <functional>

namespace cnaui::application
{
    /// Services of the running application.
    class Platform
    {
    public:
        Platform() = delete;
        /// Runs @p action on the UI thread, soon and in order. Callable from any thread.
        static void runLater(std::function<void()> action);
        [[nodiscard]] static bool isFxApplicationThread();
        /// Ends the application after the current action; stop() still runs.
        static void exit();
        /// Whether the application ends when its last window is closed; true by default.
        static void setImplicitExit(bool implicitExit);
        [[nodiscard]] static bool isImplicitExit();
        /// Processes events until exitNestedEventLoop() is called with the same key; returns its
        /// value. Only for standalone applications.
        static std::any enterNestedEventLoop(const void* key);
        static void exitNestedEventLoop(const void* key, std::any value = {});
        [[nodiscard]] static bool isNestedLoopRunning();
    };
}
