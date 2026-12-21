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

    protected:
        [[nodiscard]] SkinPtr createDefaultSkin() override;
    };
}
