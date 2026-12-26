// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/scene/control/Control.hpp"

namespace cnaui::scene::control
{
    /// A ring that shows progress between 0 and 1, or activity while the progress is not known.
    class ProgressIndicator : public Control
    {
    public:
        static constexpr double INDETERMINATE_PROGRESS = -1;
        explicit ProgressIndicator(double progress = INDETERMINATE_PROGRESS);
        CNAUI_PROPERTY(double, Progress, progress)
        /// True while the progress is negative.
        CNAUI_READ_ONLY_BOOL_PROPERTY(Indeterminate, indeterminate)
        [[nodiscard]] std::string_view getTypeSelector() const override { return "ProgressIndicator"; }

        /// Adds VALUE, MIN_VALUE (0), MAX_VALUE (1) and INDETERMINATE.
        [[nodiscard]] std::any queryAccessibleAttribute(AccessibleAttribute attribute, const std::vector<std::any>& parameters = {}) override;

    protected:
        [[nodiscard]] SkinPtr createDefaultSkin() override;

    private:
        friend class ProgressSkin;
        css::OwnedProperty<double> progress_;
        css::StoredProperty<bool> indeterminate_;
        css::StyleableProperty<paint::Paint> progressColor_;
        /// What JavaFX 21 keeps private in its skin and style sheets set: -fx-indeterminate-segment-count and -fx-spin-enabled.
        css::StyleableProperty<int> indeterminateSegmentCount_;
        css::StyleableProperty<bool> spinEnabled_;
    };
}
