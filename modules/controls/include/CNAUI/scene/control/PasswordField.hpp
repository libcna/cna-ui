// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/scene/control/TextField.hpp"

namespace cnaui::scene::control
{
    /// A TextField that shows a dot for every character. Its text cannot be copied by the user.
    class PasswordField : public TextField
    {
    public:
        PasswordField();
        void cut() override {}
        void copy() override {}
        [[nodiscard]] std::string_view getTypeSelector() const override { return "PasswordField"; }

        /// Does not tell its text.
        [[nodiscard]] std::any queryAccessibleAttribute(AccessibleAttribute attribute, const std::vector<std::any>& parameters = {}) override;

    protected:
        [[nodiscard]] bool isMasked() const override { return true; }
    };
}
