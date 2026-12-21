// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/scene/control/ButtonBase.hpp"

namespace cnaui::scene::control
{
    /// A button that looks like a link and remembers that it was clicked.
    class Hyperlink : public ButtonBase
    {
    public:
        explicit Hyperlink(const std::string& text = {}, NodePtr graphic = nullptr);
        CNAUI_BOOL_PROPERTY(Visited, visited)
        void fire() override;
        [[nodiscard]] std::string_view getTypeSelector() const override { return "Hyperlink"; }

    private:
        css::OwnedProperty<bool> visited_;
    };
}
