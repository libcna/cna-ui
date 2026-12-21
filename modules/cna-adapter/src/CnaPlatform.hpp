// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/detail/UiHost.hpp"

namespace cnaui::cna
{
    /// The services of the mouse pointer and of text input, which a game and a standalone window
    /// have in common.
    class CnaPlatform : public detail::HostPlatform
    {
    public:
        ~CnaPlatform() override;
        void setCursor(scene::Cursor cursor) override;
        void setTextInput(const std::optional<geometry::Bounds>& area) override;

    protected:
        /// Place of the user interface in the back buffer.
        double x_ = 0, y_ = 0, scale_ = 1;

    private:
        bool startedTextInput_ = false;
        bool changedCursor_ = false;
    };
}
