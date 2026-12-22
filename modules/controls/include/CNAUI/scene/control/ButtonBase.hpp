// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/event/ActionEvent.hpp"
#include "CNAUI/scene/control/Labeled.hpp"

namespace cnaui::scene::control
{
    /// Base class of everything that is clicked to do something.
    class ButtonBase : public Labeled
    {
    public:
        /// Whether releasing the mouse or the space bar now would fire the button.
        CNAUI_READ_ONLY_BOOL_PROPERTY(Armed, armed)
        virtual void arm();
        virtual void disarm();
        /// Does what a click does.
        virtual void fire() = 0;
        CNAUI_ON_EVENT(Action, event::ActionEvent, ACTION)
        [[nodiscard]] std::string_view getTypeSelector() const override { return "ButtonBase"; }

        /// FIRE fires the button unless it is disabled.
        void executeAccessibleAction(AccessibleAction action, const std::vector<std::any>& parameters = {}) override;

    protected:
        explicit ButtonBase(const std::string& text = {}, NodePtr graphic = nullptr);
        [[nodiscard]] SkinPtr createDefaultSkin() override;
        void mnemonicFired() override { fire(); }

    private:
        class ReadOnlyFlag final : public css::OwnedProperty<bool>
        {
        public:
            using OwnedProperty::OwnedProperty;
            void store(bool value) { storeValue(value); }
        };
        ReadOnlyFlag armed_;
    };
}
