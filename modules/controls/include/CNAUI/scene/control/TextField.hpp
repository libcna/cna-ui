// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/event/ActionEvent.hpp"
#include "CNAUI/scene/control/TextInputControl.hpp"

namespace cnaui::scene::control
{
    /// One line of text. Enter fires an ActionEvent.
    class TextField : public TextInputControl
    {
    public:
        static constexpr int DEFAULT_PREF_COLUMN_COUNT = 12;
        [[nodiscard]] const std::string& getCharacters() const { return getText(); }
        explicit TextField(const std::string& text = {});
        CNAUI_PROPERTY(int, PrefColumnCount, prefColumnCount)
        CNAUI_PROPERTY(geometry::Pos, Alignment, alignment)
        CNAUI_ON_EVENT(Action, event::ActionEvent, ACTION)
        [[nodiscard]] std::string_view getTypeSelector() const override { return "TextField"; }

    protected:
        [[nodiscard]] SkinPtr createDefaultSkin() override;

    private:
        css::StyleableProperty<int> prefColumnCount_;
        css::StyleableProperty<geometry::Pos> alignment_;
    };
}
