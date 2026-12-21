// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/scene/control/ButtonBase.hpp"
#include "CNAUI/scene/control/skin/LabeledSkin.hpp"

namespace cnaui::scene::control::skin
{
    /// Skin of buttons: a label that reacts to the mouse, Space and Enter.
    class ButtonSkin : public LabeledSkin
    {
    public:
        explicit ButtonSkin(ButtonBase& control);

    protected:
        [[nodiscard]] ButtonBase& button() const { return static_cast<ButtonBase&>(control()); }

    private:
        bool keyDown_ = false;
    };

    /// Skin of check boxes and radio buttons: a mark in a box, and the label beside it.
    class MarkedButtonSkin : public ButtonSkin
    {
    public:
        /// @param boxClass style class of the box, whose only child has the style class @p markClass.
        MarkedButtonSkin(ButtonBase& control, const std::string& boxClass, const std::string& markClass);
        [[nodiscard]] double computeMinWidth(double height, double top, double right, double bottom, double left) const override;
        [[nodiscard]] double computeMinHeight(double width, double top, double right, double bottom, double left) const override;
        [[nodiscard]] double computePrefWidth(double height, double top, double right, double bottom, double left) const override;
        [[nodiscard]] double computePrefHeight(double width, double top, double right, double bottom, double left) const override;
        [[nodiscard]] double computeBaselineOffset(double top, double right, double bottom, double left) const override;
        void layoutChildren(double x, double y, double w, double h) override;

    private:
        [[nodiscard]] double boxWidth() const;
        [[nodiscard]] double gap() const;
        std::shared_ptr<layout::Region> box_;
    };
}
