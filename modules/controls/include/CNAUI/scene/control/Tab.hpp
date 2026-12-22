// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/scene/control/Control.hpp"

namespace cnaui::scene::control
{
    class TabPane;

    /// A page of a TabPane.
    class Tab : public event::EventTarget, public std::enable_shared_from_this<Tab>
    {
    public:
        static const event::EventType<event::Event> SELECTION_CHANGED_EVENT;
        /// Sent when the user wants to close the tab; consume it to keep the tab.
        static const event::EventType<event::Event> TAB_CLOSE_REQUEST_EVENT;
        static const event::EventType<event::Event> CLOSED_EVENT;

        explicit Tab(const std::string& text = {}, NodePtr content = nullptr);
        Tab(const Tab&) = delete;
        Tab& operator=(const Tab&) = delete;
        CNAUI_PROPERTY(std::string, Text, text)
        CNAUI_PROPERTY(NodePtr, Graphic, graphic)
        CNAUI_PROPERTY(NodePtr, Content, content)
        CNAUI_PROPERTY(std::string, Id, id)
        CNAUI_PROPERTY(std::string, Style, style)
        CNAUI_PROPERTY(std::shared_ptr<Tooltip>, Tooltip, tooltip)
        CNAUI_PROPERTY(std::shared_ptr<ContextMenu>, ContextMenu, contextMenu)
        CNAUI_BOOL_PROPERTY(Closable, closable)
        CNAUI_BOOL_PROPERTY(Disable, disable)
        /// Whether the tab or its TabPane is disabled.
        CNAUI_READ_ONLY_BOOL_PROPERTY(Disabled, disabled)
        CNAUI_PROPERTY(std::any, UserData, userData)
        CNAUI_READ_ONLY_BOOL_PROPERTY(Selected, selected)
        CNAUI_READ_ONLY_PROPERTY(TabPane*, TabPane, tabPane)
        [[nodiscard]] collections::ObservableList<std::string>& getStyleClass() { return styleClass_; }
        [[nodiscard]] const collections::ObservableList<std::string>& getStyleClass() const { return styleClass_; }
        [[nodiscard]] std::map<std::string, std::any>& getProperties() { return properties_; }
        [[nodiscard]] bool hasProperties() const { return !properties_.empty(); }
#define CNAUI_TAB_EVENT(Name, TYPE)                                                                                                                       \
    [[nodiscard]] beans::property::Property<event::EventHandler<event::Event>>& on##Name##Property() { return eventHandlerProperty(TYPE, "on" #Name); } \
    [[nodiscard]] event::EventHandler<event::Event> getOn##Name() const { return getEventHandler(TYPE); }                                                \
    void setOn##Name(event::EventHandler<event::Event> handler) { on##Name##Property().set(std::move(handler)); }
        CNAUI_TAB_EVENT(SelectionChanged, SELECTION_CHANGED_EVENT)
        CNAUI_TAB_EVENT(CloseRequest, TAB_CLOSE_REQUEST_EVENT)
        CNAUI_TAB_EVENT(Closed, CLOSED_EVENT)
#undef CNAUI_TAB_EVENT
        void buildEventDispatchChain(event::EventDispatchChain& chain) override;

    private:
        friend class TabPane;
        void updateDisabled();
        css::OwnedProperty<std::string> text_;
        css::OwnedProperty<NodePtr> graphic_, content_;
        css::OwnedProperty<std::string> id_, style_;
        css::OwnedProperty<std::shared_ptr<Tooltip>> tooltip_;
        css::OwnedProperty<std::shared_ptr<ContextMenu>> contextMenu_;
        css::OwnedProperty<bool> closable_, disable_;
        css::OwnedProperty<std::any> userData_;
        css::StoredProperty<bool> selected_, disabled_;
        css::StoredProperty<TabPane*> tabPane_;
        collections::ObservableList<std::string> styleClass_;
        std::map<std::string, std::any> properties_;
        util::ScopedSubscription watchPane_;
    };
    inline constexpr event::EventType<event::Event> Tab::SELECTION_CHANGED_EVENT{event::Event::ANY, "SELECTION_CHANGED_EVENT"};
    inline constexpr event::EventType<event::Event> Tab::TAB_CLOSE_REQUEST_EVENT{event::Event::ANY, "TAB_CLOSE_REQUEST_EVENT"};
    inline constexpr event::EventType<event::Event> Tab::CLOSED_EVENT{event::Event::ANY, "TAB_CLOSED"};
}
