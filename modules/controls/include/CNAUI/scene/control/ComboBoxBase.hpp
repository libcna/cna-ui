// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/event/ActionEvent.hpp"
#include "CNAUI/scene/control/Control.hpp"

namespace cnaui::scene::control
{
    /// The events of all ComboBoxBase<T>.
    class ComboBoxEvents
    {
    public:
        static constexpr event::EventType<event::Event> ON_SHOWING{event::Event::ANY, "COMBO_BOX_BASE_ON_SHOWING"};
        static constexpr event::EventType<event::Event> ON_SHOWN{event::Event::ANY, "COMBO_BOX_BASE_ON_SHOWN"};
        static constexpr event::EventType<event::Event> ON_HIDING{event::Event::ANY, "COMBO_BOX_BASE_ON_HIDING"};
        static constexpr event::EventType<event::Event> ON_HIDDEN{event::Event::ANY, "COMBO_BOX_BASE_ON_HIDDEN"};
    };

    /// Base class of controls that show a value and open a popup to choose another one.
    /// "No value" is a default constructed T.
    template <typename T>
    class ComboBoxBase : public Control, public ComboBoxEvents
    {
    public:
        ComboBoxBase()
            : value_(this, "value", T(),
                     [this] {
                         valueChanged();
                         this->fireEvent(event::ActionEvent());
                     }),
              editable_(this, "editable", false,
                        [this] {
                            this->pseudoClassStateChanged(css::PseudoClass::getPseudoClass("editable"), isEditable());
                            this->setFocusTraversable(!isEditable()); // then the editor has the keyboard
                        }),
              promptText_(this, "promptText", ""), showing_(this, "showing", false, [this] { this->pseudoClassStateChanged(css::PseudoClass::getPseudoClass("showing"), isShowing()); }),
              armed_(this, "armed", false, [this] { this->pseudoClassStateChanged(css::PseudoClass::getPseudoClass("armed"), isArmed()); })
        {
            this->getStyleClass().setAll("combo-box-base");
            css::setInitial(this->focusTraversableProperty(), true);
        }
        CNAUI_PROPERTY(T, Value, value)
        CNAUI_BOOL_PROPERTY(Editable, editable)
        CNAUI_PROPERTY(std::string, PromptText, promptText)
        CNAUI_READ_ONLY_BOOL_PROPERTY(Showing, showing)
        CNAUI_READ_ONLY_BOOL_PROPERTY(Armed, armed)
        /// Adds EXPANDED and EDITABLE; EXPAND shows and COLLAPSE hides what the box opens.
        [[nodiscard]] std::any queryAccessibleAttribute(AccessibleAttribute attribute, const std::vector<std::any>& parameters = {}) override
        {
            if (attribute == AccessibleAttribute::EXPANDED)
                return isShowing();
            if (attribute == AccessibleAttribute::EDITABLE)
                return isEditable();
            return Control::queryAccessibleAttribute(attribute, parameters);
        }
        void executeAccessibleAction(AccessibleAction action, const std::vector<std::any>& parameters = {}) override
        {
            if (action == AccessibleAction::EXPAND)
                show();
            else if (action == AccessibleAction::COLLAPSE)
                hide();
            else
                Control::executeAccessibleAction(action, parameters);
        }
        void arm() { armed_.store(true); }
        void disarm() { armed_.store(false); }
        virtual void show()
        {
            if (this->isDisabled() || isShowing())
                return;
            this->fireEvent(event::Event(ON_SHOWING));
            showing_.store(true);
            this->fireEvent(event::Event(ON_SHOWN));
        }
        virtual void hide()
        {
            if (!isShowing())
                return;
            this->fireEvent(event::Event(ON_HIDING));
            showing_.store(false);
            this->fireEvent(event::Event(ON_HIDDEN));
        }
#define CNAUI_COMBO_EVENT(Name, EventClass, TYPE)                                                                                                          \
    [[nodiscard]] beans::property::Property<event::EventHandler<EventClass>>& on##Name##Property() { return this->eventHandlerProperty(TYPE, "on" #Name); } \
    [[nodiscard]] event::EventHandler<EventClass> getOn##Name() const { return this->getEventHandler(TYPE); }                                             \
    void setOn##Name(event::EventHandler<EventClass> handler) { on##Name##Property().set(std::move(handler)); }
        CNAUI_COMBO_EVENT(Action, event::ActionEvent, event::ActionEvent::ACTION)
        CNAUI_COMBO_EVENT(Showing, event::Event, ON_SHOWING)
        CNAUI_COMBO_EVENT(Shown, event::Event, ON_SHOWN)
        CNAUI_COMBO_EVENT(Hiding, event::Event, ON_HIDING)
        CNAUI_COMBO_EVENT(Hidden, event::Event, ON_HIDDEN)
#undef CNAUI_COMBO_EVENT

    protected:
        /// Called before the ActionEvent.
        virtual void valueChanged() {}

    private:
        css::OwnedProperty<T> value_;
        css::OwnedProperty<bool> editable_;
        css::OwnedProperty<std::string> promptText_;
        css::StoredProperty<bool> showing_, armed_;
    };
}
