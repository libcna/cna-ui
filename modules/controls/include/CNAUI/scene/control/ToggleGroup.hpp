// SPDX-License-Identifier: MIT
#pragma once

#include <any>
#include <map>
#include <memory>

#include "CNAUI/scene/Node.hpp"

namespace cnaui::scene::control
{
    class ToggleGroup;

    /// Something that is selected or not, alone or as one of a group.
    class Toggle
    {
    public:
        virtual ~Toggle() = default;
        [[nodiscard]] virtual bool isSelected() const = 0;
        virtual void setSelected(bool selected) = 0;
        [[nodiscard]] virtual beans::property::Property<bool>& selectedProperty() = 0;
        [[nodiscard]] virtual const std::shared_ptr<ToggleGroup>& getToggleGroup() const = 0;
        virtual void setToggleGroup(std::shared_ptr<ToggleGroup> group) = 0;
        [[nodiscard]] virtual beans::property::Property<std::shared_ptr<ToggleGroup>>& toggleGroupProperty() = 0;
        /// What the toggle stands for, for example: `group->getSelectedToggle()->getUserData()`.
        [[nodiscard]] virtual const std::any& getUserData() const = 0;
        virtual void setUserData(std::any data) = 0;
        [[nodiscard]] virtual std::map<std::string, std::any>& getProperties() = 0;
    };

    /// Lets at most one of its toggles be selected. Toggles join with setToggleGroup().
    class ToggleGroup
    {
    public:
        ToggleGroup() : selectedToggle_(this, "selectedToggle", nullptr) {}
        ToggleGroup(const ToggleGroup&) = delete;
        ToggleGroup& operator=(const ToggleGroup&) = delete;
        [[nodiscard]] const collections::ObservableList<Toggle*>& getToggles() const { return toggles_; }
        CNAUI_READ_ONLY_PROPERTY(Toggle*, SelectedToggle, selectedToggle)
        CNAUI_PROPERTY(std::any, UserData, userData)
        /// Data of the application or of extensions.
        [[nodiscard]] std::map<std::string, std::any>& getProperties() { return properties_; }
        [[nodiscard]] bool hasProperties() const { return !properties_.empty(); }
        /// nullptr: select none.
        void selectToggle(Toggle* toggle);

        /// @internal Called by the toggles.
        void add(Toggle& toggle);
        void remove(Toggle& toggle);
        void selectionChanged(Toggle& toggle);

    private:
        class Selected final : public css::OwnedProperty<Toggle*>
        {
        public:
            using OwnedProperty::OwnedProperty;
            void store(Toggle* value) { storeValue(value); }
        };
        collections::ObservableList<Toggle*> toggles_;
        Selected selectedToggle_;
        css::OwnedProperty<std::any> userData_{this, "userData", std::any()};
        std::map<std::string, std::any> properties_;
        bool changing_ = false;
    };
}
