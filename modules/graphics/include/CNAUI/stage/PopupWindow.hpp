// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/stage/Window.hpp"

namespace cnaui::stage
{
    /// A window without a frame above its owner: menus, tooltips, drop-down lists.
    class PopupWindow : public Window
    {
    public:
        ~PopupWindow() override;

        /// Shows the popup with its top left corner at a place in screen coordinates.
        void show(Window& owner, double screenX, double screenY);
        void show(scene::Node& owner, double screenX, double screenY);
        void hide() override;

        /// Closes when the user clicks elsewhere.
        CNAUI_BOOL_PROPERTY(AutoHide, autoHide)
        CNAUI_BOOL_PROPERTY(HideOnEscape, hideOnEscape)
        /// Moves the popup so that it is visible as a whole.
        CNAUI_BOOL_PROPERTY(AutoFix, autoFix)
        /// Whether the click that closed the popup does nothing else.
        CNAUI_BOOL_PROPERTY(ConsumeAutoHidingEvents, consumeAutoHidingEvents)
        /// Runs after the popup was closed by a click elsewhere or by Escape.
        void setOnAutoHide(event::EventHandler<event::Event> handler) { onAutoHide_ = std::move(handler); }
        [[nodiscard]] Window* getOwnerWindow() const { return owner_; }
        [[nodiscard]] scene::Node* getOwnerNode() const { return ownerNode_.lock().get(); }

        /// @internal
        void autoHidden();

    protected:
        PopupWindow();

    private:
        css::OwnedProperty<bool> autoHide_, hideOnEscape_, autoFix_, consumeAutoHidingEvents_;
        event::EventHandler<event::Event> onAutoHide_;
        Window* owner_ = nullptr;
        std::weak_ptr<scene::Node> ownerNode_;
        std::vector<PopupWindow*> children_;
    };

    /// Base class of popups with a style of their own, such as menus and tooltips.
    class PopupControl : public PopupWindow
    {
    protected:
        /// @param content fills the popup.
        explicit PopupControl(const std::shared_ptr<scene::Parent>& content);
    };

    /// A popup with any content.
    class Popup : public PopupWindow
    {
    public:
        Popup();
        [[nodiscard]] collections::ObservableList<scene::NodePtr>& getContent();
    };
}
