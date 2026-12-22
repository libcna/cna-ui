// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/detail/SkinWithParts.hpp"
#include "CNAUI/scene/control/MenuBar.hpp"

namespace cnaui::scene::control::skin
{
    /// The skin of a MenuBar. Derive from it to change the layout or to add nodes.
    class MenuBarSkin : public cnaui::detail::PublicSkin<MenuBar>
    {
    public:
        explicit MenuBarSkin(MenuBar& control);
        /// The space between the menus; -fx-spacing in CSS. @{
        [[nodiscard]] css::StyleableProperty<double>& spacingProperty() const;
        [[nodiscard]] double getSpacing() const { return spacingProperty().get(); }
        void setSpacing(double value) { spacingProperty().set(value); }
        /// @}
        /// Where the menus are if the bar is wider than they need; -fx-alignment in CSS. @{
        [[nodiscard]] css::StyleableProperty<geometry::Pos>& containerAlignmentProperty() const;
        [[nodiscard]] geometry::Pos getContainerAlignment() const { return containerAlignmentProperty().get(); }
        void setContainerAlignment(geometry::Pos value) { containerAlignmentProperty().set(value); }
        /// @}
    };
}
