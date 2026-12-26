// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/geometry/Enums.hpp"
#include "CNAUI/scene/control/SingleSelectionModel.hpp"
#include "CNAUI/scene/control/Tab.hpp"

namespace cnaui::detail
{
    /// How the header of a tab comes and goes (JavaFX: TabPaneSkin.TabAnimation, private to its skin).
    enum class TabAnimation
    {
        NONE,
        GROW
    };
}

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
        /// Whether the user can move the tabs with the mouse.
        enum class TabDragPolicy
        {
            FIXED,
            REORDER
        };
        /// A style class for tabs without a background, as for a pane inside of another one.
        static constexpr const char* STYLE_CLASS_FLOATING = "floating";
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
        /// Adds ITEM_COUNT, the number of tabs.
        [[nodiscard]] std::any queryAccessibleAttribute(AccessibleAttribute attribute, const std::vector<std::any>& parameters = {}) override
        {
            return attribute == AccessibleAttribute::ITEM_COUNT ? std::any(static_cast<int>(tabs_.size())) : Control::queryAccessibleAttribute(attribute, parameters);
        }
        CNAUI_PROPERTY(std::shared_ptr<SingleSelectionModel<TabPtr>>, SelectionModel, selectionModel)
        CNAUI_PROPERTY(geometry::Side, Side, side)
        CNAUI_PROPERTY(TabClosingPolicy, TabClosingPolicy, tabClosingPolicy)
        CNAUI_PROPERTY(TabDragPolicy, TabDragPolicy, tabDragPolicy)
        /// Whether the graphics turn with their tabs at the left and right side. Otherwise they stay upright.
        CNAUI_BOOL_PROPERTY(RotateGraphic, rotateGraphic)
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
        css::OwnedProperty<TabDragPolicy> tabDragPolicy_;
        css::OwnedProperty<bool> rotateGraphic_;
        css::StyleableProperty<double> tabMinWidth_, tabMaxWidth_, tabMinHeight_, tabMaxHeight_;
        friend struct TabPaneStyle;
        /// What JavaFX 21 keeps private in its skin and style sheets set: -fx-open-tab-animation and -fx-close-tab-animation.
        css::StyleableProperty<cnaui::detail::TabAnimation> openTabAnimation_, closeTabAnimation_;
    };
}
