// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/scene/control/Control.hpp"

namespace cnaui::scene::control
{
    /// A line between groups of nodes.
    class Separator : public Control
    {
    public:
        explicit Separator(geometry::Orientation orientation = geometry::Orientation::HORIZONTAL);
        CNAUI_PROPERTY(geometry::Orientation, Orientation, orientation)
        /// Where the line is when the control is larger than necessary.
        CNAUI_PROPERTY(geometry::HPos, Halignment, halignment)
        CNAUI_PROPERTY(geometry::VPos, Valignment, valignment)
        [[nodiscard]] bool blocksMouse() const override { return false; }
        [[nodiscard]] std::string_view getTypeSelector() const override { return "Separator"; }

    protected:
        [[nodiscard]] SkinPtr createDefaultSkin() override;

    private:
        css::StyleableProperty<geometry::Orientation> orientation_;
        css::StyleableProperty<geometry::HPos> halignment_;
        css::StyleableProperty<geometry::VPos> valignment_;
    };
}
