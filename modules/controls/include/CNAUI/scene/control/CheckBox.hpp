// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/scene/control/ButtonBase.hpp"

namespace cnaui::scene::control
{
    /// A box that is checked, unchecked or, if allowed, undefined.
    class CheckBox : public ButtonBase
    {
    public:
        explicit CheckBox(const std::string& text = {});
        CNAUI_BOOL_PROPERTY(Selected, selected)
        CNAUI_BOOL_PROPERTY(Indeterminate, indeterminate)
        /// Whether clicks go through the undefined state as well.
        CNAUI_BOOL_PROPERTY(AllowIndeterminate, allowIndeterminate)
        void fire() override;
        [[nodiscard]] std::string_view getTypeSelector() const override { return "CheckBox"; }

        /// Adds SELECTED and INDETERMINATE.
        [[nodiscard]] std::any queryAccessibleAttribute(AccessibleAttribute attribute, const std::vector<std::any>& parameters = {}) override;

    protected:
        [[nodiscard]] SkinPtr createDefaultSkin() override;

    private:
        css::OwnedProperty<bool> selected_, indeterminate_, allowIndeterminate_;
    };
}
