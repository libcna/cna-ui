// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/geometry/Enums.hpp"
#include "CNAUI/scene/control/ButtonBase.hpp"
#include "CNAUI/scene/control/MenuItem.hpp"

namespace cnaui::scene::control
{
    /// A button that opens a menu.
    class MenuButton : public ButtonBase
    {
    public:
        static const event::EventType<event::Event> ON_SHOWING;
        static const event::EventType<event::Event> ON_SHOWN;
        static const event::EventType<event::Event> ON_HIDING;
        static const event::EventType<event::Event> ON_HIDDEN;
        explicit MenuButton(const std::string& text = {}, NodePtr graphic = nullptr);
        template <typename... Items>
            requires(sizeof...(Items) > 0 && (std::is_convertible_v<Items, MenuItemPtr> && ...))
        MenuButton(const std::string& text, NodePtr graphic, Items... items) : MenuButton(text, std::move(graphic))
        {
            items_.addAll(std::vector<MenuItemPtr>{MenuItemPtr(std::move(items))...});
        }
        ~MenuButton() override;
        [[nodiscard]] collections::ObservableList<MenuItemPtr>& getItems() { return items_; }
        [[nodiscard]] const collections::ObservableList<MenuItemPtr>& getItems() const { return items_; }
        CNAUI_READ_ONLY_BOOL_PROPERTY(Showing, showing)
        CNAUI_PROPERTY(geometry::Side, PopupSide, popupSide)
        void show();
        void hide();
        void fire() override;
#define CNAUI_MENU_EVENT(Name, TYPE)                                                                                                                      \
    [[nodiscard]] beans::property::Property<event::EventHandler<event::Event>>& on##Name##Property() { return eventHandlerProperty(TYPE, "on" #Name); } \
    [[nodiscard]] event::EventHandler<event::Event> getOn##Name() const { return getEventHandler(TYPE); }                                                \
    void setOn##Name(event::EventHandler<event::Event> handler) { on##Name##Property().set(std::move(handler)); }
        CNAUI_MENU_EVENT(Showing, ON_SHOWING)
        CNAUI_MENU_EVENT(Shown, ON_SHOWN)
        CNAUI_MENU_EVENT(Hiding, ON_HIDING)
        CNAUI_MENU_EVENT(Hidden, ON_HIDDEN)
#undef CNAUI_MENU_EVENT
        [[nodiscard]] std::string_view getTypeSelector() const override { return "MenuButton"; }

    protected:
        [[nodiscard]] SkinPtr createDefaultSkin() override;

    private:
        void setShowing(bool showing);
        collections::ObservableList<MenuItemPtr> items_;
        css::StoredProperty<bool> showing_;
        css::OwnedProperty<geometry::Side> popupSide_;
        std::shared_ptr<ContextMenu> popup_;
        util::ScopedSubscription popupState_;
    };
    inline constexpr event::EventType<event::Event> MenuButton::ON_SHOWING{event::Event::ANY, "MENU_BUTTON_ON_SHOWING"};
    inline constexpr event::EventType<event::Event> MenuButton::ON_SHOWN{event::Event::ANY, "MENU_BUTTON_ON_SHOWN"};
    inline constexpr event::EventType<event::Event> MenuButton::ON_HIDING{event::Event::ANY, "MENU_BUTTON_ON_HIDING"};
    inline constexpr event::EventType<event::Event> MenuButton::ON_HIDDEN{event::Event::ANY, "MENU_BUTTON_ON_HIDDEN"};

    /// A button with an action of its own, and an arrow that opens a menu.
    class SplitMenuButton : public MenuButton
    {
    public:
        SplitMenuButton();
        template <typename... Items>
            requires(sizeof...(Items) > 0 && (std::is_convertible_v<Items, MenuItemPtr> && ...))
        explicit SplitMenuButton(Items... items) : SplitMenuButton()
        {
            getItems().addAll(std::vector<MenuItemPtr>{MenuItemPtr(std::move(items))...});
        }
        void fire() override;
        [[nodiscard]] std::string_view getTypeSelector() const override { return "SplitMenuButton"; }

    protected:
        [[nodiscard]] SkinPtr createDefaultSkin() override;
    };
}
