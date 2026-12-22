// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/scene/control/skin/LabeledSkin.hpp"

namespace cnaui::scene::control::skin
{
    /// LabeledSkin for a certain class of controls.
    template <typename C>
    class LabeledSkinBase : public LabeledSkin
    {
    public:
        [[nodiscard]] C& getSkinnable() const { return static_cast<C&>(control()); }

    protected:
        explicit LabeledSkinBase(C& control) : LabeledSkin(control) {}
    };
}
