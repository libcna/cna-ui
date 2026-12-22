// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/geometry/Enums.hpp"
#include "CNAUI/scene/control/MenuItem.hpp"
#include "CNAUI/scene/control/PopupControl.hpp"

namespace cnaui::scene::control
{
    namespace skin
    {
        class ContextMenuSkin;
    }

    /// A popup with menu items. Set it with Control::setContextMenu() or show it yourself.
    class ContextMenu : public PopupControl
    {
    public:
        ContextMenu();
        template <typename... Items>
            requires(sizeof...(Items) > 0 && (std::is_convertible_v<Items, MenuItemPtr> && ...))
        explicit ContextMenu(Items... items) : ContextMenu()
        {
            items_.addAll(std::vector<MenuItemPtr>{MenuItemPtr(std::move(items))...});
        }
        ~ContextMenu() override;
        [[nodiscard]] collections::ObservableList<MenuItemPtr>& getItems() { return items_; }
        [[nodiscard]] const collections::ObservableList<MenuItemPtr>& getItems() const { return items_; }
        /// Shows the menu beside a node.
        void show(Node& anchor, geometry::Side side, double dx, double dy);
        void show(Node& anchor, double screenX, double screenY);
        void hide() override;
        CNAUI_ON_EVENT(Action, event::ActionEvent, ACTION)

        /// @internal Items of another menu shown in this popup, and what the arrow keys at its
        /// left and right end do.
        void showItemsOf(collections::ObservableList<MenuItemPtr>& items);
        void setSideways(std::function<void(int)> action);
        void selectFirst();

    public:
        /// @internal Puts the keyboard at an item of the open menu.
        void selectItemAt(int index);

    protected:
        /// Called after an item was chosen, to close the menus around this one.
        std::function<void()> onChosen;

    protected:
        [[nodiscard]] SkinPtr createDefaultSkin() override;

    private:
        friend class skin::ContextMenuSkin;
        class Box;
        explicit ContextMenu(const std::shared_ptr<Box>& box);
        std::shared_ptr<Box> box_;
        collections::ObservableList<MenuItemPtr> items_;
    };
}
