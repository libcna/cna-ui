// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/scene/control/Labeled.hpp"

namespace cnaui::scene::control
{
    /// A pane with a title that opens and closes it.
    class TitledPane : public Labeled
    {
    public:
        explicit TitledPane(const std::string& title = {}, NodePtr content = nullptr);
        CNAUI_PROPERTY(NodePtr, Content, content)
        CNAUI_BOOL_PROPERTY(Expanded, expanded)
        CNAUI_BOOL_PROPERTY(Animated, animated)
        CNAUI_BOOL_PROPERTY(Collapsible, collapsible)
        [[nodiscard]] std::optional<geometry::Orientation> getContentBias() const override;
        [[nodiscard]] std::string_view getTypeSelector() const override { return "TitledPane"; }

        /// Adds EXPANDED; EXPAND and COLLAPSE.
        [[nodiscard]] std::any queryAccessibleAttribute(AccessibleAttribute attribute, const std::vector<std::any>& parameters = {}) override;
        void executeAccessibleAction(AccessibleAction action, const std::vector<std::any>& parameters = {}) override;

    protected:
        [[nodiscard]] SkinPtr createDefaultSkin() override;

    private:
        css::OwnedProperty<NodePtr> content_;
        css::OwnedProperty<bool> expanded_;
        css::StyleableProperty<bool> animated_, collapsible_;
    };
}
