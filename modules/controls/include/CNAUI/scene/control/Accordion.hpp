// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/scene/control/TitledPane.hpp"

namespace cnaui::scene::control
{
    using TitledPanePtr = std::shared_ptr<TitledPane>;

    /// Titled panes of which at most one is open.
    class Accordion : public Control
    {
    public:
        Accordion();
        template <typename... Panes>
            requires(sizeof...(Panes) > 0 && (std::is_convertible_v<Panes, TitledPanePtr> && ...))
        explicit Accordion(Panes... panes) : Accordion()
        {
            panes_.addAll(std::vector<TitledPanePtr>{TitledPanePtr(std::move(panes))...});
        }
        [[nodiscard]] collections::ObservableList<TitledPanePtr>& getPanes() { return panes_; }
        [[nodiscard]] const collections::ObservableList<TitledPanePtr>& getPanes() const { return panes_; }
        CNAUI_PROPERTY(TitledPanePtr, ExpandedPane, expandedPane)
        [[nodiscard]] std::string_view getTypeSelector() const override { return "Accordion"; }

    protected:
        [[nodiscard]] SkinPtr createDefaultSkin() override;
        /// A pane is expanded when it is made, but in an accordion that is shown only the expanded pane is open.
        void collapseOthers();

    private:
        void paneChanged(const TitledPanePtr& pane);
        collections::ObservableList<TitledPanePtr> panes_;
        std::vector<util::ScopedSubscription> watches_;
        TitledPanePtr open_;
        css::OwnedProperty<TitledPanePtr> expandedPane_;
    };
}
