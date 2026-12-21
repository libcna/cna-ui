// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/scene/control/ButtonBase.hpp"
#include "CNAUI/scene/control/ToggleGroup.hpp"

namespace cnaui::scene::control
{
    /// A button that stays down until it is clicked again.
    class ToggleButton : public ButtonBase, public Toggle
    {
    public:
        explicit ToggleButton(const std::string& text = {}, NodePtr graphic = nullptr);
        ~ToggleButton() override;
        [[nodiscard]] bool isSelected() const override { return selected_.get(); }
        void setSelected(bool selected) override { selected_.set(selected); }
        [[nodiscard]] beans::property::Property<bool>& selectedProperty() override { return selected_; }
        [[nodiscard]] const std::shared_ptr<ToggleGroup>& getToggleGroup() const override { return toggleGroup_.get(); }
        void setToggleGroup(std::shared_ptr<ToggleGroup> group) override { toggleGroup_.set(std::move(group)); }
        [[nodiscard]] beans::property::Property<std::shared_ptr<ToggleGroup>>& toggleGroupProperty() { return toggleGroup_; }
        void fire() override;
        [[nodiscard]] std::string_view getTypeSelector() const override { return "ToggleButton"; }

    protected:
        [[nodiscard]] SkinPtr createDefaultSkin() override;

    private:
        css::OwnedProperty<bool> selected_;
        css::OwnedProperty<std::shared_ptr<ToggleGroup>> toggleGroup_;
        std::shared_ptr<ToggleGroup> joinedGroup_;
    };
}
