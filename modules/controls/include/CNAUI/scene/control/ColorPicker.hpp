// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/scene/control/ComboBoxBase.hpp"
#include "CNAUI/scene/paint/Color.hpp"

namespace cnaui::scene::control
{
    /// Lets the user choose a colour from a palette or make one.
    class ColorPicker : public ComboBoxBase<paint::Color>
    {
    public:
        /// Style classes for a picker that looks like a button or like a button with an arrow.
        static constexpr const char* STYLE_CLASS_BUTTON = "button";
        static constexpr const char* STYLE_CLASS_SPLIT_BUTTON = "split-button";
        explicit ColorPicker(paint::Color color = paint::Color::WHITE);
        /// The colours the user has made; they are offered below the palette.
        [[nodiscard]] collections::ObservableList<paint::Color>& getCustomColors() { return customColors_; }
        [[nodiscard]] std::string_view getTypeSelector() const override { return "ColorPicker"; }

    protected:
        [[nodiscard]] SkinPtr createDefaultSkin() override;

    private:
        friend struct ColorPickerStyle;
        collections::ObservableList<paint::Color> customColors_;
        /// What JavaFX 21 keeps private in its skin and style sheets set: -fx-color-label-visible and -fx-color-rect-width,
        /// -height, -x and -y.
        css::StyleableProperty<bool> colorLabelVisible_;
        css::StyleableProperty<double> colorRectWidth_, colorRectHeight_, colorRectX_, colorRectY_;
    };
}
