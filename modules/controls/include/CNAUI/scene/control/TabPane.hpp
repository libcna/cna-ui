// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/geometry/Enums.hpp"
#include "CNAUI/scene/control/SingleSelectionModel.hpp"
#include "CNAUI/scene/control/Tab.hpp"

namespace cnaui::scene::control
{
    using TabPtr = std::shared_ptr<Tab>;

    /// Pages of which one is shown, chosen by the tabs at one side.
    class TabPane : public Control
    {
    public:
        enum class TabClosingPolicy
        {
            SELECTED_TAB,
            ALL_TABS,
            UNAVAILABLE
        };
        TabPane();
        template <typename... Tabs>
            requires(sizeof...(Tabs) > 0 && (std::is_convertible_v<Tabs, TabPtr> && ...))
        explicit TabPane(Tabs... tabs) : TabPane()
        {
            tabs_.addAll(std::vector<TabPtr>{TabPtr(std::move(tabs))...});
        }
        ~TabPane() override;
        [[nodiscard]] collections::ObservableList<TabPtr>& getTabs() { return tabs_; }
        [[nodiscard]] const collections::ObservableList<TabPtr>& getTabs() const { return tabs_; }
        CNAUI_PROPERTY(std::shared_ptr<SingleSelectionModel<TabPtr>>, SelectionModel, selectionModel)
        CNAUI_PROPERTY(geometry::Side, Side, side)
        CNAUI_PROPERTY(TabClosingPolicy, TabClosingPolicy, tabClosingPolicy)
        CNAUI_PROPERTY(double, TabMinWidth, tabMinWidth)
        CNAUI_PROPERTY(double, TabMaxWidth, tabMaxWidth)
        CNAUI_PROPERTY(double, TabMinHeight, tabMinHeight)
        CNAUI_PROPERTY(double, TabMaxHeight, tabMaxHeight)
        [[nodiscard]] std::string_view getTypeSelector() const override { return "TabPane"; }

    protected:
        [[nodiscard]] SkinPtr createDefaultSkin() override;

    private:
        void selectionChanged();
        collections::ObservableList<TabPtr> tabs_;
        TabPtr shownTab_;
        util::ScopedSubscription selection_;
        css::OwnedProperty<std::shared_ptr<SingleSelectionModel<TabPtr>>> selectionModel_;
        css::OwnedProperty<geometry::Side> side_;
        css::OwnedProperty<TabClosingPolicy> tabClosingPolicy_;
        css::StyleableProperty<double> tabMinWidth_, tabMaxWidth_, tabMinHeight_, tabMaxHeight_;
    };
}
