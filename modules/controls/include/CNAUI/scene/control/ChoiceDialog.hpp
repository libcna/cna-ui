// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/scene/control/ComboBox.hpp"
#include "CNAUI/scene/control/Dialog.hpp"

namespace cnaui::scene::control
{
    /// @internal Label and input next to each other, for the content of a dialog.
    void showDialogInput(DialogPane& pane, const NodePtr& input);

    /// Asks for one of several items.
    template <typename T>
    class ChoiceDialog : public Dialog<T>
    {
    public:
        ChoiceDialog() : ChoiceDialog(T(), {}) {}
        template <typename... Choices>
            requires(sizeof...(Choices) > 0 && (std::is_convertible_v<Choices, T> && ...))
        explicit ChoiceDialog(T defaultChoice, Choices... choices) : ChoiceDialog(std::move(defaultChoice), std::vector<T>{T(std::move(choices))...})
        {
        }
        ChoiceDialog(T defaultChoice, std::vector<T> choices) : box_(std::make_shared<ComboBox<T>>()), defaultChoice_(std::move(defaultChoice))
        {
            box_->getItems().setAll(std::move(choices));
            box_->setMinWidth(150);
            box_->setMaxWidth(1e9);
            box_->setValue(defaultChoice_);
            this->setTitle("Confirmation");
            this->setHeaderText("Confirmation");
            this->getDialogPane()->getStyleClass().add("choice-dialog");
            this->getDialogPane()->getButtonTypes().addAll(ButtonType::OK, ButtonType::CANCEL);
            showDialogInput(*this->getDialogPane(), box_);
            this->setResultConverter([this](const std::optional<ButtonType>& button) {
                return button && button->getButtonData() == ButtonBar::ButtonData::OK_DONE ? std::optional<T>(getSelectedItem()) : std::nullopt;
            });
        }
        [[nodiscard]] collections::ObservableList<T>& getItems() { return box_->getItems(); }
        [[nodiscard]] const T& getDefaultChoice() const { return defaultChoice_; }
        [[nodiscard]] beans::property::Property<T>& selectedItemProperty() { return box_->valueProperty(); }
        [[nodiscard]] const T& getSelectedItem() const { return box_->getValue(); }
        void setSelectedItem(T item) { box_->setValue(std::move(item)); }

    private:
        std::shared_ptr<ComboBox<T>> box_;
        T defaultChoice_;
    };
}
