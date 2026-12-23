// SPDX-License-Identifier: MIT
#pragma once

#include <any>
#include <functional>
#include <optional>

#include "CNAUI/application/ConditionalFeature.hpp"
#include "CNAUI/beans/property/Properties.hpp"
#include "CNAUI/scene/input/KeyCode.hpp"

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
        /// Whether enterNestedEventLoop() may be called now.
        [[nodiscard]] static bool canStartNestedEventLoop();
        [[nodiscard]] static bool isSupported(ConditionalFeature feature);
        /// Whether Caps Lock or Num Lock is on. Always empty: CNA does not tell.
        [[nodiscard]] static std::optional<bool> isKeyLocked(scene::input::KeyCode keyCode);
        /// Has all scenes laid out and painted again even if nothing changed.
        static void requestNextPulse();
        /// Whether a screen reader or another assistive technology is listening. Always false: accessibility ends
        /// inside the program, see Node::queryAccessibleAttribute().
        [[nodiscard]] static bool isAccessibilityActive();
        [[nodiscard]] static beans::property::ReadOnlyBooleanProperty& accessibilityActiveProperty();
    };
}
