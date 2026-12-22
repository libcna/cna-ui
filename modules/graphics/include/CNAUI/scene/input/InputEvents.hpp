// SPDX-License-Identifier: MIT
#pragma once

#include <string>
#include <utility>

#include "CNAUI/event/Event.hpp"
#include "CNAUI/geometry/Point2D.hpp"
#include "CNAUI/scene/input/KeyCode.hpp"

namespace cnaui::scene
{
    class Node;
}

namespace cnaui::scene::input
{
    using event::Event;
    using event::EventType;

    enum class MouseButton { NONE, PRIMARY, MIDDLE, SECONDARY, BACK, FORWARD };

    struct Modifiers
    {
        bool shift = false, control = false, alt = false, meta = false;
        friend bool operator==(const Modifiers&, const Modifiers&) = default;
#if defined(__APPLE__)
        [[nodiscard]] bool shortcut() const { return meta; }
#else
        [[nodiscard]] bool shortcut() const { return control; }
#endif
    };

    /// Base class of events caused by the user.
    class InputEvent : public Event
    {
    public:
        static const EventType<InputEvent> ANY;
        [[nodiscard]] bool isShiftDown() const { return modifiers_.shift; }
        [[nodiscard]] bool isControlDown() const { return modifiers_.control; }
        [[nodiscard]] bool isAltDown() const { return modifiers_.alt; }
        [[nodiscard]] bool isMetaDown() const { return modifiers_.meta; }
        /// Ctrl, or Command on macOS.
        [[nodiscard]] bool isShortcutDown() const { return modifiers_.shortcut(); }
        [[nodiscard]] const Modifiers& modifiers() const { return modifiers_; }

    protected:
        InputEvent(const event::EventTypeBase& type, const Modifiers& modifiers) : Event(type), modifiers_(modifiers) {}

    private:
        Modifiers modifiers_;
    };

    /// An event at a place. getX() and getY() are in the coordinates of the node whose handler is
    /// running (the event's source).
    class PointerEvent : public InputEvent
    {
    public:
        [[nodiscard]] double getX() const { return local().getX(); }
        [[nodiscard]] double getY() const { return local().getY(); }
        [[nodiscard]] double getSceneX() const { return scene_.getX(); }
        [[nodiscard]] double getSceneY() const { return scene_.getY(); }
        [[nodiscard]] double getScreenX() const { return screen_.getX(); }
        [[nodiscard]] double getScreenY() const { return screen_.getY(); }

    protected:
        PointerEvent(const event::EventTypeBase& type, const Modifiers& modifiers, geometry::Point2D scene, geometry::Point2D screen)
            : InputEvent(type, modifiers), scene_(scene), screen_(screen)
        {
        }

    private:
        [[nodiscard]] geometry::Point2D local() const;
        geometry::Point2D scene_, screen_;
    };

    class MouseEvent : public PointerEvent
    {
    public:
        static const EventType<MouseEvent> ANY;
        static const EventType<MouseEvent> MOUSE_PRESSED;
        static const EventType<MouseEvent> MOUSE_RELEASED;
        static const EventType<MouseEvent> MOUSE_CLICKED;
        static const EventType<MouseEvent> MOUSE_MOVED;
        static const EventType<MouseEvent> MOUSE_DRAGGED;
        /// The mouse began to move with a button held; startFullDrag() may be called now.
        static const EventType<MouseEvent> DRAG_DETECTED;
        /// Sent to every node the pointer enters or leaves; does not bubble to parents that were
        /// already entered. The _TARGET types do bubble.
        static const EventType<MouseEvent> MOUSE_ENTERED_TARGET;
        static const EventType<MouseEvent> MOUSE_ENTERED;
        static const EventType<MouseEvent> MOUSE_EXITED_TARGET;
        static const EventType<MouseEvent> MOUSE_EXITED;

        struct Buttons
        {
            bool primary = false, middle = false, secondary = false;
            [[nodiscard]] bool any() const { return primary || middle || secondary; }
        };
        MouseEvent(const EventType<MouseEvent>& type, geometry::Point2D scene, geometry::Point2D screen, MouseButton button, int clickCount, const Modifiers& modifiers,
                   const Buttons& down, bool stillSincePress)
            : PointerEvent(type, modifiers, scene, screen), button_(button), clickCount_(clickCount), down_(down), still_(stillSincePress)
        {
        }
        /// The button that caused the event; NONE while moving.
        [[nodiscard]] MouseButton getButton() const { return button_; }
        [[nodiscard]] int getClickCount() const { return clickCount_; }
        [[nodiscard]] bool isPrimaryButtonDown() const { return down_.primary; }
        [[nodiscard]] bool isMiddleButtonDown() const { return down_.middle; }
        [[nodiscard]] bool isSecondaryButtonDown() const { return down_.secondary; }
        /// Whether the mouse stayed in place (within a few pixels) since the button was pressed.
        [[nodiscard]] bool isStillSincePress() const { return still_; }
        /// Whether this gesture asks for a context menu.
        [[nodiscard]] bool isPopupTrigger() const { return button_ == MouseButton::SECONDARY; }
        /// Whether DRAG_DETECTED follows this event. A handler of MOUSE_PRESSED or MOUSE_DRAGGED may
        /// change it; by default the mouse has to move a few pixels.
        [[nodiscard]] bool isDragDetect() const { return dragDetect_; }
        void setDragDetect(bool detect) { dragDetect_ = detect; }
        /// @internal The same event with another type.
        [[nodiscard]] MouseEvent withType(const EventType<MouseEvent>& type) const
        {
            MouseEvent copy = *this;
            copy.setEventType(type);
            return copy;
        }

    private:
        MouseButton button_;
        int clickCount_;
        Buttons down_;
        bool still_;
        bool dragDetect_ = false;
    };

    class ScrollEvent : public PointerEvent
    {
    public:
        static const EventType<ScrollEvent> ANY;
        static const EventType<ScrollEvent> SCROLL;
        ScrollEvent(geometry::Point2D scene, geometry::Point2D screen, double deltaX, double deltaY, const Modifiers& modifiers)
            : PointerEvent(SCROLL, modifiers, scene, screen), deltaX_(deltaX), deltaY_(deltaY)
        {
        }
        /// Pixels to scroll by: 40 for one notch, positive when turned away from the user.
        [[nodiscard]] double getDeltaX() const { return deltaX_; }
        [[nodiscard]] double getDeltaY() const { return deltaY_; }
        [[nodiscard]] double getMultiplierY() const { return NOTCH; }
        static constexpr double NOTCH = 40.0;

    private:
        double deltaX_, deltaY_;
    };

    class ContextMenuEvent : public PointerEvent
    {
    public:
        static const EventType<ContextMenuEvent> ANY;
        static const EventType<ContextMenuEvent> CONTEXT_MENU_REQUESTED;
        ContextMenuEvent(geometry::Point2D scene, geometry::Point2D screen, bool keyboardTrigger)
            : PointerEvent(CONTEXT_MENU_REQUESTED, {}, scene, screen), keyboardTrigger_(keyboardTrigger)
        {
        }
        [[nodiscard]] bool isKeyboardTrigger() const { return keyboardTrigger_; }

    private:
        bool keyboardTrigger_;
    };

    class KeyEvent : public InputEvent
    {
    public:
        static const EventType<KeyEvent> ANY;
        static const EventType<KeyEvent> KEY_PRESSED;
        static const EventType<KeyEvent> KEY_RELEASED;
        /// Text was typed; getCharacter() has it and getCode() is UNDEFINED.
        static const EventType<KeyEvent> KEY_TYPED;
        KeyEvent(const EventType<KeyEvent>& type, std::string character, KeyCode code, const Modifiers& modifiers)
            : InputEvent(type, modifiers), character_(std::move(character)), code_(code)
        {
        }
        [[nodiscard]] const std::string& getCharacter() const { return character_; }
        [[nodiscard]] std::string getText() const { return std::string(getName(code_)); }
        [[nodiscard]] KeyCode getCode() const { return code_; }

    private:
        std::string character_;
        KeyCode code_;
    };

    /// Text that an input method is composing but has not committed yet.
    class InputMethodEvent : public InputEvent
    {
    public:
        static const EventType<InputMethodEvent> ANY;
        static const EventType<InputMethodEvent> INPUT_METHOD_TEXT_CHANGED;
        InputMethodEvent(std::string composed, std::string committed, int caretPosition)
            : InputEvent(INPUT_METHOD_TEXT_CHANGED, {}), composed_(std::move(composed)), committed_(std::move(committed)), caret_(caretPosition)
        {
        }
        [[nodiscard]] const std::string& getComposed() const { return composed_; }
        [[nodiscard]] const std::string& getCommitted() const { return committed_; }
        /// Byte offset in getComposed().
        [[nodiscard]] int getCaretPosition() const { return caret_; }

    private:
        std::string composed_, committed_;
        int caret_;
    };

    inline constexpr EventType<InputEvent> InputEvent::ANY{Event::ANY, "INPUT"};
    inline constexpr EventType<MouseEvent> MouseEvent::ANY{InputEvent::ANY, "MOUSE"};
    inline constexpr EventType<MouseEvent> MouseEvent::MOUSE_PRESSED{MouseEvent::ANY, "MOUSE_PRESSED"};
    inline constexpr EventType<MouseEvent> MouseEvent::MOUSE_RELEASED{MouseEvent::ANY, "MOUSE_RELEASED"};
    inline constexpr EventType<MouseEvent> MouseEvent::MOUSE_CLICKED{MouseEvent::ANY, "MOUSE_CLICKED"};
    inline constexpr EventType<MouseEvent> MouseEvent::MOUSE_MOVED{MouseEvent::ANY, "MOUSE_MOVED"};
    inline constexpr EventType<MouseEvent> MouseEvent::MOUSE_DRAGGED{MouseEvent::ANY, "MOUSE_DRAGGED"};
    inline constexpr EventType<MouseEvent> MouseEvent::DRAG_DETECTED{MouseEvent::ANY, "DRAG_DETECTED"};
    inline constexpr EventType<MouseEvent> MouseEvent::MOUSE_ENTERED_TARGET{MouseEvent::ANY, "MOUSE_ENTERED_TARGET"};
    inline constexpr EventType<MouseEvent> MouseEvent::MOUSE_ENTERED{MouseEvent::MOUSE_ENTERED_TARGET, "MOUSE_ENTERED"};
    inline constexpr EventType<MouseEvent> MouseEvent::MOUSE_EXITED_TARGET{MouseEvent::ANY, "MOUSE_EXITED_TARGET"};
    inline constexpr EventType<MouseEvent> MouseEvent::MOUSE_EXITED{MouseEvent::MOUSE_EXITED_TARGET, "MOUSE_EXITED"};
    inline constexpr EventType<ScrollEvent> ScrollEvent::ANY{InputEvent::ANY, "SCROLL_ANY"};
    inline constexpr EventType<ScrollEvent> ScrollEvent::SCROLL{ScrollEvent::ANY, "SCROLL"};
    inline constexpr EventType<ContextMenuEvent> ContextMenuEvent::ANY{InputEvent::ANY, "CONTEXTMENUREQUESTED_ANY"};
    inline constexpr EventType<ContextMenuEvent> ContextMenuEvent::CONTEXT_MENU_REQUESTED{ContextMenuEvent::ANY, "CONTEXTMENUREQUESTED"};
    inline constexpr EventType<KeyEvent> KeyEvent::ANY{InputEvent::ANY, "KEY"};
    inline constexpr EventType<KeyEvent> KeyEvent::KEY_PRESSED{KeyEvent::ANY, "KEY_PRESSED"};
    inline constexpr EventType<KeyEvent> KeyEvent::KEY_RELEASED{KeyEvent::ANY, "KEY_RELEASED"};
    inline constexpr EventType<KeyEvent> KeyEvent::KEY_TYPED{KeyEvent::ANY, "KEY_TYPED"};
    inline constexpr EventType<InputMethodEvent> InputMethodEvent::ANY{InputEvent::ANY, "INPUT_METHOD"};
    inline constexpr EventType<InputMethodEvent> InputMethodEvent::INPUT_METHOD_TEXT_CHANGED{InputMethodEvent::ANY, "INPUT_METHOD_TEXT_CHANGED"};
}
