// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/scene/control/ButtonBase.hpp"

namespace cnaui::scene::control
{
    class Button : public ButtonBase
    {
    public:
        explicit Button(const std::string& text = {}, NodePtr graphic = nullptr);
        ~Button() override;
        /// Fires on Enter when no other node uses the key.
        CNAUI_BOOL_PROPERTY(DefaultButton, defaultButton)
        /// Fires on Escape when no other node uses the key.
        CNAUI_BOOL_PROPERTY(CancelButton, cancelButton)
        void fire() override;
        [[nodiscard]] std::string_view getTypeSelector() const override { return "Button"; }

    protected:
        void sceneChanged(Scene* oldScene) override;

    private:
        void updateAccelerator(Scene* scene, bool add);
        css::OwnedProperty<bool> defaultButton_, cancelButton_;
    };
}
