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

    private:
        friend class ProgressSkin;
        /// What JavaFX 21 keeps private in its skin and style sheets set: -fx-indeterminate-bar-length,
        /// -fx-indeterminate-bar-escape, -fx-indeterminate-bar-flip and -fx-indeterminate-bar-animation-time.
        css::StyleableProperty<double> indeterminateBarLength_;
        css::StyleableProperty<bool> indeterminateBarEscape_, indeterminateBarFlip_;
        css::StyleableProperty<double> indeterminateBarAnimationTime_;
    };
}
