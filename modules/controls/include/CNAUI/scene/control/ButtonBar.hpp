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
        enum class ButtonData { LEFT, RIGHT, HELP, HELP_2, YES, NO, NEXT_FORWARD, BACK_PREVIOUS, FINISH, APPLY, CANCEL_CLOSE, OK_DONE, OTHER, BIG_GAP, SMALL_GAP };

        /// A letter stands for each kind of button (see getTypeCode()), `_` for a small gap and `+`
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

    /// The methods of the Java enum ButtonData.
    [[nodiscard]] char getTypeCode(ButtonBar::ButtonData data);
    [[nodiscard]] bool isCancelButton(ButtonBar::ButtonData data);
    [[nodiscard]] bool isDefaultButton(ButtonBar::ButtonData data);
}
