// SPDX-License-Identifier: MIT
#pragma once

#include <functional>
#include <memory>

#include "CNAUI/detail/UiHost.hpp"

namespace cnaui::detail
{
    /// Runs the native window of a standalone application.
    class Toolkit
    {
    public:
        virtual ~Toolkit() = default;
        [[nodiscard]] virtual UiHost& host() = 0;
        /// Shows the current picture, waits for the next frame and passes new input to host().
        /// False when the user wants to close the window.
        virtual bool frame() = 0;
        /// Whether stages other than the primary one have native windows that are open.
        [[nodiscard]] virtual bool hasWindows() const { return false; }
        /// Whether the application was told to end from outside, as by a signal. No window is asked then.
        [[nodiscard]] virtual bool isQuitting() const { return false; }
        /// Connects one whole frame of the application, for nested loops.
        virtual void setFrameRunner(std::function<bool()> runner) = 0;
    };

    /// Implemented by the module that knows the platform; cnaui::cna in this repository.
    [[nodiscard]] std::unique_ptr<Toolkit> createToolkit();
}
