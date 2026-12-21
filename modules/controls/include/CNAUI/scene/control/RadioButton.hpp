// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/scene/control/ToggleButton.hpp"

namespace cnaui::scene::control
{
    /// One of several choices. A click never deselects a member of a group.
    class RadioButton : public ToggleButton
    {
    public:
        explicit RadioButton(const std::string& text = {});
        void fire() override;
        [[nodiscard]] std::string_view getTypeSelector() const override { return "RadioButton"; }

    protected:
        [[nodiscard]] SkinPtr createDefaultSkin() override;
    };
}
