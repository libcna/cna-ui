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

        /// The corner that the anchor stands for. Popups have no shadow of their own in CNAUI, so there
        /// is no difference between the window and its content.
        enum class AnchorLocation
        {
            WINDOW_TOP_LEFT, WINDOW_TOP_RIGHT, WINDOW_BOTTOM_LEFT, WINDOW_BOTTOM_RIGHT, CONTENT_TOP_LEFT, CONTENT_TOP_RIGHT, CONTENT_BOTTOM_LEFT, CONTENT_BOTTOM_RIGHT
        };
        CNAUI_PROPERTY(AnchorLocation, AnchorLocation, anchorLocation)
        /// Where that corner is on the screen; it stays there when the popup gets another size. NaN
        /// before the popup is shown.
        CNAUI_PROPERTY(double, AnchorX, anchorX)
        CNAUI_PROPERTY(double, AnchorY, anchorY)

        /// Shows the popup with its anchor at a place in screen coordinates.
        void show(Window& owner, double screenX, double screenY);
        /// Shows the popup where its anchor is; without one, in the middle of the screen.
        void show(Window& owner);
        void show(scene::Node& owner, double screenX, double screenY);
        void hide() override;

        /// Closes when the user clicks elsewhere.
        CNAUI_BOOL_PROPERTY(AutoHide, autoHide)
        CNAUI_BOOL_PROPERTY(HideOnEscape, hideOnEscape)
        /// Moves the popup so that it is visible as a whole.
        CNAUI_BOOL_PROPERTY(AutoFix, autoFix)
        /// Whether the click that closed the popup does nothing else.
        CNAUI_BOOL_PROPERTY(ConsumeAutoHidingEvents, consumeAutoHidingEvents)
        [[nodiscard]] bool getConsumeAutoHidingEvents() const { return isConsumeAutoHidingEvents(); }
        /// Runs after the popup was closed by a click elsewhere or by Escape.
        [[nodiscard]] beans::property::Property<event::EventHandler<event::Event>>& onAutoHideProperty() { return eventHandlerProperty(AUTO_HIDE, "onAutoHide"); }
        [[nodiscard]] event::EventHandler<event::Event> getOnAutoHide() const { return getEventHandler(AUTO_HIDE); }
        void setOnAutoHide(event::EventHandler<event::Event> handler) { onAutoHideProperty().set(std::move(handler)); }
        CNAUI_READ_ONLY_PROPERTY(Window*, OwnerWindow, ownerWindow)
        [[nodiscard]] scene::Node* getOwnerNode() const { return ownerNode_.get(); }
        /// nullptr when the node does not exist any more.
        [[nodiscard]] beans::property::ReadOnlyProperty<scene::Node*>& ownerNodeProperty() { return ownerNode_; }

        /// @internal
        void autoHidden();

    protected:
        PopupWindow();
        /// Called before the popup appears and is measured.
        virtual void aboutToShow() {}
        /// A popup is as large as its content, unless its size was set.
        void aboutToLayOut() override;

    private:
        css::OwnedProperty<bool> autoHide_, hideOnEscape_, autoFix_, consumeAutoHidingEvents_;
        static constexpr event::EventType<event::Event> AUTO_HIDE{event::Event::ANY, "POPUP_AUTO_HIDE"};
        void placeAtAnchor();
        void followPosition();
        [[nodiscard]] double anchorPart(bool vertical) const;
        css::OwnedProperty<AnchorLocation> anchorLocation_;
        css::OwnedProperty<double> anchorX_, anchorY_;
        bool placing_ = false;
        class OwnerNode final : public beans::property::ReadOnlyProperty<scene::Node*>
        {
        public:
            explicit OwnerNode(const PopupWindow& popup) : popup_(popup) {}
            [[nodiscard]] scene::Node* const& getValue() const override { return value_ = node_.lock().get(); }
            [[nodiscard]] const void* getBean() const override { return &popup_; }
            [[nodiscard]] std::string_view getName() const override { return "ownerNode"; }
            void store(std::weak_ptr<scene::Node> node)
            {
                node_ = std::move(node);
                fireValueChangedEvent();
            }

        private:
            const PopupWindow& popup_;
            std::weak_ptr<scene::Node> node_;
            mutable scene::Node* value_ = nullptr;
        };
        css::StoredProperty<Window*> ownerWindow_{this, "ownerWindow", nullptr};
        OwnerNode ownerNode_{*this};
        std::vector<PopupWindow*> children_;
    };

    /// A popup with any content.
    class Popup : public PopupWindow
    {
    public:
        Popup();
        [[nodiscard]] collections::ObservableList<scene::NodePtr>& getContent();
    };
}
