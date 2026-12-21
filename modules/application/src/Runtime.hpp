// SPDX-License-Identifier: MIT
#pragma once

#include <functional>

namespace cnaui::application
{
    /// State of the running standalone application, shared by Application and Platform.
    struct Runtime
    {
        std::function<bool()> frame; ///< runs one frame; false when the application is ending
        bool exiting = false;
        bool implicitExit = true;
        static Runtime& instance()
        {
            static Runtime runtime;
            return runtime;
        }
    };
}
