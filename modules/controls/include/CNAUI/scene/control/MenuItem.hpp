// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/event/ActionEvent.hpp"
#include "CNAUI/scene/control/ToggleGroup.hpp"
#include "CNAUI/scene/input/KeyCombination.hpp"

namespace cnaui::scene::control
{
    class ContextMenu;
    class Menu;
    class MenuItem;
    using MenuItemPtr = std::shared_ptr<MenuItem>;

    /// An entry of a menu. It is not a node: menus create the nodes that show it.
    class MenuItem : public event::EventTarget, public std::enable_shared_from_this<MenuItem>
    {
    public:
        /// Sent to an item, and from there to its menus, before an accelerator is used, and to a menu before it opens: the chance
        /// to enable or disable items.
        static const event::EventType<event::Event> MENU_VALIDATION_EVENT;
        explicit MenuItem(const std::string& text = {}, NodePtr graphic = nullptr);
        virtual ~MenuItem() = default;
        MenuItem(const MenuItem&) = delete;
        MenuItem& operator=(const MenuItem&) = delete;
        CNAUI_PROPERTY(std::string, Text, text)
        CNAUI_PROPERTY(NodePtr, Graphic, graphic)
        CNAUI_PROPERTY(std::string, Id, id)
        CNAUI_PROPERTY(std::string, Style, style)
        CNAUI_BOOL_PROPERTY(Disable, disable)
        CNAUI_BOOL_PROPERTY(Visible, visible)
        CNAUI_BOOL_PROPERTY(MnemonicParsing, mnemonicParsing)
        /// Works while the menu bar of the item is in a scene.
        CNAUI_PROPERTY(input::KeyCombination, Accelerator, accelerator)
        CNAUI_PROPERTY(std::any, UserData, userData)
        CNAUI_ON_EVENT(Action, event::ActionEvent, ACTION)
        [[nodiscard]] collections::ObservableList<std::string>& getStyleClass() { return styleClass_; }
        [[nodiscard]] const collections::ObservableList<std::string>& getStyleClass() const { return styleClass_; }
        CNAUI_READ_ONLY_PROPERTY(Menu*, ParentMenu, parentMenu)
        /// The popup that the item was added to, or that shows its menu.
        CNAUI_READ_ONLY_PROPERTY(ContextMenu*, ParentPopup, parentPopup)
        [[nodiscard]] beans::property::Property<event::EventHandler<event::Event>>& onMenuValidationProperty() { return eventHandlerProperty(MENU_VALIDATION_EVENT, "onMenuValidation"); }
        [[nodiscard]] event::EventHandler<event::Event> getOnMenuValidation() const { return getEventHandler(MENU_VALIDATION_EVENT); }
        void setOnMenuValidation(event::EventHandler<event::Event> handler) { onMenuValidationProperty().set(std::move(handler)); }
        /// Data of the application or of extensions.
        [[nodiscard]] std::map<std::string, std::any>& getProperties() { return properties_; }
        /// Does what choosing the item does.
        virtual void fire();
        void buildEventDispatchChain(event::EventDispatchChain& chain) override;

    private:
        friend class ContextMenu;
        friend class Menu;
        css::OwnedProperty<std::string> text_;
        css::OwnedProperty<NodePtr> graphic_;
        css::OwnedProperty<std::string> id_, style_;
        css::OwnedProperty<bool> disable_, visible_, mnemonicParsing_;
        css::OwnedProperty<input::KeyCombination> accelerator_;
        css::OwnedProperty<std::any> userData_;
        collections::ObservableList<std::string> styleClass_;
        css::StoredProperty<Menu*> parentMenu_;
        css::StoredProperty<ContextMenu*> parentPopup_;
        std::map<std::string, std::any> properties_;
    };
    inline constexpr event::EventType<event::Event> MenuItem::MENU_VALIDATION_EVENT{event::Event::ANY, "MENU_VALIDATION_EVENT"};

    /// An item that is checked or not.
    class CheckMenuItem : public MenuItem
    {
    public:
        explicit CheckMenuItem(const std::string& text = {}, NodePtr graphic = nullptr);
        CNAUI_BOOL_PROPERTY(Selected, selected)
        void fire() override;

    private:
        css::OwnedProperty<bool> selected_;
    };

    /// An item of which one in its toggle group is chosen.
    class RadioMenuItem : public MenuItem, public Toggle
    {
    public:
        explicit RadioMenuItem(const std::string& text = {}, NodePtr graphic = nullptr);
        ~RadioMenuItem() override;
        [[nodiscard]] bool isSelected() const override { return selected_.get(); }
        void setSelected(bool selected) override { selected_.set(selected); }
        [[nodiscard]] beans::property::Property<bool>& selectedProperty() override { return selected_; }
        [[nodiscard]] const std::shared_ptr<ToggleGroup>& getToggleGroup() const override { return toggleGroup_.get(); }
        void setToggleGroup(std::shared_ptr<ToggleGroup> group) override { toggleGroup_.set(std::move(group)); }
        [[nodiscard]] beans::property::Property<std::shared_ptr<ToggleGroup>>& toggleGroupProperty() override { return toggleGroup_; }
        [[nodiscard]] const std::any& getUserData() const override { return MenuItem::getUserData(); }
        void setUserData(std::any data) override { MenuItem::setUserData(std::move(data)); }
        [[nodiscard]] std::map<std::string, std::any>& getProperties() override { return MenuItem::getProperties(); }
        void fire() override;

    private:
        css::OwnedProperty<bool> selected_;
        css::OwnedProperty<std::shared_ptr<ToggleGroup>> toggleGroup_;
        std::shared_ptr<ToggleGroup> joinedGroup_;
    };

    /// An item that shows a node of the application.
    class CustomMenuItem : public MenuItem
    {
    public:
        explicit CustomMenuItem(NodePtr content = nullptr, bool hideOnClick = true);
        CNAUI_PROPERTY(NodePtr, Content, content)
        CNAUI_BOOL_PROPERTY(HideOnClick, hideOnClick)

    private:
        css::OwnedProperty<NodePtr> content_;
        css::OwnedProperty<bool> hideOnClick_;
    };

    class SeparatorMenuItem : public CustomMenuItem
    {
    public:
        SeparatorMenuItem();
    };

    /// A menu, in a menu bar or as an item of another menu.
    class Menu : public MenuItem
    {
    public:
        static const event::EventType<event::Event> ON_SHOWING;
        static const event::EventType<event::Event> ON_SHOWN;
        static const event::EventType<event::Event> ON_HIDING;
        static const event::EventType<event::Event> ON_HIDDEN;
        explicit Menu(const std::string& text = {}, NodePtr graphic = nullptr);
        template <typename... Items>
            requires(sizeof...(Items) > 0 && (std::is_convertible_v<Items, MenuItemPtr> && ...))
        Menu(const std::string& text, NodePtr graphic, Items... items) : Menu(text, std::move(graphic))
        {
            items_.addAll(std::vector<MenuItemPtr>{MenuItemPtr(std::move(items))...});
        }
        ~Menu() override;
        [[nodiscard]] collections::ObservableList<MenuItemPtr>& getItems() { return items_; }
        [[nodiscard]] const collections::ObservableList<MenuItemPtr>& getItems() const { return items_; }
        CNAUI_READ_ONLY_BOOL_PROPERTY(Showing, showing)
        /// Opens or closes the menu where it belongs; does nothing while it is not in a scene.
        void show();
        void hide();
#define CNAUI_MENU_EVENT(Name, TYPE)                                                                                                       \
    [[nodiscard]] beans::property::Property<event::EventHandler<event::Event>>& on##Name##Property() { return eventHandlerProperty(TYPE, "on" #Name); } \
    [[nodiscard]] event::EventHandler<event::Event> getOn##Name() const { return getEventHandler(TYPE); }                                 \
    void setOn##Name(event::EventHandler<event::Event> handler) { on##Name##Property().set(std::move(handler)); }
        CNAUI_MENU_EVENT(Showing, ON_SHOWING)
        CNAUI_MENU_EVENT(Shown, ON_SHOWN)
        CNAUI_MENU_EVENT(Hiding, ON_HIDING)
        CNAUI_MENU_EVENT(Hidden, ON_HIDDEN)
#undef CNAUI_MENU_EVENT

        /// @internal How the place that shows this menu opens and closes it.
        struct Opener
        {
            std::function<void()> show, hide;
        };
        void setOpener(Opener opener) { opener_ = std::move(opener); }
        void setShowingInternal(bool showing);

    private:
        collections::ObservableList<MenuItemPtr> items_;
        css::StoredProperty<bool> showing_;
        Opener opener_;
    };
    inline constexpr event::EventType<event::Event> Menu::ON_SHOWING{event::Event::ANY, "MENU_ON_SHOWING"};
    inline constexpr event::EventType<event::Event> Menu::ON_SHOWN{event::Event::ANY, "MENU_ON_SHOWN"};
    inline constexpr event::EventType<event::Event> Menu::ON_HIDING{event::Event::ANY, "MENU_ON_HIDING"};
    inline constexpr event::EventType<event::Event> Menu::ON_HIDDEN{event::Event::ANY, "MENU_ON_HIDDEN"};
}
