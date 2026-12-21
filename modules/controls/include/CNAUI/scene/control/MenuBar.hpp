// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/scene/control/Control.hpp"
#include "CNAUI/scene/control/MenuItem.hpp"

namespace cnaui::scene::control
{
    using MenuPtr = std::shared_ptr<Menu>;

    /// The row of menus at the top of a window.
    class MenuBar : public Control
    {
    public:
        MenuBar();
        template <typename... Menus>
            requires(sizeof...(Menus) > 0 && (std::is_convertible_v<Menus, MenuPtr> && ...))
        explicit MenuBar(Menus... menus) : MenuBar()
        {
            menus_.addAll(std::vector<MenuPtr>{MenuPtr(std::move(menus))...});
        }
        [[nodiscard]] collections::ObservableList<MenuPtr>& getMenus() { return menus_; }
        [[nodiscard]] const collections::ObservableList<MenuPtr>& getMenus() const { return menus_; }
        [[nodiscard]] std::string_view getTypeSelector() const override { return "MenuBar"; }

    protected:
        [[nodiscard]] SkinPtr createDefaultSkin() override;

    private:
        collections::ObservableList<MenuPtr> menus_;
    };
}
