// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/scene/control/ButtonBar.hpp"

namespace cnaui::scene::control
{
    /// A button of a dialog. Like in Java, two button types are equal only if one is a copy of the other.
    class ButtonType
    {
        struct Data
        {
            std::string text;
            ButtonBar::ButtonData data;
        };

    public:
        explicit ButtonType(std::string text, ButtonBar::ButtonData data = ButtonBar::ButtonData::OTHER);
        static const ButtonType APPLY;
        static const ButtonType OK;
        static const ButtonType CANCEL;
        static const ButtonType CLOSE;
        static const ButtonType YES;
        static const ButtonType NO;
        static const ButtonType FINISH;
        static const ButtonType NEXT;
        static const ButtonType PREVIOUS;
        [[nodiscard]] const std::string& getText() const { return data_->text; }
        [[nodiscard]] ButtonBar::ButtonData getButtonData() const { return data_->data; }
        friend bool operator==(const ButtonType&, const ButtonType&) = default;

    private:
        std::shared_ptr<const Data> data_;
    };
}
