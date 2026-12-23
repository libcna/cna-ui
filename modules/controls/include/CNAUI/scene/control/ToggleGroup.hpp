// SPDX-License-Identifier: MIT
#pragma once

#include <any>
#include <map>
#include <memory>

#include <string>
#include <vector>

#include "CNAUI/collections/ObservableList.hpp"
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

    /// Lets at most one of its toggles be selected. Toggles join with setToggleGroup() or through getToggles(); for
    /// the latter the group must be held by a std::shared_ptr, which the toggles keep.
    class ToggleGroup : public std::enable_shared_from_this<ToggleGroup>
    {
    public:
        ToggleGroup() : toggles_(*this), selectedToggle_(this, "selectedToggle", nullptr) {}
        ToggleGroup(const ToggleGroup&) = delete;
        ToggleGroup& operator=(const ToggleGroup&) = delete;
        /// The toggles of the group. A toggle added here gets this group (leaving another one), a toggle removed
        /// here gets none and is no longer selected, as in JavaFX.
        [[nodiscard]] collections::ObservableList<Toggle*>& getToggles() { return toggles_; }
        [[nodiscard]] const collections::ObservableList<Toggle*>& getToggles() const { return toggles_; }
        CNAUI_READ_ONLY_PROPERTY(Toggle*, SelectedToggle, selectedToggle)
        CNAUI_PROPERTY(std::any, UserData, userData)
        /// Data of the application or of extensions.
        [[nodiscard]] std::map<std::string, std::any>& getProperties() { return properties_; }
        [[nodiscard]] bool hasProperties() const { return !properties_.empty(); }
        /// nullptr: select none.
        void selectToggle(Toggle* toggle);

        /// @internal Called by the toggles: after the toggle got this group, before it leaves it (with another group,
        /// none, or because it is destroyed), when its selection changed.
        void add(Toggle& toggle);
        void remove(Toggle& toggle);
        void selectionChanged(Toggle& toggle);

    private:
        class ToggleList final : public collections::ObservableList<Toggle*>
        {
        public:
            explicit ToggleList(ToggleGroup& owner) : owner_(owner) {}

        protected:
            void onProposedChange(const std::vector<Toggle*>& items, int from, int to) override;
            void onChanged(Change& change) override;

        private:
            ToggleGroup& owner_;
        };
        class Selected final : public css::OwnedProperty<Toggle*>
        {
        public:
            using OwnedProperty::OwnedProperty;
            void store(Toggle* value) { storeValue(value); }
        };
        ToggleList toggles_;
        Selected selectedToggle_;
        css::OwnedProperty<std::any> userData_{this, "userData", std::any()};
        std::map<std::string, std::any> properties_;
        Toggle* leaving_ = nullptr; ///< the toggle that leaves by itself: the group leaves it alone
        bool changing_ = false;
    };
}
