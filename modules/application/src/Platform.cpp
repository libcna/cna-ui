// SPDX-License-Identifier: MIT
#include "CNAUI/application/Platform.hpp"

#include <map>
#include <optional>
#include <stdexcept>

#include "CNAUI/detail/UiThread.hpp"
#include "CNAUI/stage/Window.hpp"
#include "Runtime.hpp"

namespace cnaui::application
{
    namespace
    {
        std::map<const void*, std::optional<std::any>>& nestedLoops()
        {
            static std::map<const void*, std::optional<std::any>> loops;
            return loops;
        }
    }

    void Platform::runLater(std::function<void()> action) { detail::UiThread::instance().post(std::move(action)); }
    bool Platform::isFxApplicationThread() { return detail::UiThread::instance().isCurrent(); }
    void Platform::exit()
    {
        if (isFxApplicationThread())
            Runtime::instance().exiting = true;
        else
            runLater([] { Runtime::instance().exiting = true; });
    }
    void Platform::setImplicitExit(bool implicitExit) { Runtime::instance().implicitExit = implicitExit; }
    bool Platform::isImplicitExit() { return Runtime::instance().implicitExit; }

    std::any Platform::enterNestedEventLoop(const void* key)
    {
        auto& loops = nestedLoops();
        if (!isFxApplicationThread() || !Runtime::instance().frame)
            throw std::logic_error("Platform.enterNestedEventLoop: needs the UI thread of a standalone application");
        if (loops.contains(key))
            throw std::invalid_argument("Platform.enterNestedEventLoop: key is already in use");
        loops[key] = std::nullopt;
        while (!loops[key] && Runtime::instance().frame())
            ;
        std::any value = loops[key].value_or(std::any());
        loops.erase(key);
        return value;
    }
    void Platform::exitNestedEventLoop(const void* key, std::any value)
    {
        const auto it = nestedLoops().find(key);
        if (it == nestedLoops().end())
            throw std::invalid_argument("Platform.exitNestedEventLoop: no loop has this key");
        it->second = std::move(value);
    }
    bool Platform::isNestedLoopRunning() { return !nestedLoops().empty(); }
    bool Platform::canStartNestedEventLoop() { return isFxApplicationThread() && Runtime::instance().frame != nullptr; }

    bool Platform::isSupported(ConditionalFeature feature)
    {
        switch (feature)
        {
        case ConditionalFeature::GRAPHICS:
        case ConditionalFeature::CONTROLS:
        case ConditionalFeature::FXML:
        case ConditionalFeature::EFFECT:
        case ConditionalFeature::SHAPE_CLIP:
        case ConditionalFeature::INPUT_METHOD:
        case ConditionalFeature::INPUT_POINTER:
        case ConditionalFeature::SCENE3D: // drawn by CNA's graphics device and on the processor (decision 18)
        case ConditionalFeature::MEDIA: return true; // javafx.scene.media is there: sound played by CNA, no video (decision 12)
        default: return false;
        }
    }
    std::optional<bool> Platform::isKeyLocked(scene::input::KeyCode keyCode)
    {
        using scene::input::KeyCode;
        if (keyCode != KeyCode::CAPS && keyCode != KeyCode::NUM_LOCK)
            throw std::invalid_argument("Platform.isKeyLocked: only for CAPS and NUM_LOCK");
        return std::nullopt;
    }
    bool Platform::isAccessibilityActive() { return accessibilityActiveProperty().get(); }
    beans::property::ReadOnlyBooleanProperty& Platform::accessibilityActiveProperty()
    {
        static beans::property::BooleanProperty active(nullptr, "accessibilityActive", false);
        return active;
    }

    void Platform::requestNextPulse()
    {
        for (stage::Window* window : stage::Window::getWindows())
            if (const auto scene = window->getScene())
                scene->requestFrame();
    }
}
