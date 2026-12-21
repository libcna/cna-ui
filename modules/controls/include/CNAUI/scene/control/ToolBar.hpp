// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/scene/control/Control.hpp"

namespace cnaui::scene::control
{
    /// A row or column of controls. Those without room are in a popup, opened by a button at the end.
    class ToolBar : public Control
    {
    public:
        ToolBar();
        template <typename... Nodes>
            requires(sizeof...(Nodes) > 0 && (std::is_convertible_v<Nodes, NodePtr> && ...))
        explicit ToolBar(Nodes... nodes) : ToolBar()
        {
            items_.addAll(std::vector<NodePtr>{NodePtr(std::move(nodes))...});
        }
        [[nodiscard]] collections::ObservableList<NodePtr>& getItems() { return items_; }
        [[nodiscard]] const collections::ObservableList<NodePtr>& getItems() const { return items_; }
        CNAUI_PROPERTY(geometry::Orientation, Orientation, orientation)
        [[nodiscard]] std::string_view getTypeSelector() const override { return "ToolBar"; }

    protected:
        [[nodiscard]] SkinPtr createDefaultSkin() override;

    private:
        collections::ObservableList<NodePtr> items_;
        css::StyleableProperty<geometry::Orientation> orientation_;
    };
}
