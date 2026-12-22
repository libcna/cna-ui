// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/scene/control/Control.hpp"

namespace cnaui::scene::control
{
    /// Arranges buttons by their meaning in the order that is usual for the operating system.
    class ButtonBar : public Control
    {
    public:
        /// What a button means. Decides about its place.
        class ButtonData
        {
        public:
            enum class Value { LEFT, RIGHT, HELP, HELP_2, YES, NO, NEXT_FORWARD, BACK_PREVIOUS, FINISH, APPLY, CANCEL_CLOSE, OK_DONE, OTHER, BIG_GAP, SMALL_GAP };
            CNAUI_ENUM_CLASS(ButtonData)
            static const ButtonData LEFT, RIGHT, HELP, HELP_2, YES, NO, NEXT_FORWARD, BACK_PREVIOUS, FINISH, APPLY, CANCEL_CLOSE, OK_DONE, OTHER, BIG_GAP, SMALL_GAP;
            /// The letter in the order of a ButtonBar.
            [[nodiscard]] std::string getTypeCode() const { return std::string(1, "LRHEYNXBIACOU+_"[ordinal()]); }
            [[nodiscard]] constexpr bool isCancelButton() const { return value_ == Value::NO || value_ == Value::CANCEL_CLOSE; }
            [[nodiscard]] constexpr bool isDefaultButton() const { return value_ == Value::YES || value_ == Value::NEXT_FORWARD || value_ == Value::FINISH || value_ == Value::OK_DONE; }
        };

        /// A letter stands for each kind of button (see ButtonData.getTypeCode()), `_` for a small gap and `+`
        /// for one that takes the free width.
        static constexpr const char* BUTTON_ORDER_WINDOWS = "L_E+U+FBXI_YNOCAH_R";
        static constexpr const char* BUTTON_ORDER_MAC_OS = "L_HE+U+FBIX_NCYOA_R";
        static constexpr const char* BUTTON_ORDER_LINUX = "L_HE+UNYACBXIO_R";
        /// The buttons stay in the order of the list, at the right.
        static constexpr const char* BUTTON_ORDER_NONE = "";

        ButtonBar() : ButtonBar(defaultOrder()) {}
        explicit ButtonBar(std::string buttonOrder);
        [[nodiscard]] collections::ObservableList<NodePtr>& getButtons() { return buttons_; }
        CNAUI_PROPERTY(std::string, ButtonOrder, buttonOrder)
        CNAUI_PROPERTY(double, ButtonMinWidth, buttonMinWidth)

        static void setButtonData(const NodePtr& button, ButtonData data);
        /// OTHER if none was set.
        [[nodiscard]] static ButtonData getButtonData(const NodePtr& button);
        /// Whether the button gets the same width as the others; true by default.
        static void setButtonUniformSize(const NodePtr& button, bool uniform);
        [[nodiscard]] static bool isButtonUniformSize(const NodePtr& button);
        [[nodiscard]] std::string_view getTypeSelector() const override { return "ButtonBar"; }

    protected:
        [[nodiscard]] SkinPtr createDefaultSkin() override;

    private:
        static const char* defaultOrder();
        collections::ObservableList<NodePtr> buttons_;
        css::OwnedProperty<std::string> buttonOrder_;
        css::OwnedProperty<double> buttonMinWidth_;
    };

    inline constexpr ButtonBar::ButtonData ButtonBar::ButtonData::LEFT{Value::LEFT}, ButtonBar::ButtonData::RIGHT{Value::RIGHT}, ButtonBar::ButtonData::HELP{Value::HELP}, ButtonBar::ButtonData::HELP_2{Value::HELP_2}, ButtonBar::ButtonData::YES{Value::YES}, ButtonBar::ButtonData::NO{Value::NO}, ButtonBar::ButtonData::NEXT_FORWARD{Value::NEXT_FORWARD}, ButtonBar::ButtonData::BACK_PREVIOUS{Value::BACK_PREVIOUS}, ButtonBar::ButtonData::FINISH{Value::FINISH}, ButtonBar::ButtonData::APPLY{Value::APPLY}, ButtonBar::ButtonData::CANCEL_CLOSE{Value::CANCEL_CLOSE}, ButtonBar::ButtonData::OK_DONE{Value::OK_DONE}, ButtonBar::ButtonData::OTHER{Value::OTHER}, ButtonBar::ButtonData::BIG_GAP{Value::BIG_GAP}, ButtonBar::ButtonData::SMALL_GAP{Value::SMALL_GAP};
}
