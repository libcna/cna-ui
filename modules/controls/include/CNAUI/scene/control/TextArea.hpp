// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/scene/control/TextInputControl.hpp"

namespace cnaui::scene::control
{
    /// Several lines of text.
    class TextArea : public TextInputControl
    {
    public:
        static constexpr int DEFAULT_PREF_COLUMN_COUNT = 40;
        static constexpr int DEFAULT_PREF_ROW_COUNT = 10;
        explicit TextArea(const std::string& text = {});
        CNAUI_PROPERTY(int, PrefColumnCount, prefColumnCount)
        CNAUI_PROPERTY(int, PrefRowCount, prefRowCount)
        CNAUI_BOOL_PROPERTY(WrapText, wrapText)
        /// How many units of the text are above and to the left of the visible part.
        CNAUI_PROPERTY(double, ScrollTop, scrollTop)
        CNAUI_PROPERTY(double, ScrollLeft, scrollLeft)
        /// The lines between line breaks.
        [[nodiscard]] std::vector<std::string> getParagraphs() const;
        [[nodiscard]] std::string_view getTypeSelector() const override { return "TextArea"; }

    protected:
        [[nodiscard]] SkinPtr createDefaultSkin() override;

    private:
        css::StyleableProperty<int> prefColumnCount_, prefRowCount_;
        css::StyleableProperty<bool> wrapText_;
        css::OwnedProperty<double> scrollTop_{this, "scrollTop", 0.0}, scrollLeft_{this, "scrollLeft", 0.0};
    };
}
