// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/scene/control/ProgressIndicator.hpp"

namespace cnaui::scene::control
{
    /// A bar that shows progress between 0 and 1.
    class ProgressBar : public ProgressIndicator
    {
    public:
        explicit ProgressBar(double progress = INDETERMINATE_PROGRESS);
        [[nodiscard]] std::string_view getTypeSelector() const override { return "ProgressBar"; }

        /// Adds ORIENTATION, which is horizontal.
        [[nodiscard]] std::any queryAccessibleAttribute(AccessibleAttribute attribute, const std::vector<std::any>& parameters = {}) override;

    protected:
        [[nodiscard]] SkinPtr createDefaultSkin() override;
    };
}
