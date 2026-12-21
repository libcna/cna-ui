// SPDX-License-Identifier: MIT
#include "CNAUI/application/Platform.hpp"

#include <map>
#include <optional>
#include <stdexcept>

#include "CNAUI/detail/UiThread.hpp"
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
}
