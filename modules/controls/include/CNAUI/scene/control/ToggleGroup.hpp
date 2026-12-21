// SPDX-License-Identifier: MIT
#pragma once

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
        bool changing_ = false;
    };
}
