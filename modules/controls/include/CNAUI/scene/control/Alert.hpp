// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/scene/control/Dialog.hpp"

namespace cnaui::scene::control
{
    /// A message or a question.
    class Alert : public Dialog<ButtonType>
    {
    public:
        enum class AlertType { NONE, INFORMATION, WARNING, CONFIRMATION, ERROR };
        explicit Alert(AlertType type, const std::string& contentText = {}, std::vector<ButtonType> buttons = {});
        CNAUI_PROPERTY(AlertType, AlertType, alertType)
        [[nodiscard]] collections::ObservableList<ButtonType>& getButtonTypes() { return getDialogPane()->getButtonTypes(); }

    private:
        void typeChanged();
        css::OwnedProperty<AlertType> alertType_;
        bool ownButtons_ = false;
        std::string shownTitle_, shownHeader_;
        std::vector<ButtonType> shownButtons_;
    };
}
