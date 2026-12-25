// SPDX-License-Identifier: MIT
#pragma once

#include <optional>
#include <string>
#include <vector>
#include <utility>

#include "CNAUI/event/Event.hpp"
#include "CNAUI/geometry/Point2D.hpp"
#include "CNAUI/scene/input/InputMethodTextRun.hpp"
#include "CNAUI/scene/input/KeyCode.hpp"
#include "CNAUI/scene/input/PickResult.hpp"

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
        /// Where the event is in the coordinates of its source: in a scene picked along rays, where the ray meets what
        /// is below it, z too (PickLab).
        [[nodiscard]] double getX() const { return local().getX(); }
        [[nodiscard]] double getY() const { return local().getY(); }
        [[nodiscard]] double getZ() const { return local().getZ(); }
        [[nodiscard]] double getSceneX() const { return scene_.getX(); }
        [[nodiscard]] double getSceneY() const { return scene_.getY(); }
        [[nodiscard]] double getScreenX() const { return screen_.getX(); }
        [[nodiscard]] double getScreenY() const { return screen_.getY(); }
        /// What is at this place now.
        [[nodiscard]] PickResult getPickResult() const;

    protected:
        PointerEvent(const event::EventTypeBase& type, const Modifiers& modifiers, geometry::Point2D scene, geometry::Point2D screen)
            : InputEvent(type, modifiers), scene_(scene), screen_(screen)
        {
        }

    private:
        [[nodiscard]] geometry::Point3D local() const;
        geometry::Point2D scene_, screen_;
        mutable std::optional<std::optional<geometry::Point3D>> inSpace_; ///< the scene's pointInSpace(), once asked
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
            bool primary = false, middle = false, secondary = false, back = false, forward = false;
            [[nodiscard]] bool any() const { return primary || middle || secondary || back || forward; }
        };
        MouseEvent(const EventType<MouseEvent>& type, geometry::Point2D scene, geometry::Point2D screen, MouseButton button, int clickCount, const Modifiers& modifiers,
                   const Buttons& down, bool stillSincePress)
            : PointerEvent(type, modifiers, scene, screen), button_(button), clickCount_(clickCount), down_(down), still_(stillSincePress)
        {
        }
        /// The constructors of JavaFX. The place is in the coordinates of the scene. The pick result is not used: it
        /// is computed when somebody asks for it. @{
        template <typename Pick>
        MouseEvent(const EventType<MouseEvent>& type, double x, double y, double screenX, double screenY, MouseButton button, int clickCount, bool shiftDown, bool controlDown, bool altDown,
                   bool metaDown, bool primaryButtonDown, bool middleButtonDown, bool secondaryButtonDown, bool synthesized, bool popupTrigger, bool stillSincePress, const Pick& pickResult)
            : MouseEvent(type, {x, y}, {screenX, screenY}, button, clickCount, Modifiers{shiftDown, controlDown, altDown, metaDown}, Buttons{primaryButtonDown, middleButtonDown, secondaryButtonDown},
                         stillSincePress)
        {
            (void)pickResult;
            synthesized_ = synthesized;
            popupTrigger_ = popupTrigger;
        }
        template <typename Source, typename Target, typename Pick>
        MouseEvent(Source&& source, Target&& target, const EventType<MouseEvent>& type, double x, double y, double screenX, double screenY, MouseButton button, int clickCount, bool shiftDown,
                   bool controlDown, bool altDown, bool metaDown, bool primaryButtonDown, bool middleButtonDown, bool secondaryButtonDown, bool synthesized, bool popupTrigger,
                   bool stillSincePress, const Pick& pickResult)
            : MouseEvent(type, x, y, screenX, screenY, button, clickCount, shiftDown, controlDown, altDown, metaDown, primaryButtonDown, middleButtonDown, secondaryButtonDown, synthesized,
                         popupTrigger, stillSincePress, pickResult)
        {
            setSourceAndTarget(targetOf(source), targetOf(target));
        }
        template <typename Source, typename Target, typename Pick>
        MouseEvent(Source&& source, Target&& target, const EventType<MouseEvent>& type, double x, double y, double screenX, double screenY, MouseButton button, int clickCount, bool shiftDown,
                   bool controlDown, bool altDown, bool metaDown, bool primaryButtonDown, bool middleButtonDown, bool secondaryButtonDown, bool backButtonDown, bool forwardButtonDown,
                   bool synthesized, bool popupTrigger, bool stillSincePress, const Pick& pickResult)
            : MouseEvent(source, target, type, x, y, screenX, screenY, button, clickCount, shiftDown, controlDown, altDown, metaDown, primaryButtonDown, middleButtonDown, secondaryButtonDown,
                         synthesized, popupTrigger, stillSincePress, pickResult)
        {
            down_.back = backButtonDown;
            down_.forward = forwardButtonDown;
        }
        /// @}
        /// The button that caused the event; NONE while moving.
        [[nodiscard]] MouseButton getButton() const { return button_; }
        [[nodiscard]] int getClickCount() const { return clickCount_; }
        [[nodiscard]] bool isPrimaryButtonDown() const { return down_.primary; }
        [[nodiscard]] bool isMiddleButtonDown() const { return down_.middle; }
        [[nodiscard]] bool isSecondaryButtonDown() const { return down_.secondary; }
        [[nodiscard]] bool isBackButtonDown() const { return down_.back; }
        [[nodiscard]] bool isForwardButtonDown() const { return down_.forward; }
        /// Whether the event was made from a touch.
        [[nodiscard]] bool isSynthesized() const { return synthesized_; }
        /// Whether the mouse stayed in place (within a few pixels) since the button was pressed.
        [[nodiscard]] bool isStillSincePress() const { return still_; }
        /// Whether this gesture asks for a context menu.
        [[nodiscard]] bool isPopupTrigger() const { return popupTrigger_.value_or(button_ == MouseButton::SECONDARY); }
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
        bool synthesized_ = false;
        std::optional<bool> popupTrigger_;
        bool dragDetect_ = false;
    };

    /// Base class of events that may come from fingers.
    class GestureEvent : public PointerEvent
    {
    public:
        static const EventType<GestureEvent> ANY;
        /// Whether the user touches the place of the event itself, as on a touch screen.
        [[nodiscard]] bool isDirect() const { return direct_; }
        /// Whether the fingers have left already.
        [[nodiscard]] bool isInertia() const { return inertia_; }

    protected:
        GestureEvent(const event::EventTypeBase& type, const Modifiers& modifiers, geometry::Point2D scene, geometry::Point2D screen, bool direct = false, bool inertia = false)
            : PointerEvent(type, modifiers, scene, screen), direct_(direct), inertia_(inertia)
        {
        }

    private:
        bool direct_, inertia_;
    };

    class ScrollEvent : public GestureEvent
    {
    public:
        static const EventType<ScrollEvent> ANY;
        static const EventType<ScrollEvent> SCROLL;
        /// Around the SCROLL events of a gesture; a wheel does not send them.
        static const EventType<ScrollEvent> SCROLL_STARTED;
        static const EventType<ScrollEvent> SCROLL_FINISHED;
        enum class HorizontalTextScrollUnits { NONE, CHARACTERS };
        enum class VerticalTextScrollUnits { NONE, LINES, PAGES };

        /// One movement of a wheel.
        ScrollEvent(geometry::Point2D scene, geometry::Point2D screen, double deltaX, double deltaY, const Modifiers& modifiers)
            : GestureEvent(SCROLL, modifiers, scene, screen), deltaX_(deltaX), deltaY_(deltaY)
        {
        }
        /// Part of a gesture.
        ScrollEvent(const EventType<ScrollEvent>& type, geometry::Point2D scene, geometry::Point2D screen, double deltaX, double deltaY, double totalDeltaX, double totalDeltaY, int touchCount,
                    const Modifiers& modifiers, bool direct, bool inertia)
            : GestureEvent(type, modifiers, scene, screen, direct, inertia), deltaX_(deltaX), deltaY_(deltaY), totalX_(totalDeltaX), totalY_(totalDeltaY), touchCount_(touchCount), wheel_(false)
        {
        }
        /// Pixels to scroll by: 40 for one notch, positive when turned away from the user.
        [[nodiscard]] double getDeltaX() const { return deltaX_; }
        [[nodiscard]] double getDeltaY() const { return deltaY_; }
        /// Pixels for one notch.
        [[nodiscard]] double getMultiplierX() const { return NOTCH; }
        [[nodiscard]] double getMultiplierY() const { return NOTCH; }
        /// Since the gesture began; 0 for a wheel.
        [[nodiscard]] double getTotalDeltaX() const { return totalX_; }
        [[nodiscard]] double getTotalDeltaY() const { return totalY_; }
        /// The same as text: three characters or lines for a notch. In units of NONE without a wheel.
        [[nodiscard]] double getTextDeltaX() const { return wheel_ ? deltaX_ / NOTCH * 3 : 0; }
        [[nodiscard]] double getTextDeltaY() const { return wheel_ ? deltaY_ / NOTCH * 3 : 0; }
        [[nodiscard]] HorizontalTextScrollUnits getTextDeltaXUnits() const { return wheel_ ? HorizontalTextScrollUnits::CHARACTERS : HorizontalTextScrollUnits::NONE; }
        [[nodiscard]] VerticalTextScrollUnits getTextDeltaYUnits() const { return wheel_ ? VerticalTextScrollUnits::LINES : VerticalTextScrollUnits::NONE; }
        [[nodiscard]] int getTouchCount() const { return touchCount_; }
        static constexpr double NOTCH = 40.0;

    private:
        double deltaX_, deltaY_, totalX_ = 0, totalY_ = 0;
        int touchCount_ = 0;
        bool wheel_ = true;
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
        /// What getCharacter() returns for the other types.
        static constexpr const char* CHAR_UNDEFINED = "";
        KeyEvent(const EventType<KeyEvent>& type, std::string character, KeyCode code, const Modifiers& modifiers)
            : InputEvent(type, modifiers), character_(std::move(character)), code_(code)
        {
        }
        /// The constructors of JavaFX. @{
        KeyEvent(const EventType<KeyEvent>& type, std::string character, std::string text, KeyCode code, bool shiftDown, bool controlDown, bool altDown, bool metaDown)
            : InputEvent(type, Modifiers{shiftDown, controlDown, altDown, metaDown}), character_(std::move(character)), text_(std::move(text)), code_(code)
        {
        }
        template <typename Source, typename Target>
        KeyEvent(Source&& source, Target&& target, const EventType<KeyEvent>& type, std::string character, std::string text, KeyCode code, bool shiftDown, bool controlDown, bool altDown,
                 bool metaDown)
            : KeyEvent(type, std::move(character), std::move(text), code, shiftDown, controlDown, altDown, metaDown)
        {
            setSourceAndTarget(targetOf(source), targetOf(target));
        }
        /// @}
        [[nodiscard]] const std::string& getCharacter() const { return character_; }
        [[nodiscard]] std::string getText() const { return text_ ? *text_ : std::string(code_.getName()); }
        [[nodiscard]] KeyCode getCode() const { return code_; }

    private:
        std::string character_;
        std::optional<std::string> text_;
        KeyCode code_;
    };

    /// Text that an input method is composing but has not committed yet.
    class InputMethodEvent : public InputEvent
    {
    public:
        static const EventType<InputMethodEvent> ANY;
        static const EventType<InputMethodEvent> INPUT_METHOD_TEXT_CHANGED;
        InputMethodEvent(const EventType<InputMethodEvent>& type, std::vector<InputMethodTextRun> composed, std::string committed, int caretPosition)
            : InputEvent(type, {}), composed_(std::move(composed)), committed_(std::move(committed)), caret_(caretPosition)
        {
        }
        /// Empty when the composition ended.
        [[nodiscard]] const std::vector<InputMethodTextRun>& getComposed() const { return composed_; }
        [[nodiscard]] const std::string& getCommitted() const { return committed_; }
        /// Byte offset in the texts of getComposed() in a row.
        [[nodiscard]] int getCaretPosition() const { return caret_; }

    private:
        std::vector<InputMethodTextRun> composed_;
        std::string committed_;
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
    inline constexpr EventType<GestureEvent> GestureEvent::ANY{InputEvent::ANY, "GESTURE"};
    inline constexpr EventType<ScrollEvent> ScrollEvent::ANY{GestureEvent::ANY, "ANY_SCROLL"};
    inline constexpr EventType<ScrollEvent> ScrollEvent::SCROLL_STARTED{ScrollEvent::ANY, "SCROLL_STARTED"};
    inline constexpr EventType<ScrollEvent> ScrollEvent::SCROLL_FINISHED{ScrollEvent::ANY, "SCROLL_FINISHED"};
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

namespace cnaui::detail
{
    /// The text of a key-pressed or key-released event, as JavaFX 21 gives it on Linux (KeyTextLab): the character that
    /// the key makes, with Shift too (in the US layout), a control character for Tab, Backspace, Escape, Delete and
    /// Ctrl with a letter, and nothing for Enter, the modifiers, function, navigation and other keys.
    [[nodiscard]] std::string keyText(scene::input::KeyCode code, const scene::input::Modifiers& modifiers);
}
